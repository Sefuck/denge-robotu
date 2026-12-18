"""Kullanılan motor (JGB37-520 12 V 1000 RPM): veriler, sınama ve ölçümle yeniden üretim."""

import subprocess
import sys
from pathlib import Path

import pytest

from denge import motor
from denge import satin_alinan as sa
from denge.parametreler import ek_bolum_mu

KOK = Path(__file__).resolve().parent.parent


@pytest.fixture(scope="module")
def G(tasarim):
    return sa.gereksinim_ozeti(tasarim)


@pytest.fixture(scope="module")
def a(tasarim):
    return sa.aday(tasarim)


def test_veri_sayfasi_degerleri_ve_etiketleri(tasarim, a):
    assert (a.bosta_devir, a.reduksiyon, a.ppr, a.durma_akimi) == (1000.0, 10.0, 11, 2.3)
    assert a.durma_torku == pytest.approx(1.6 * motor.KGFCM, rel=1e-3)
    for yol, k in tasarim.kayitlar():
        if yol.startswith("motor_satin_alinan."):
            assert ek_bolum_mu(yol) and k["durum"] in ("doğrulanamadı", "tahmini")
            if k["durum"] == "doğrulanamadı":
                assert "[doğrulanamadı]" in k["kaynak"]
    assert "direnc.net" in tasarim.kayit("motor_satin_alinan.ad")["kaynak"]
    assert sa.olculen_alanlar(tasarim) == []


def test_sinama_bos_ve_dolu_pil(tasarim, a, G):
    V = tasarim.batarya_gerilimleri()
    bos, dolu = sa.sina(a, G, V["min"]), sa.sina(a, G, V["max"])
    assert bos["sf"] == pytest.approx(1.14, abs=0.01) and dolu["sf"] == pytest.approx(1.50, abs=0.01)
    assert bos["A0"] and not bos["A"] and bos["cekis_orani"] < 1 and bos["B"]
    assert sa.cpr(a) == 440 < G["cpr_min"]
    assert dolu["T_A"] / bos["T_A"] > V["max"] / V["min"]  # tork ve boşta devir birlikte ölçeklenir


def test_pwm_orani(a):
    n0, _ = a.egriler(12.0)
    assert motor.pwm_orani(a, 12.0, n0, 0.0) == pytest.approx(1.0, rel=1e-9)  # boşta devirde tam gerilim
    assert motor.pwm_orani(a, 9.9, 100.0, 0.01) == pytest.approx(motor.pwm_orani(a, 12.0, 100.0, 0.01) * 12.0 / 9.9)
    assert motor.pwm_orani(a, 12.0, 100.0, 0.05) > motor.pwm_orani(a, 12.0, 100.0, 0.0)


def test_olcum_girilince_sinama_yeniden_uretilir(tasarim):
    t = tasarim.degistir({"motor_olcum.bosta_devir": 800.0, "motor_olcum.durma_torku": 0.25, "motor_olcum.cpr_teker": 1320.0})
    assert sa.olculen_alanlar(t) == ["bosta_devir", "durma_torku", "cpr_teker"]
    b = sa.aday(t)
    assert b.gerilim == pytest.approx(t.d("olcum_plani.gerilim")) and b.reduksiyon == pytest.approx(30.0)
    assert b.durma_akimi == pytest.approx(2.3 * 9.9 / 12)  # ölçülmeyen alan ölçüm gerilimine ölçeklenir
    G = sa.gereksinim_ozeti(t)
    s = sa.sina(b, G, t.batarya_gerilimleri()["min"])
    assert s["sf"] >= G["SF"] and sa.cpr(b) >= G["cpr_min"] and s["B"]


def test_sf_bire_inen_gerilim(tasarim, a, G):
    V = tasarim.batarya_gerilimleri()["min"]
    Vs = sa.sf_bire_inen_gerilim(a, G)
    assert a.tork(G["nA"], Vs) == pytest.approx(G["tA0"], rel=1e-6) and Vs < V


def test_hiz_kestirim_penceresi():
    assert sa.gereken_akim_penceresi(0.0325, 0.02, 1021) == pytest.approx(0.01, rel=1e-3)


def test_komut_satiri_calisir():
    c = subprocess.run([sys.executable, "-m", "denge.motor"], cwd=KOK, capture_output=True, text=True, timeout=300)
    assert c.returncode == 0 and "Kullanılan motor" in c.stdout and "Enkoder 440" in c.stdout
