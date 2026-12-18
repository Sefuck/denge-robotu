"""Firmware'deki denge kontrolcüsünün (firmware/denge/denge.ino) dijital ikizde birebir benzetimi.

Firmware ile aynı birimler: açı [°], jiroskop [°/s], komut [% doluluk], teker hızı [tur/s], konum [tur].
Kontrol yasası (200 Hz):
    u = kp·e + ∫ki·e + kd·jiro_süzülmüş + kv·hız + kx·konum,  e = açı − aciSifir
    motor: çıkış süzgeci → yumuşak ölü bölge telafisi → sağ/sol kazanç → ±maxDoluluk → değişim sınırı
Fizik ikizin doğrusal olmayan modelinden (denge/ikiz/fizik.py) gelir; sensörler ikizin IMU ve enkoder modelleridir.

Gerçek robotun ikizden farkları burada ayar olarak verilir:
    sifir_hatasi  : kaydedilen dik açı (aciSifir) ile gerçek denge açısı arasındaki fark [°]
    olu_gercek    : motoru döndürmeye başlatan doluluk [%] (yerde ölçülen ~%17,5; ikizde sürtünme akımı I0 buna göre büyütülür)

    python -m denge.ikiz.firmware_pid                      # şu anki robot ayarları, özet + grafik
    python -m denge.ikiz.firmware_pid --tara               # kazanç taraması, en sağlam ayarlar
"""

from __future__ import annotations

import argparse
import dataclasses
import itertools
import math
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

from ..parametreler import KOK, Tasarim
from .ayarlar import govde, ikiz_ayarlari, motorlar
from .fizik import Robot
from .kestirim import ivme_acisi
from .sensorler import IMU, enkoder_sayimi

DER = 180.0 / math.pi
CIKTI = KOK / "cikti" / "ikiz"

# Robottaki kayıtlı ayarlar (18 Aralık 2026, en iyi yer denemesi)
ROBOT = dict(kp=10.0, ki=2.0, kd=0.6, kv=4.0, kx=1.0, kt=40.0, ktd=12.0, profilHiz=1.0, profilIvme=1.5, donHiz=1.0,
             donIvme=2.0, tekerArasi=0.20, oluSol=15.75, oluSag=16.65, oluRampa=3.0, maxDoluluk=60.0,
             kesmeAci=30.0, filtreTau=0.5, integralSinir=15.0, hizTau=0.01, hizPencereMs=25.0, dSuzgecHz=30.0,
             cikisSuzgecHz=0.0, egimSinir=10.0)


# Simülasyonla seçilen ve robotta 30 s yerinde dengeyle doğrulanan ayar (18 Aralık 2026)
YENI = dict(ROBOT, ki=0.0, kd=0.9, kv=40.0, kx=25.0, filtreTau=1.5)
TEKER_CEVRE = 2 * math.pi * 0.0325


def profil(hedef, ref, v, vmax, amax, DT):
    e = hedef - ref
    vdur = math.sqrt(2 * amax * abs(e))
    vist = max(-vmax, min(vmax, vdur if e >= 0 else -vdur))
    v += max(-amax * DT, min(amax * DT, vist - v))
    ref += v * DT
    if abs(hedef - ref) < 0.002 and abs(v) < 2 * amax * DT:
        ref, v = hedef, 0.0
    return ref, v


def suzgec_k(hz: float, DT: float) -> float:
    return 1.0 if hz <= 0 else 1.0 - math.exp(-2.0 * math.pi * hz * DT)


class Firmware:
    """denge.ino kontrolGorevi()'nin DENGE durumundaki adımı."""

    def __init__(self, g: dict, aci_sifir: float, DT: float = 0.005, sayim_tur: float = 440.0):
        self.g, self.aciSifir, self.DT, self.N = g, aci_sifir, DT, sayim_tur
        self.aci = None
        self.jiroD = 0.0
        self.integral = 0.0
        self.hizSuz = 0.0
        self.HG = 13
        self.gecS = [0] * self.HG
        self.gecR = [0] * self.HG
        self.gi = 0
        self.cikisSuz = [0.0, 0.0]
        self.cikisOnceki = [0.0, 0.0]
        self.s0 = None
        self.hiz = self.konum = self.u = 0.0
        self.fark = self.farkHiz = 0.0
        self.hedefKonum = self.konumRef = self.hizRef = 0.0
        self.hedefFark = self.farkRef = self.farkHizRef = 0.0

    def git(self, metre: float) -> None:
        self.hedefKonum += metre / TEKER_CEVRE

    def don(self, derece: float) -> None:
        self.hedefFark += derece / 360.0 * 2 * math.pi * self.g["tekerArasi"] / TEKER_CEVRE

    def motor_cikis(self, t: int, x: float) -> float:
        g = self.g
        self.cikisSuz[t] += suzgec_k(g["cikisSuzgecHz"], self.DT) * (x - self.cikisSuz[t])
        x = self.cikisSuz[t]
        olu = g["oluSol"] if t == 0 else g["oluSag"]
        x += olu * max(-1.0, min(1.0, x / g["oluRampa"]))
        x = max(-g["maxDoluluk"], min(g["maxDoluluk"], x))
        x = max(self.cikisOnceki[t] - g["egimSinir"], min(self.cikisOnceki[t] + g["egimSinir"], x))
        self.cikisOnceki[t] = x
        return x

    def adim(self, gyro: float, ax: float, az: float, sayim_sol: int, sayim_sag: int):
        """gyro [rad/s], ivme [m/s²], ham sayımlar (ileri = artı). Dönüş: (sol %, sağ %) ya da None (kesildi)."""
        g, DT = self.g, self.DT
        if self.s0 is None:
            self.s0 = (sayim_sol, sayim_sag)
        sl, sr = sayim_sol - self.s0[0], sayim_sag - self.s0[1]
        ai = ivme_acisi(ax, az) * DER
        gd = gyro * DER
        if self.aci is None:
            self.aci = ai
            self.jiroD = gd
        alfa = g["filtreTau"] / (g["filtreTau"] + DT)
        self.aci = alfa * (self.aci + gd * DT) + (1 - alfa) * ai
        self.jiroD += suzgec_k(g["dSuzgecHz"], DT) * (gd - self.jiroD)

        n = max(1, min(self.HG - 1, round(g["hizPencereMs"] / 5.0)))
        eski = (self.gi + 1 - n + self.HG) % self.HG
        hAni = 0.5 * ((sl - self.gecS[eski]) + (sr - self.gecR[eski])) / self.N / (n * DT)
        self.gi = (self.gi + 1) % self.HG
        self.gecS[self.gi], self.gecR[self.gi] = sl, sr
        b = DT / (g["hizTau"] + DT)
        self.hizSuz += b * (hAni - self.hizSuz)
        self.hiz = self.hizSuz
        self.konum = 0.5 * (sl + sr) / self.N
        self.fark = (sl - sr) / self.N
        self.farkHiz += b * (((sl - self.gecS[eski]) - (sr - self.gecR[eski])) / self.N / (n * DT) - self.farkHiz)
        self.konumRef, self.hizRef = profil(self.hedefKonum, self.konumRef, self.hizRef, g["profilHiz"], g["profilIvme"], DT)
        self.farkRef, self.farkHizRef = profil(self.hedefFark, self.farkRef, self.farkHizRef, g["donHiz"], g["donIvme"], DT)

        # Otomatik dik açı düzeltmesi: kalıcı konum hatası = dik açı hatası (konum hatasının integrali)
        kTrim = g.get("kTrim", 0.0)
        if kTrim > 0:
            if not hasattr(self, "aciSifir0"):
                self.aciSifir0 = self.aciSifir
            self.aciSifir -= kTrim * (self.konum - self.konumRef) * DT
            self.aciSifir = max(self.aciSifir0 - 3, min(self.aciSifir0 + 3, self.aciSifir))
        hata = self.aci - self.aciSifir
        if abs(hata) > g["kesmeAci"]:
            return None
        p, dd = g["kp"] * hata, g["kd"] * self.jiroD
        yeniI = max(-g["integralSinir"], min(g["integralSinir"], self.integral + g["ki"] * hata * DT))
        hv = g["kv"] * (self.hiz - self.hizRef) + g["kx"] * (self.konum - self.konumRef)
        ham = p + yeniI + dd + hv
        if abs(ham) < g["maxDoluluk"] or (ham > 0) != (hata > 0):
            self.integral = yeniI
        ham = p + self.integral + dd + hv
        self.u = ham
        don = g["kt"] * (self.farkRef - self.fark) + g["ktd"] * (self.farkHizRef - self.farkHiz)
        return self.motor_cikis(0, ham + don), self.motor_cikis(1, ham - don)


@dataclasses.dataclass
class Gercek:
    """Gerçek robotun ikizden farkı."""

    sifir_hatasi: float = 0.0  # aciSifir − gerçek denge açısı [°]
    olu_gercek: float = 17.5  # motoru (havada) döndürmeye başlatan doluluk [%]
    pil: str = "dolu"
    theta0: float = 1.0  # başlangıç eğimi, gerçek denge açısına göre [°]
    itme_t: float | None = None  # bu anda gövdeye kısa eğim hızı darbesi [s]
    itme: float = 20.0  # darbenin eğim hızı [°/s]
    kutulu: bool = False
    tohum: int = 1


def kos(g: dict, gc: Gercek, sure: float = 30.0, t: Tasarim | None = None, komutlar=()) -> dict:
    """komutlar: [(t, "git", metre) | (t, "don", derece)]"""
    t = t or Tasarim.yukle()
    ay = ikiz_ayarlari(t)
    mot = motorlar(t, ay.J_rotor)["1000"]
    V = ay.pil[gc.pil]
    # Sürtünme akımı: havada başlatma doluluğu olu_gercek olacak biçimde (d0 = I0·R/V)
    mot = dataclasses.replace(mot, I0=gc.olu_gercek / 100 * V / mot.R)
    gv = govde(t, gc.kutulu, mot)
    p, dt, Ts = gv.p, ay.fizik.dt, 0.005
    rng = np.random.default_rng(gc.tohum)
    robot = Robot(p, mot, ay.fizik, theta0=math.radians(gc.theta0), theta_trim=gv.theta_trim)
    imu = IMU(ay.sensor, dt, rng, p.g)
    # aciSifir robotta "v" komutuyla, dik dururken ölçülen açıdır: ivmeölçer sapması da içindedir
    sapma = math.atan2(-imu.ivme_sapma, p.g) * DER
    fw = Firmware(g, aci_sifir=gv.theta_trim * DER + sapma + gc.sifir_hatasi, DT=Ts)
    cpr = mot.cpr
    n_alt = round(Ts / dt)
    N = int(round(sure / Ts))
    kay = np.full((N, 10), np.nan)  # t, açı(dengeye göre), u, hız, konum, sol%, sağ%, konumRef, x [m], ψ [°]
    kuyruk = sorted(komutlar)
    imu.guncelle(robot.theta_govde, 0.0, 0.0, 0.0)
    robot.elektrik(0.0, 0.0, V)
    duty = (0.0, 0.0)
    dustu = None
    yd_i, yd_g = gv.yere_degme
    for i in range(N):
        tk = i * Ts
        if gc.itme_t is not None and abs(tk - gc.itme_t) < Ts / 2:
            robot.nu[2] += math.radians(gc.itme)
        while kuyruk and kuyruk[0][0] <= tk + 1e-9:
            _, tur, deger = kuyruk.pop(0)
            getattr(fw, tur)(deger)
        gyro, ax, az = imu.oku()
        sR = enkoder_sayimi(robot.bagil_aci(0), cpr)
        sL = enkoder_sayimi(robot.bagil_aci(1), cpr)
        sR -= sR % 2  # sağ enkoder tek kanal: 2 sayımlık adım
        c = fw.adim(gyro, ax, az, sL, sR)
        if c is None:
            dustu = tk
            break
        duty = (c[1] / 100, c[0] / 100)  # (sağ, sol)
        for _ in range(n_alt):
            robot.adim(duty[0], duty[1], V)
            imu.guncelle(robot.theta_govde, robot.nu[2], robot.thdd, robot.vd)
            thb = robot.theta_govde
            if thb >= yd_i or thb <= -yd_g:
                dustu = tk
                break
        if dustu is not None:
            break
        kay[i] = (tk, (robot.theta_govde - gv.theta_trim) * DER, fw.u, fw.hiz, fw.konum, c[0], c[1], fw.konumRef, robot.q[0],
                  robot.q[1] * DER)
    kay = kay[~np.isnan(kay[:, 0])]
    return {"kayit": kay, "dustu": dustu, "sure": sure}


def olcut(r: dict, atla: float = 3.0) -> dict:
    k = r["kayit"]
    if r["dustu"] is not None or len(k) == 0:
        return {"dustu": True, "skor": 1e6 - (r["dustu"] or 0)}
    m = k[:, 0] >= atla
    aci, konum, hiz, u = k[m, 1], k[m, 4], k[m, 3], k[m, 2]
    d = {
        "dustu": False,
        "konum_aralik": float(konum.max() - konum.min()),
        "konum_max": float(np.abs(konum).max()),
        "aci_std": float(aci.std()),
        "hiz_max": float(np.abs(hiz).max()),
        "u_max": float(np.abs(u).max()),
        "hiz_rms": float(np.sqrt((hiz**2).mean())),
    }
    d["skor"] = d["konum_aralik"] + 2 * d["hiz_rms"] + 0.5 * d["aci_std"] + 0.02 * max(0.0, d["u_max"] - 40)
    return d


def ozet(ad: str, d: dict) -> str:
    if d["dustu"]:
        return f"{ad:38s} DÜŞTÜ"
    return (f"{ad:38s} konum aralığı {d['konum_aralik']:5.2f} tur, |hız|max {d['hiz_max']:4.2f} tur/s, "
            f"hız rms {d['hiz_rms']:4.2f}, açı std {d['aci_std']:4.2f}°, |u|max {d['u_max']:4.0f}%")


DURUMLAR = [Gercek(sifir_hatasi=s, olu_gercek=o, pil=p, tohum=i)
            for i, (s, o, p) in enumerate(itertools.product((-0.6, 0.0, 0.6), (15.0, 17.5, 20.0), ("dolu", "bos")))]


def _degerlendir(arg):
    g, durumlar, sure = arg
    t = Tasarim.yukle()
    sonuc = [olcut(kos(g, gc, sure, t)) for gc in durumlar]
    dusen = sum(s["dustu"] for s in sonuc)
    skor = max(s["skor"] for s in sonuc)
    return g, dusen, skor, sonuc


IZGARA_DUSUK = dict(kp=(8, 10, 13, 16), kd=(0.4, 0.6, 0.9), kv=(2, 4, 6, 8), kx=(0.5, 1.0, 2.0), ki=(0.0, 2.0), filtreTau=(0.5, 1.5))
# İkizin LQR kazançları firmware birimlerinde ≈ kp 9,7, kd 1,2, kv 45, kx 53 (%/tur); çevresi:
IZGARA_LQR = dict(kp=(10, 13, 16), kd=(0.9, 1.2, 1.6), kv=(15, 25, 40), kx=(10, 25, 50), ki=(0.0,), filtreTau=(0.5, 1.5))


def tara(sure: float = 20.0, izgara: dict = IZGARA_LQR):
    adlar = list(izgara)
    adaylar = [dict(ROBOT, **dict(zip(adlar, v))) for v in itertools.product(*izgara.values())]
    durumlar = [d for d in DURUMLAR if d.olu_gercek == 17.5 and d.pil == "dolu"]  # ilk eleme: 3 durum
    with ProcessPoolExecutor() as ex:
        ilk = list(ex.map(_degerlendir, [(g, durumlar, sure) for g in adaylar], chunksize=4))
    ilk.sort(key=lambda x: (x[1], x[2]))
    secilen = [x[0] for x in ilk[:20]]
    with ProcessPoolExecutor() as ex:
        son = list(ex.map(_degerlendir, [(g, DURUMLAR, sure) for g in secilen]))
    son.sort(key=lambda x: (x[1], x[2]))
    return ilk, son


def grafik(yol: Path, kosular: list[tuple[str, dict]]):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, axs = plt.subplots(4, 1, figsize=(9, 9), sharex=True)
    for ad, r in kosular:
        k = r["kayit"]
        for ax, j in zip(axs, (1, 4, 3, 2)):
            ax.plot(k[:, 0], k[:, j], lw=1.1, label=ad)
    for ax, b in zip(axs, ("eğim − denge [°]", "konum [tur]", "teker hızı [tur/s]", "komut u [%]")):
        ax.set_ylabel(b)
        ax.grid(alpha=0.3)
    axs[0].legend(fontsize=8)
    axs[-1].set_xlabel("zaman [s]")
    fig.tight_layout()
    fig.savefig(yol, dpi=130)


def _ana():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tara", choices=("lqr", "dusuk"))
    ap.add_argument("--sure", type=float, default=30.0)
    ap.add_argument("--grafik", type=Path, default=CIKTI / "firmware_pid.png")
    for ad, v in ROBOT.items():
        ap.add_argument(f"--{ad}", type=float, default=v)
    ap.add_argument("--sifir", type=float, default=0.0, help="aciSifir hatası [°]")
    ap.add_argument("--olu", type=float, default=17.5)
    a = ap.parse_args()
    g = {k: getattr(a, k) for k in ROBOT}
    if a.tara:
        ilk, son = tara(min(a.sure, 20.0), IZGARA_LQR if a.tara == "lqr" else IZGARA_DUSUK)
        print("En iyi 10 (18 durum: aciSifir hatası ±0,6°, ölü bölge %15/17,5/20, pil dolu/boş):")
        for g2, dusen, skor, sonuc in son[:10]:
            fark = {k: g2[k] for k in ("kp", "ki", "kd", "kv", "kx", "filtreTau")}
            en_kotu = max((s for s in sonuc if not s["dustu"]), key=lambda s: s["skor"], default=None)
            print(f"  {fark}  düşen {dusen}  en kötü skor {skor:.2f}" + (f"  ({ozet('', en_kotu).strip()})" if en_kotu else ""))
        r0 = next((x for x in ilk if all(x[0][k] == ROBOT[k] for k in ("kp", "ki", "kd", "kv", "kx", "filtreTau"))), None)
        if r0:
            print(f"Robottaki ayar (3 durum): düşen {r0[1]}, en kötü skor {r0[2]:.2f}")
        return
    kosular = []
    for s in (-0.6, 0.0, 0.6):
        r = kos(g, Gercek(sifir_hatasi=s, olu_gercek=a.olu), a.sure)
        print(ozet(f"aciSifir hatası {s:+.1f}°", olcut(r)))
        kosular.append((f"aciSifir hatası {s:+.1f}°", r))
    a.grafik.parent.mkdir(parents=True, exist_ok=True)
    grafik(a.grafik, kosular)
    print(f"grafik: {a.grafik}")


if __name__ == "__main__":
    _ana()
