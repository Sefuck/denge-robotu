# Denge robotu: Modül A ve E (Kontrol ve Otomasyon)

## Buradan başla

1. **Toplantı özeti (1 sayfa):** [docs/hafta03_toplanti_ozeti.md](docs/hafta03_toplanti_ozeti.md)
2. **Tam belge (hesaplar, şekiller, kaynaklar):** [docs/hafta03_model_tork_km.md](docs/hafta03_model_tork_km.md)
3. **Robottaki firmware (denge + hareket + ayar sayfası):** [firmware/BENIOKU.md](firmware/BENIOKU.md)
4. **Telefon uygulaması için robot arayüzü:** [docs/robot_arayuzu.md](docs/robot_arayuzu.md)
5. **Kod ve parametreler:** [`parametreler.toml`](parametreler.toml), [`denge/`](denge/), [`tests/`](tests/) (aşağıda)

| Hafta | Danışman teslimatı | Özet | Tam belge | Durum |
|---|---|---|---|---|
| 3 | Ters sarkaç matematiksel modeli, motor tork/hız hesapları ve ilaç kutusu yuvasının kütle merkezi analizi dokümanı | [Özet](docs/hafta03_toplanti_ozeti.md) | [Tam belge](docs/hafta03_model_tork_km.md) | Hazır (19 Ekim 2026 toplantısı); kullanılan 1000 RPM motor §10, kapalı çevrim simülasyon (dijital ikiz) §11'de; parametreler ölçülmedi |

---

YTÜ EEF ÇDTP 2026-2027 Güz, *İki Tekerlekli Ev İçi Hasta Destek Robotu*.
Sefa Nurali Uçak (23015008): robot dinamiği, durum kestirimi, denge/hareket kontrolü, yükle kararlılık.

Robot kuruldu; firmware (`firmware/denge/`) 18 Aralık 2026'da yüksüz denge, 0,5 m ileri/geri ve 90° dönüşü robotta gösterdi. Kazançlar dijital ikizde firmware'in birebir kopyasıyla (`denge/ikiz/firmware_pid.py`) seçildi. Belgedeki (§1–§11) model parametreleri henüz ölçümle güncellenmedi. Bütün parametreler tek dosyada,
kaynaklarıyla birlikte tutulur: [`parametreler.toml`](parametreler.toml). Durumlar: `ön liste` (ön malzeme listesi,
cdtp-robot.netlify.app'teki referans malzeme listesinden derlendi; Mete'nin seçimiyle kesinleşecek), `doğrulanamadı`
(satıcının motor veri sayfası), `tahmini` (listede olmayan değerler).

## Kurulum

```
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

PDF üretimi için ayrıca Google Chrome gerekir (pandoc, `pypandoc_binary` ile sanal ortama kurulur).

## Kullanım

```
.venv/bin/python -m denge              # şekilleri, tam belgeyi ve özeti parametre dosyasından yeniden üretir (+ simülasyon matrisi ve test özeti, ≈ 3 dk)
.venv/bin/python -m denge --pdf        # ayrıca docs/pdf/ altına iki PDF üretir (depoya eklenmez)
.venv/bin/python -m pytest -q          # doğrulama testleri
.venv/bin/python -m denge.motor        # kullanılan 1000 RPM motor: boş/dolu pilde gereksinimlere karşı sınama
.venv/bin/python -m denge.ikiz         # dijital ikiz: şartname senaryoları × kontrolcü × kestirici × kutu × pil; özet + docs/simulasyon/sonuclar.csv
.venv/bin/python -m denge.ikiz --senaryo O1-4+ --pil bos --kontrolcu pid --grafik g.png --gif a.gif   # tek senaryo
.venv/bin/python -m denge.ikiz --lqr-tasarla   # parametreler değişince LQI kazançlarını Q, R'den yeniden hesaplar (kontrol.lqr.K'ye yazılır)
.venv/bin/python -m denge.ikiz --pay           # Ö1-4'ün geçtiği en büyük başlangıç eğimi, her pil için
```

Motor ölçülünce değerler `motor_olcum` alanlarına girilir (boş liste = ölçülmedi); `python -m denge` §10'u ölçümle yeniden üretir. Rotor ataleti (`ikiz.rotor_ataleti_motor`), dişli boşluğu (`ikiz.reduktor_boslugu`) ve pil iç direnci (`ikiz.pil_ic_direnci`) ölçülünce §11'deki simülasyon da yeniden üretilir; fiziksel parametreler değişirse önce `python -m denge.ikiz --lqr-tasarla` ile kazançlar yenilenir (test bunu denetler).

Parça gelince: `parametreler.toml` içindeki değeri ölçülmüş değerle değiştir, `durum = "ölçülmüş"` yap,
`kaynak` alanına ölçüm yöntemini yaz, sonra `python -m denge` ile belgeleri yeniden üret. Belgeler
şablonlardan (`docs/sablon/`) üretilir; çıktıları doğrudan düzenleme. Sayılar değişince metindeki yorumları da gözden geçir.

Her hafta: yeni şablonları `docs/sablon/` altına ekle, yukarıdaki hafta tablosuna bir satır ekle.

## Yapı

| Dosya | İçerik |
|---|---|
| `parametreler.toml` | Bütün parametreler: değer, birim, durum (tahmini / ön liste / doğrulanamadı / şartname / öneri / sabit), kaynak, aralık |
| `denge/model.py` | Lagrange–d'Alembert türetimi (sympy), doğrusal olmayan model, doğrusallaştırma, A-B-C-D, transfer fonksiyonları, ayrıklaştırma |
| `denge/simulasyon.py` | ±10° açık çevrim düşme (serbest/kilitli teker), düz çıkışla referans manevralar, ters dinamik |
| `denge/motor.py` | Devir, toparlanma torku, çekiş, enkoder; motor değerlendirme |
| `denge/satin_alinan.py` | Kullanılan motorun gereksinimlere karşı sınanması |
| `denge/kutle_merkezi.py` | KM, atalet tensörü, yere değme açısı, yuvadaki özgül kuvvet |
| `denge/yuva_analizi.py` | Kutulu/kutusuz KM, kutu kayması, KM yüksekliği taraması, yuva seçenekleri |
| `denge/ikiz/` | Dijital ikiz (§11): `fizik` (7 serbestlikli model, teker kayması, dişli boşluğu, motor, pil), `sensorler` (MPU6050, enkoder), `kestirim` (Kalman, tamamlayıcı; ESP32'ye taşınabilir), `kontrol` (PID, LQI, çıkış katı; ESP32'ye taşınabilir), `senaryolar` (Ö1-1 … Ö2, geçti/kaldı, düşme nedeni), `toplu`, `cizim` (grafik, GIF), `rapor_bolumu` |
| `denge/ikiz/firmware_pid.py` | Robottaki firmware kontrolcüsünün ikizde birebir benzetimi ve kazanç taraması (`python -m denge.ikiz.firmware_pid --tara lqr`) |
| `firmware/denge/` | ESP32 firmware'i: kestirim, denge/hareket kontrolü, WiFi ayar sayfası, HTTP arayüzü ([BENIOKU](firmware/BENIOKU.md)) |
| `docs/simulasyon/sonuclar.csv` | Simülasyonun her koşusu ve alt testi: sonuç, metrikler, kalma nedeni (üretilir) |
| `denge/sekiller.py`, `denge/rapor.py`, `denge/pdf.py` | Şekiller, belge ve özet üretimi, PDF çevirisi |
| `docs/sablon/` | Tam belge ve özet şablonları, PDF stilleri |
| `tests/` | Model, simülasyon, birim (pint), duyarlılık, motor, dijital ikiz, parametre dosyası ve ifade testleri |

Kaynak PDF'ler (`kaynaklar/`: danışman iş planı, şartname TR/EN v14, tanıtım sunumu) yerelde tutulur, depoya eklenmez.
