"""Kullanılan motor (JGB37-520 12 V 1000 RPM): gereksinime karşı sınama.

Veri sayfası değerleri [doğrulanamadı]; `motor_olcum` alanları doldurulunca ölçülen değerler kullanılır.
Bütün torklar teker milinde, motor başınadır. Komut satırı:
    python -m denge.motor
"""

from __future__ import annotations

import math

import numpy as np

from . import motor
from .motor import MotorAdayi

ONEK = "motor_satin_alinan"


# ---------------------------------------------------------------------------
# Aday: veri sayfası, ölçüm varsa ölçüm
# ---------------------------------------------------------------------------
def olculen_alanlar(tasarim) -> list[str]:
    return [k for k in ("bosta_devir", "bosta_akim", "durma_torku", "durma_akimi", "cpr_teker")
            if not isinstance(tasarim.d(f"motor_olcum.{k}"), list)]


def aday(tasarim) -> MotorAdayi:
    """Satın alınan motor. Ölçülen alanlar olcum_plani.gerilim'de ölçülmüştür; ölçülmeyenler veri sayfasından o gerilime ölçeklenir."""
    vs = motor.aday_tasarimdan(tasarim, ONEK)
    olc = olculen_alanlar(tasarim)
    if not olc:
        return vs
    V = tasarim.d("olcum_plani.gerilim")
    oran = V / vs.gerilim
    m = lambda k, varsayilan: tasarim.d(f"motor_olcum.{k}") if k in olc else varsayilan
    N = m("cpr_teker", 4 * vs.ppr * vs.reduksiyon) / (4 * vs.ppr)
    return MotorAdayi(vs.ad + " (ölçüm)", V, m("bosta_devir", vs.bosta_devir * oran), m("durma_torku", vs.durma_torku * oran),
                      m("durma_akimi", vs.durma_akimi * oran), m("bosta_akim", vs.bosta_akim), N, vs.ppr)


def cpr(a: MotorAdayi) -> float:
    return 4 * a.ppr * a.reduksiyon


# ---------------------------------------------------------------------------
# Sınama
# ---------------------------------------------------------------------------
def gereksinim_ozeti(tasarim) -> dict:
    """Sınamada kullanılan gereksinimler (§4): A, A₀, A', B, referans ve agresif manevra, seyir, enkoder hedefi."""
    g = motor.gereksinimleri_hesapla(tasarim)
    p = g["p"]
    seyir = g["hareketler"][0]
    return {"g": g, "p": p, "nA": g["nokta_A"][0], "tA": g["nokta_A"][1], "tA0": g["nokta_A0"][1], "cekis": g["cekis_toplam"] / 2,
            "nB": g["nokta_B"][0], "tB": g["nokta_B"][1], "ref": float(np.max(np.abs(g["ref"]["dogrusal_olmayan"]["u"]))) / 2,
            "agr": g["J_m_tablosu"][0]["tepe_agresif"] / 2, "n_seyir": seyir["rpm"], "cpr_min": g["enkoder"]["cpr_min"], "SF": g["SF"]}


def sina(a: MotorAdayi, G: dict, V: float) -> dict:
    """Aday verilen pil geriliminde: A devrindeki tork, sağlanan SF, çekiş, manevra payları, B, PWM kullanımı."""
    T = a.tork(G["nA"], V)
    n0, ts = a.egriler(V)
    return {"V": V, "n0": n0, "ts": ts, "T_A": T, "sf": T / G["tA0"], "A": T >= G["tA"], "A0": T >= G["tA0"], "cekis_orani": T / G["cekis"],
            "ref": T / G["ref"], "agr": T / G["agr"], "B": a.tork(G["nB"], V) >= G["tB"],
            "pwm_seyir": motor.pwm_orani(a, V, G["n_seyir"], 0.0), "pwm_B": motor.pwm_orani(a, V, G["nB"], G["tB"]),
            "pwm_olu": motor.pwm_orani(a, V, 0.0, 0.0), "i_tepe": 2 * a.akim(min(G["tA"], T))}


def gereken_akim_penceresi(r: float, dv: float, cpr_deger: float) -> float:
    """Bir sayımın hız karşılığı dv olsun diye gereken sayım penceresi [s]."""
    return 2 * math.pi * r / (dv * cpr_deger)


def sf_bire_inen_gerilim(a: MotorAdayi, G: dict) -> float:
    """Katsayısız el hesabının tam karşılandığı en düşük pil gerilimi [V] (tork ve boşta devir gerilimle orantılı)."""
    alt, ust = 1.0, 30.0
    for _ in range(60):
        orta = (alt + ust) / 2
        alt, ust = (alt, orta) if a.tork(G["nA"], orta) >= G["tA0"] else (orta, ust)
    return ust


# ---------------------------------------------------------------------------
def yazdir(tasarim):
    _s = motor._s
    V = tasarim.batarya_gerilimleri()
    G = gereksinim_ozeti(tasarim)
    a = aday(tasarim)
    olc = olculen_alanlar(tasarim)
    print(f"\nKullanılan motor: {a.ad} ({'ölçülen: ' + ', '.join(olc) if olc else 'veri sayfası, [doğrulanamadı]'}); torklar teker milinde, motor başına\n")
    for k in ("min", "max"):
        print(f"Pil {_s(V[k], 1)} V:\n| Ölçüt | Gereksinim | Motor | Sonuç |\n|---|---|---|---|")
        for x in motor.degerlendir(a, G["g"], V, V[k]):
            sonuc = "-" if x["sonuc"] is None else ("GEÇTİ" if x["sonuc"] else "KALDI")
            print(f"| {x['olcut']} | {x['gerek']} | {x['aday']} | {sonuc} |")
        s = sina(a, G, V[k])
        print(f"Sağlanan emniyet katsayısı {_s(s['sf'], 2)} (hedef {_s(G['SF'], 1)}); tork / çekiş sınırı {_s(s['cekis_orani'], 2)}; "
              f"PWM: seyirde %{100 * s['pwm_seyir']:.0f}, B'de %{100 * s['pwm_B']:.0f}, kalkış eşiği %{100 * s['pwm_olu']:.0f}\n")
    print(f"Enkoder {cpr(a):.0f} / hedef {G['cpr_min']:.0f} sayım.")
    print("\nNot: değerler satıcı veri sayfasından [doğrulanamadı]; motor ölçülünce motor_olcum alanları doldurulur.")
