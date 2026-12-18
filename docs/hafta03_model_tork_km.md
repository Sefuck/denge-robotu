<!-- Otomatik üretildi (python -m denge). Düzenlemek için docs/sablon/hafta03.md ve parametreler.toml dosyalarını değiştirin. -->
# 3. Hafta: Ters Sarkaç Modeli, Motor Tork/Devir Hesapları ve İlaç Kutusu Yuvası Kütle Merkezi Analizi

| | |
|---|---|
| **Proje** | YTÜ EEF Çok Disiplinli Tasarım Projesi, 2026-2027 Güz: İki Tekerlekli Ev İçi Hasta Destek Robotu |
| **Hazırlayan** | Sefa Nurali Uçak (23015008), Kontrol ve Otomasyon Mühendisliği, Modül A ve E |
| **Toplantı** | 3. hafta danışman toplantısı, 19 Ekim 2026 (Parça Seçimi, Mimari ve Tasarım Toplantısı) |
| **Belge** | Parametre sürümü 0.6, üretim 18.12.2026. `parametreler.toml` dosyasından `python -m denge` ile üretilir. |

> **Danışman planındaki teslimat:** "Ters sarkaç matematiksel modeli, motor tork/hız hesapları ve ilaç kutusu yuvasının kütle merkezi analizi dokümanı."
>
> **Durum:** Teker ve batarya henüz alınmadı; motorlar alındı (§10) ama ölçülmedi. **Hiçbir fiziksel parametre ölçülmedi** (§2). Ön malzeme listesi, cdtp-robot.netlify.app'teki referans malzeme listesinden derlendi; Mete'nin seçimiyle kesinleşecek. Bu değerler belgede "ön liste" diye işaretlidir. Motor değerleri satıcının (direnc.net) veri sayfasından alındı ("[doğrulanamadı]"); listede olmayan değerler tahmini kaldı. Her değerin kaynağı ve makul aralığı parametre dosyasında yazılıdır. Parçalar gelince değerler ölçülecek, dosya güncellenecek ve belge aynı komutla yeniden üretilecek. Kontrol yöntemi 6. haftada seçilecek; model PID, LQR ve MPC'nin üçüne de temel olacak biçimde verilmiştir. §11'de bu modelin üstüne kapalı çevrim bir simülasyon (dijital ikiz) kuruldu: PID ve LQI kontrolcüleri, Kalman ve tamamlayıcı süzgeç simülasyonda çalışıyor, donanımda henüz çalışmadı.

## Özet

| Büyüklük | Değer | Bölüm |
|---|---|---|
| Toplam kütle (kutulu / kutusuz) | 1,31 / 1,26 kg | §2 |
| Aks → KM uzaklığı $l$ (kutusuz / kutulu, üst yuva) | 72,9 / 78,3 mm | §5.2 |
| Açık çevrim kararsız kutup (kutulu) | +11,41 1/s (zaman sabiti 88 ms) | §3.6 |
| ±10°'den bırakılınca gövdenin yere değmesi (motorlar enerjisiz) | 0,24–0,40 s (serbest/kilitli teker, ileri/geri) | §3.7 |
| ±10° toparlanma torku, istenen el hesabı (iki motor toplamı) | 0,196 N·m | §4.2 |
| Aynı iş, tam model, $T$ = 2,0 s referans manevra ($J_m$ = 0 … 0,0025 kg·m²) | 0,059 … 0,307 N·m | §4.3 |
| **Önerilen motor gereksinimi** (motor başına, teker milinde, batarya min. geriliminde) | **≥ 0,196 N·m (2,0 kgf·cm) @ 111 dev/dk; boşta devir > 147 dev/dk** | §4.5 |
| Enkoder | ≥ 1021 sayım / teker devri (x4 kod çözme sonrası) | §4.6 |
| **Kullanılan motor: JGB37-520 1000 RPM** | Boş pilde SF 1,14 (dolu 1,50), enkoder 440 / 1021 sayım | §10 |
| **Simülasyon (dijital ikiz)** | 1000 RPM ile ana matriste 128/128 alt test geçti; ±10° yerine boş pilde 27,4°'ye kadar toparlanır | §11 |
| **Önerilen yuva** | Üst plakada, aksın tam üstünde ($x = y = 0$), kutu yatık ve uzun kenarı yanal; boşluk ≤ 2 mm, duvar ≈ 20 mm | §5.5 |

**Öne çıkan bulgular**

1. **El hesabı ($m g l \sin 10° + J_O\ddot\theta$) muhafazakârdır, ama ne kadar muhafazakâr olduğu bilinmeyen motora bağlıdır.** Rotor ataleti ihmal edilirse ($J_m = 0$) tam modelde 10°'de tutma torku $m g l \sin 10°$'nin yalnızca %33'idir, çünkü tekeri ileri iten tork gövdeyi de doğrultur. Ancak teker miline yansıyan rotor ataleti $J_m = J_\text{rotor} N^2$ arttıkça bu etki kaybolur: $J_m$ = 0,0025 kg·m²'de tutma torku 4,5 katına çıkar ve referans manevra el hesabını aşar. Motor seçilene kadar el hesabı × emniyet katsayısı tasarım değeri olarak tutuldu (§4.3).
2. **Çekiş sınırı:** Zemine aktarılabilecek en büyük toplam tork ≈ 0,292 N·m'dir (μ = 0,7). Önerilen motor gereksinimi bunun üstündedir. Bu, böyle bir motorda tork darboğazı olmayacağı, sınırı zeminin koyacağı anlamına gelir. Kontrolcünün tork doyumu çekiş sınırına göre ayarlanmalıdır [öneri].
3. **$\sqrt{g/l}$ bu robot için yanıltıcıdır.** Tekerler hafif olduğundan serbest tekerli açık çevrim kutbu KM yüksekliğiyle monoton değişmez: batarya 3 → 23 cm taşınınca kutup 10,15 … 11,42 1/s aralığında kalır. $\sqrt{g/l}$ ise 12,12 → 10,24 1/s düşüş öngörür. Buna karşılık 10°'deki statik tork %40 artar (§5.4).
4. **Kutunun dengeye etkisi küçüktür.** Kutu (50 g, tahmini) toplam kütlenin %3,8'idir. Üst yuvada kutu eklenince $l$ 5,4 mm artar, kutup %−1,4 değişir. Bu yüzden aynı kazançlar kutulu ve kutusuz çalışmalıdır. Final testlerinin hepsi kutulu olduğundan kazançlar yine de kutuyla ayarlanmalıdır [öneri] (§5.2).
5. **Yere değme açısı ileri 58,9°, geri 74,2°'dir.** İleride sınırı IR/kontak modülü alt köşe belirler. Toparlanmadaki aşım bu açıya yaklaşırsa iki teker dışında bir parça yere değer ve alt test düşer (şartname §7). Aksa teker yarıçapından yakın parçalar hiç değmez (motor braketleri böyle) [öneri] (§5.6).
6. **Pasif kararlılık ön testi tasarım gereği sağlanır.** KM aksın üstünde olduğu sürece robot enerjisizken ±10°'den 0,24–0,40 s içinde düşer, yani 5 s sınırının yaklaşık 12 katı payla. KM aksın altına inerse robot pasif kararlı olur ve şartname §4.1 ihlal edilir; bu durum testlerde yakalanır (§3.7).
7. **Kullanılan motor JGB37-520 1000 RPM.** El hesabına göre robotu dengeler ve ±10°'den toparlar (boş pilde katsayısız pay 1,14), ama 2 kat emniyet yok, toparlanmayı motor sınırlar ve enkoder 440 sayımla hedefin altında (§10). Kapalı çevrim simülasyonu bu motorla final testlerinin geçtiğini gösteriyor (madde 8).
8. **Dijital ikiz: kullanılan motor final testlerini simülasyonda geçiyor.** Motor (PWM → akım → tork, pil, sürtünme, dişli boşluğu), teker kayması, MPU6050 ve enkoder modeli, 200 Hz döngü ve gecikmelerle 1000 RPM motor ana matriste 128/128 alt testi geçti; ±10° yerine boş pilde 27,4°'ye kadar toparlanıyor. Sonuç ölçülmemiş rotor ataletine ve dişli boşluğuna bağlı olduğu için motor ölçülmeli (§11).

---

## 1. Kapsam, kaynaklar ve varsayımlar

**Kaynak önceliği.** Haftalık görev ve teslimatlar için danışmanın ekip iş planı, teknik kısıtlar için teknik şartname TR v14 (24 Eylül 2026) esas alındı. Bu belgede kullanılan şartname maddeleri:

| Madde | İçerik | Bu belgede |
|---|---|---|
| §4.1 Mekanik düzen | Yalnız iki ana teker; üçüncü teker veya destek yok | Model iki tekerli; yere değme açısı §5.6 |
| §4.1 Aktif denge, pasif kararlılık ön testi | Enerjisizken ±10°'den bırakılınca 5 s içinde dik konuma dönmemeli, pasif dik kalmamalı | §3.7 |
| §4.1 Güç | Ana besleme ≤ 24 V DC | §4.5 batarya tablosu |
| §4.1 Yük | İlaç kutusu görev boyunca sabit kalır, gövdeye monte edilmez | §5 |
| §7 Ortak test protokolü | Düz, sert, kuru zemin; kutu bütün testlerde taşınır; iki teker dışı temas alt testi düşürür | §4.4, §5 |
| §8 Ö1 | 30 s denge; ≈1 m ileri/geri + 3 s dur; ±10°'den 10 s içinde toparlanma | §4.1–4.3 |
| §8 Ö2 | ≈0,5 m ileri/geri, ≈90° dönüş, 2 s içinde tepki | §4.1 |

**Şartnamede hız veya süre sınırı yoktur.** Ö1/Ö2 hareketleri için süre yalnız tepki (2 s) ve bekleme (3 s) olarak tanımlıdır. Bu yüzden hareket süreleri bu belgede tasarım hedefi olarak seçildi ve [öneri] diye işaretlendi (§2.4).

**Varsayımlar.** Rijit gövde; tekerler kaymadan yuvarlanır ve yanal kaymaz; zemin düz ve yataydır (§7); tekerler ince disktir; motor endüktansı ihmal edilir; kutu yuvada gövdeyle birlikte hareket eder (kayma etkisi §5.3'te ayrıca ele alındı).

**Etiketler.** *tahmini*: ölçülmemiş fiziksel değer. *[öneri]*: danışman planında veya şartnamede bulunmayan, bu belgenin önerdiği seçim. *[doğrulanamadı]*: kaynaklarda doğrulanamayan bilgi.

## 2. Parametreler

### 2.1 Robotun fiziksel parametreleri (hiçbiri ölçülmedi)

Aşağıdaki 38 parametre `parametreler.toml` dosyasından otomatik alınmıştır. Durumlar: **ön liste** = ön malzeme listesi (cdtp-robot.netlify.app'teki referans malzeme listesinden derlendi; Mete'nin seçimiyle kesinleşecek), **[doğrulanamadı]** = satıcı veri sayfası (ürünle eşleştiği doğrulanamadı), **tahmini** = listede olmayan, mühendislik tahmini. Testler, fiziksel bir parametrenin bu üçü ve "ölçülmüş" dışında bir durumla girilmesini engeller.

| Parametre | Değer | Birim | Aralık | Durum | Kaynak |
| --- | ---: | --- | ---: | --- | --- |
| `teker.yaricap` | 0,0325 | m | 0,03 – 0,05 | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Malzeme): 65 mm lastik tekerlek. Mete'nin seçimiyle kesinleşecek; ölçülmedi. |
| `teker.kutle` | 0,06 | kg | 0,03 – 0,12 | tahmini | Mühendislik tahmini: kauçuk lastik + göbek + kaplin, teker başına 30–120 g. |
| `teker.atalet_katsayisi` | 0,5 | - | 0,5 – 0,9 | tahmini | J_w = k·m_w·r². Dolu disk için k = 0,5; kütlesi lastikte toplanan tekerde k 1'e yaklaşır. |
| `teker.genislik` | 0,025 | m | 0,015 – 0,04 | tahmini | Mühendislik tahmini (yalnız çizim için). |
| `teker.iz_genisligi` | 0,2 | m | 0,15 – 0,25 | tahmini | Mühendislik tahmini: iki teker merkezi arası = şasi genişliği (~0,16 m) + motor/göbek payı. |
| `motor.rotor_ataleti_yansimis` | 0 | kg·m² | 0 – 0,0025 | tahmini | Bilinmiyor, nominalde ihmal edildi. Teker miline yansıyan değer J_rotor·N². Veri sayfasında varsa oradan alınacak, yoksa serbest yavaşlama (coast-down) deneyiyle tanılanacak. Aralığın üst sınırı kaba tahmin [doğrulanamadı]. |
| `motor.viskoz_surtunme` | 0 | N·m·s/rad | 0 – 0,02 | tahmini | Bilinmiyor, nominalde ihmal edildi. Teker–gövde arası redüktör viskoz sürtünmesi; motor seçilince tanılanacak. Aralık kaba tahmin [doğrulanamadı]. |
| `batarya.seri_hucre` | 3 | - | 3 – 6 | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Malzeme): 3 × Orion 18650P 2450 mAh Li-ion hücre, seri (3S). Mete'nin seçimiyle kesinleşecek; ölçülmedi. |
| `batarya.hucre_gerilimi_min` | 3,3 | V | 2,5 – 3,3 | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Şema › Hesaplar): '9,9 V boş pil' = 3 × 3,3 V. Mete'nin seçimiyle kesinleşecek; ölçülmedi. |
| `batarya.hucre_gerilimi_nominal` | 3,7 | V | 3,6 – 3,7 | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Şema › Batarya ve BMS): 3 × 3,7 V = 11,1 V. Mete'nin seçimiyle kesinleşecek; ölçülmedi. |
| `batarya.hucre_gerilimi_max` | 4,2 | V | 4,1 – 4,2 | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Malzeme): dolu 12,6 V = 3 × 4,2 V. Mete'nin seçimiyle kesinleşecek; ölçülmedi. |
| `govde.motor.kutle` | 0,15 | kg | 0,08 – 0,2 | [doğrulanamadı] | rcdrone JGB37-520 listesi, 12 V / 10000 RPM referans serisi, 1:18,8 (530 RPM) satırı: 150 g [doğrulanamadı]. Motor modeli ön malzeme listesinden (JGB37-520 12 V 530 RPM). |
| `govde.motor.konum` | (0,000; 0,055; 0,000) | m | - | tahmini | Tahmini yerleşim: motor mili teker aksıyla eş eksenli (z = 0), gövde tekerin iç tarafında. |
| `govde.motor.boyut` | (0,037; 0,070; 0,037) | m | - | tahmini | Tahmini motor zarfı: Ø37 × 70 mm sınıfı. |
| `govde.sasi.kutle` | 0,34 | kg | 0,25 – 0,45 | tahmini | Tahmini: 3 × 3 mm pleksi plaka (ön liste) 8 × 16 cm varsayımıyla ~135 g + 8 × (30 + 50 mm) M3 metal distans (ön liste) ~100 g + 2 × 1,5 mm çelik L braket ~80 g + vida ~20 g. Tartılmadı. |
| `govde.sasi.konum` | (0,000; 0,000; 0,105) | m | - | tahmini | Alt plaka altı (0,022 m) ile üst plaka üstü (0,188 m) arasının ortası; kat düzeni ön listeden (3 kat, katlar arası 80 mm), alt plaka yüksekliği tahmini. |
| `govde.sasi.boyut` | (0,080; 0,160; 0,166) | m | - | tahmini | Tahmini plaka ölçüsü 8 × 16 cm; yükseklik ön listedeki kat düzeninden (2 × 80 mm + plaka kalınlıkları). |
| `govde.elektronik.kutle` | 0,2 | kg | 0,1 – 0,3 | tahmini | Mühendislik tahmini: ön malzeme listesindeki ESP32, 2 × BTS7960, LM2596, 3S BMS, MPU6050, kablo/XT60/klemens toplamı; kütleler listede yok, tartılmadı. |
| `govde.elektronik.konum` | (0,000; 0,000; 0,045) | m | - | tahmini | Tahmini: alt katta (alt plaka üstü 0,025 m). Ön liste: IMU teker eksenine yakın ve ortada. |
| `govde.elektronik.boyut` | (0,070; 0,120; 0,040) | m | - | tahmini | Tahmini zarf. |
| `govde.batarya.kutle` | 0,16 | kg | 0,13 – 0,22 | tahmini | Tahmini: ön liste 3 hücre (3S1P, Orion 18650P) diyor; 3 × ~45–48 g (tipik 18650) + 3'lü pil yuvası. Tartılmadı. |
| `govde.batarya.konum` | (0,000; 0,000; 0,116) | m | - | tahmini | Ön liste: batarya orta katta önerilir, ilk denemede alt ve orta kat karşılaştırılacak. Orta plaka üstü 0,105 m + paket yarı yüksekliği (tahmini). |
| `govde.batarya.boyut` | (0,060; 0,080; 0,021) | m | - | tahmini | Tahmini: 3 × 18650 (Ø18 × 65 mm, ön liste sözlüğü) yan yana, 3'lü yuvada. |
| `govde.acil_durdurma.kutle` | 0,04 | kg | 0,02 – 0,1 | tahmini | Mühendislik tahmini; ön liste metal mantar buton seçmiş (Chint NP2-BE102), kütlesi listede yok. |
| `govde.acil_durdurma.konum` | (0,000; 0,065; 0,205) | m | - | tahmini | Ön liste: acil stop üst katta, kolay erişilir. Konum tahmini (üst plaka üstü 0,188 m + yarım buton yüksekliği). |
| `govde.acil_durdurma.boyut` | (0,030; 0,030; 0,030) | m | - | tahmini | Tahmini zarf. |
| `govde.ir_ve_sarj_kontaklari.kutle` | 0,05 | kg | 0,02 – 0,1 | tahmini | Mühendislik tahmini; Ömer Faruk'un istasyon/IR tasarımına bağlı. |
| `govde.ir_ve_sarj_kontaklari.konum` | (0,045; 0,000; 0,035) | m | - | tahmini | Ön liste: IR alıcılar ve şarj plakaları robotun önünde (listenin bir yerinde plakalar 'arkada' deniyor; liste kendi içinde tutarsız). Yükseklik tahmini (alt kat). |
| `govde.ir_ve_sarj_kontaklari.boyut` | (0,010; 0,100; 0,030) | m | - | tahmini | Tahmini zarf. |
| `govde.zarf.x_aralik` | (−0,040; 0,040) | m | - | tahmini | Tahmini gövde derinliği 8 cm, aksa göre simetrik. |
| `govde.zarf.z_aralik` | (0,022; 0,188) | m | - | tahmini | Alt plaka altı 0,022 m (tahmini) ile üst plaka üstü 0,188 m; plakalar arası 80 mm ön listedeki kat düzeninden. |
| `govde.braket_alt_kose` | (0,020; −0,022) | m | - | tahmini | Motor L braketinin en alt-ön köşesi (x, z). Braket alt plakanın altına asılı varsayıldı (tahmini); ölçü rcdrone L braket çiziminden: 1,5 mm, 40 mm geniş, 47 mm dikey [doğrulanamadı]. |
| `yuk.kutu.kutle` | 0,05 | kg | 0,02 – 0,15 | tahmini | Aspirin 500 mg 20 tablet kutusu (ekip kararı). Ölçü ve kütlesi bulunamadı; mevcut tahmin korunuyor, kutu tartılınca güncellenecek. |
| `yuk.kutu.boyut` | (0,050; 0,100; 0,025) | m | - | tahmini | Aspirin 500 mg 20 tablet kutusu; ölçüsü bulunamadı, tahmini ölçü [x, y, z] 5 × 10 × 2,5 cm (yatık, uzun kenarı yanal). Ölçülünce güncellenecek. |
| `yuk.kutu.surtunme` | 0,3 | - | 0,2 – 0,5 | tahmini | Mühendislik tahmini: karton – PLA/akrilik statik sürtünme katsayısı. |
| `yuk.yuva.kutle` | 0,05 | kg | 0,02 – 0,1 | tahmini | Mühendislik tahmini; ön liste 3 mm pleksi cep diyor, kütlesi listede yok. |
| `zemin.surtunme` | 0,7 | - | 0,5 – 0,9 | tahmini | Mühendislik tahmini: kauçuk teker ile düz, sert, kuru iç mekân zemini (şartname §7) arası statik sürtünme. |
| `elektrik.sigorta` | 5 | A | - | ön liste | Ön malzeme listesi (cdtp-robot.netlify.app referans malzeme listesi › Malzeme ve Şema › Hesaplar): motor hattında 5 A bıçak sigorta; sık atarsa 7,5 A. Mete'nin seçimiyle kesinleşecek. |

### 2.2 Kütle bütçesi ve yerleşim

Gövde, tahmini bileşenlerin kütle ve konumlarından kurulmuştur (Şekil 1). Bileşenler dikdörtgen prizma olarak alınmış, atalet tensörü paralel eksen teoremiyle hesaplanmıştır.

| Bileşen | Kütle [g] | x [mm] | z [mm] | Gövde kütlesindeki pay | m·z katkısı [g·m] |
| --- | ---: | ---: | ---: | ---: | ---: |
| Motor + redüktör + enkoder (sol) | 150 | 0 | 0 | %12,6 | 0,0 |
| Motor + redüktör + enkoder (sağ) | 150 | 0 | 0 | %12,6 | 0,0 |
| Şasi yapısı | 340 | 0 | 105 | %28,6 | 35,7 |
| Elektronik (MCU, IMU, sürücü, BMS) | 200 | 0 | 45 | %16,8 | 9,0 |
| Batarya paketi | 160 | 0 | 116 | %13,4 | 18,6 |
| Acil durdurma anahtarı | 40 | 0 | 205 | %3,4 | 8,2 |
| IR alıcı + şarj kontakları | 50 | 45 | 35 | %4,2 | 1,8 |
| Kutu yuvası | 50 | 0 | 198 | %4,2 | 9,9 |
| İlaç kutusu | 50 | 0 | 200 | %4,2 | 10,0 |
| **Gövde toplamı** (tekerler hariç) | **1190** | 1,9 | 78,3 | %100 | 93,1 |
| Tekerler (2 adet, aksta) | 120 | 0 | 0 | - | 0 |

![Şekil 1](sekiller/sekil_01_yerlesim.png)

*Şekil 1: Tahmini yerleşim, yan ve ön görünüş. Koordinat orijini teker aksının orta noktasıdır; x ileri, z gövde ekseni boyunca yukarıdır. Turuncu: ilaç kutusu (önerilen üst yuvada). Siyah noktalar kutusuz ve kutulu kütle merkezi; mavi çizgi vuruş merkezi (§5.5). Soldaki işaretler değerlendirilen üç yuva yüksekliğidir.*

### 2.3 Modele giren türetilmiş parametreler

| Büyüklük | Sembol | Kutusuz | Kutulu | Birim |
| --- | :---: | ---: | ---: | --- |
| Gövde kütlesi (motor statoru dahil) | $m_b$ | 1,140 | 1,190 | kg |
| Aks → gövde KM uzaklığı | $l$ | 72,9 | 78,3 | mm |
| Yunuslama ataleti (KM'de) | $I_{yy}$ | 5,27 | 6,06 | g·m² |
| Yuvarlanma ataleti (KM'de) | $I_{xx}$ | 7,14 | 7,97 | g·m² |
| Sapma ataleti (KM'de) | $I_{zz}$ | 2,80 | 2,85 | g·m² |
| Teker kütlesi (bir) | $m_w$ | 60 | 60 | g |
| Teker dönme ataleti (bir) | $J_w$ | 31,7 | 31,7 | g·cm² |
| Teker yarıçapı / iz genişliği | $r$, $d$ | 32,5 / 200 | 32,5 / 200 | mm |
| Yansıyan rotor ataleti / viskoz sürtünme | $J_m$, $b$ | 0 / 0 (ihmal) | 0 / 0 (ihmal) | kg·m², N·m·s |

### 2.4 Şartname değerleri ve tasarım hedefleri

| Parametre | Değer | Birim | Durum | Kaynak |
| --- | ---: | --- | --- | --- |
| `yuk.yuva.duvar_yuksekligi` | 0,02 | m | [öneri] | Kutu yüksekliğinin ~%80'i [öneri]; kutunun KM'si duvar üst kenarının altında kalır. |
| `yuk.yuva.bosluk` | 0,002 | m | [öneri] | Kutu ile yuva duvarı arası boşluk, her yönde [öneri]. Mete üretecek. |
| `yuk.yuva.x` | 0 | m | [öneri] | Yuva tam aksın üstünde [öneri]: kutu takılıp çıkarılınca denge açısı (trim) değişmesin. |
| `yuk.yuva.secenek.ust` | 0,188 | m | [öneri] | Üst plakanın üstü (ön liste: kutu en üstte). Alt plaka 0,025 m (tahmini) + 2 × 80 mm (ön liste) + 3 mm plaka. |
| `yuk.yuva.secenek.orta` | 0,108 | m | [öneri] | Orta plakanın üstü, bataryanın yanında (alt plaka + 80 mm + 3 mm). |
| `yuk.yuva.secenek.alt` | 0,028 | m | [öneri] | Alt plakanın üstü, elektronikle aynı katta. |
| `yuk.yuva.onerilen` | ust | - | [öneri] | Doküman §5.5'teki karşılaştırmanın sonucu [öneri]. |
| `sartname.max_gerilim` | 24 | V | şartname | Şartname TR v14 §4.1 Güç: ana besleme en fazla 24 V DC. |
| `sartname.pasif_test_acisi` | 10 | ° | şartname | Şartname TR v14 §4.1 Pasif kararlılık ön testi: +10° ve −10°. |
| `sartname.pasif_test_suresi` | 5 | s | şartname | Şartname TR v14 §4.1: 5 s içinde dik konuma dönmemeli / pasif dik kalmamalı. |
| `sartname.toparlanma_acisi` | 10 | ° | şartname | Şartname TR v14 §8 Ö1-4: yaklaşık +10° ve −10° başlangıç eğimi. |
| `sartname.toparlanma_suresi` | 10 | s | şartname | Şartname TR v14 §8 Ö1-4: 10 s içinde toparlanma. |
| `sartname.o1_mesafe` | 1 | m | şartname | Şartname TR v14 §8 Ö1-2/Ö1-3: yaklaşık 1 m ileri ve geri. |
| `sartname.o1_bekleme` | 3 | s | şartname | Şartname TR v14 §8 Ö1-2/Ö1-3: 3 s durma. |
| `sartname.o2_mesafe` | 0,5 | m | şartname | Şartname TR v14 §8 Ö2: ileri/geri komutunda yaklaşık 0,5 m. |
| `sartname.o2_donus` | 90 | ° | şartname | Şartname TR v14 §8 Ö2: dönüş komutunda yaklaşık 90°. |
| `sartname.komut_tepki_suresi` | 2 | s | şartname | Şartname TR v14 §7 ve §8 Ö2: fiziksel tepki 2 s içinde. |
| `hedef.o1_sure` | 4 | s | [öneri] | Şartnamede süre sınırı yok. 1 m için 4 s (ort. 0,25 m/s): iç mekân için güvenli, kameranın izleyebileceği hız [öneri]. |
| `hedef.o2_sure` | 3 | s | [öneri] | Şartnamede süre sınırı yok. 0,5 m için 3 s [öneri]. |
| `hedef.donus_sure` | 2 | s | [öneri] | Şartnamede süre sınırı yok. 90° yerinde dönüş için 2 s [öneri]. |
| `hedef.profil_ivme_orani` | 0,25 | - | [öneri] | Trapez hız profili: sürenin %25'i hızlanma, %25'i yavaşlama [öneri]. |
| `hedef.hiz_payi` | 1,5 | - | [öneri] | Motor, seyir tepe hızının 1,5 katına kadar tork verebilmeli: denge düzeltmeleri için hız payı [öneri]. |
| `hedef.el_toparlanma_suresi` | 0,5 | s | [öneri] | El hesabındaki dinamik pay için θ'nın 10°'den 0°'a dönüş süresi (bang-bang profil) [öneri]. |
| `hedef.referans_manevra_suresi` | 2 | s | [öneri] | Kontrolcüden bağımsız referans toparlanma manevrasının süresi (durağandan durağana) [öneri]. Şartname sınırı 10 s. |
| `hedef.emniyet_katsayisi` | 2 | - | [öneri] | Tork emniyet katsayısı [öneri]: parametreler tahmini, kontrolcü aşımı, batarya gerilim düşümü, ölü bölge. |
| `hedef.kontrol_frekansi` | 200 | Hz | [öneri] | Denge döngüsü frekansı [öneri]; kararsız kutbun (~10 rad/s) çok üstünde. |
| `hedef.hiz_kestirim_penceresi` | 0,01 | s | [öneri] | Enkoderden hız kestirimi için sayım penceresi (200 Hz'de 2 örnek) [öneri]. |
| `hedef.hiz_cozunurlugu` | 0,02 | m/s | [öneri] | Ö1'deki 3 s durmada hız kestiriminin bir sayımlık nicemleme adımı en fazla 2 cm/s olsun [öneri]. |
| `hedef.yere_degme_min` | 25 | ° | [öneri] | ±10° başlangıç + toparlanmadaki aşım payı. İki teker dışında bir parçanın yere değmesi alt testi düşürür (şartname §7) [öneri]. |

## 3. Matematiksel model

### 3.1 Koordinatlar

Genelleştirilmiş koordinatlar $q = (X, Y, \psi, \theta, \varphi_R, \varphi_L)$:

- $X, Y$: aks orta noktasının zemindeki konumu; $x$: yön boyunca alınan yol ($\dot x = v$),
- $\psi$: sapma (yaw), sola dönüş pozitif,
- $\theta$: gövde eğimi (pitch), **ileri eğim pozitif** (KM aksın önüne geçer),
- $\varphi_R, \varphi_L$: sağ/sol teker dönüş açısı.

Girişler teker millerindeki motor torklarıdır: $\tau_R, \tau_L$. Motor torku teker ile gövde arasında etkir, yani tepkisi gövdeye gelir. Tekerler kaymadan yuvarlanır ve yanal kaymaz:

$$
r\dot\varphi_R = v + \tfrac{d}{2}\dot\psi,\qquad r\dot\varphi_L = v - \tfrac{d}{2}\dot\psi,\qquad -\dot X\sin\psi + \dot Y\cos\psi = 0 .
$$

Bu kısıtlar holonom değildir. Bu yüzden Lagrange denklemleri tüm koordinatlarda yazılır ve kısıtlara uyan serbest hızlar $\nu = (v, \dot\psi, \dot\theta)$ üzerine izdüşürülür. Bu yöntem Lagrange–d'Alembert ilkesidir: kısıt kuvvetleri iş yapmadığı için izdüşümde düşer.

### 3.2 Lagrange formülasyonu

Gövde KM'si $(X + l\sin\theta\cos\psi,\; Y + l\sin\theta\sin\psi,\; r + l\cos\theta)$ noktasındadır. Gövdenin açısal hızı gövde eksenlerinde $(-\dot\psi\sin\theta,\; \dot\theta,\; \dot\psi\cos\theta)$ olur. Kinetik ve potansiyel enerji:

$$
T = \tfrac12 m_b \lVert \dot{\mathbf p}_b \rVert^2 + \tfrac12\left(I_{xx}\dot\psi^2\sin^2\theta + I_{yy}\dot\theta^2 + I_{zz}\dot\psi^2\cos^2\theta\right)
 + \sum_{i=R,L}\left[\tfrac12 m_w \lVert \dot{\mathbf p}_i \rVert^2 + \tfrac12 J_w\dot\varphi_i^2 + \tfrac12 K_w\dot\psi^2 + \tfrac12 J_m(\dot\varphi_i - \dot\theta)^2\right]
$$

$$
V = m_b g\, l\cos\theta, \qquad \mathcal L = T - V .
$$

Son terim, rotor ataletinin teker miline yansımasıdır ($J_m = J_\text{rotor}N^2$). Motor ve redüktör sürtünmesi ($b$) teker–gövde bağıl hızıyla orantılıdır. Genelleştirilmiş kuvvetler:

$$
Q_{\varphi_i} = \tau_i - b(\dot\varphi_i - \dot\theta), \qquad Q_\theta = -\sum_i\left[\tau_i - b(\dot\varphi_i - \dot\theta)\right].
$$

Türetim `denge/model.py` içinde sembolik olarak (sympy) yapılmış ve aşağıdaki el ile yazılmış biçimle birebir eşleştirilmiştir (test: `test_sembolik_turetim_el_ile_yazilan_denklemlerle_ayni`).

### 3.3 Doğrusal olmayan hareket denklemleri

Kısaltmalar:

$$
M_x = m_b + 2m_w + \frac{2(J_w + J_m)}{r^2},\quad
a_{12}(\theta) = m_b l\cos\theta - \frac{2J_m}{r},\quad
a_{22} = I_{yy} + m_b l^2 + 2J_m,
$$

$$
J_\psi(\theta) = I_{xx}\sin^2\theta + I_{zz}\cos^2\theta + m_b l^2\sin^2\theta + 2K_w + \frac{m_w d^2}{2} + \frac{(J_w + J_m)\,d^2}{2r^2},
\qquad \omega_b = \frac{v}{r} - \dot\theta .
$$

**İleri hareket ($v$):**

$$
M_x\dot v + a_{12}(\theta)\ddot\theta - m_b l\sin\theta\,(\dot\theta^2 + \dot\psi^2) = \frac{\tau_R + \tau_L}{r} - \frac{2b}{r}\,\omega_b
$$

**Sapma ($\psi$):**

$$
J_\psi(\theta)\ddot\psi + 2(I_{xx} - I_{zz} + m_b l^2)\sin\theta\cos\theta\,\dot\theta\dot\psi + m_b l\sin\theta\, v\dot\psi = \frac{d}{2r}(\tau_R - \tau_L) - \frac{b\,d^2}{2r^2}\dot\psi
$$

**Eğim ($\theta$):**

$$
a_{12}(\theta)\dot v + a_{22}\ddot\theta - (I_{xx} - I_{zz} + m_b l^2)\sin\theta\cos\theta\,\dot\psi^2 - m_b g l\sin\theta = -(\tau_R + \tau_L) + 2b\,\omega_b
$$

İleri denklemdeki $m_b l\sin\theta\,\dot\psi^2$ ve sapma denklemindeki $m_b l\sin\theta\, v\dot\psi$ terimleri holonom olmayan kısıttan gelir: dönerken öne eğik KM bir çember üzerinde hareket eder. Bu terimler naif Lagrange yazımında (x'i sıradan koordinat sayınca) kaybolur.

Tekerler gövdeye kilitliyse (redüktör geri sürülemezse) robot tek parça yuvarlanır ve tek serbestlik dereceli olur:

$$
\left[I_{yy} + 2J_w + m_b(l^2 + 2lr\cos\theta + r^2) + 2m_w r^2\right]\ddot\theta - m_b l r\sin\theta\,\dot\theta^2 - m_b g l\sin\theta = 0 .
$$

### 3.4 θ = 0 civarında doğrusallaştırma

$\theta \approx 0$, $\dot\theta \approx 0$, $v \approx 0$, $\dot\psi \approx 0$ için $\sin\theta \approx \theta$, $\cos\theta \approx 1$ alınır ve ikinci dereceden terimler atılır. Bu durumda eğim/ileri ile sapma **ayrışır**:

$$
\underbrace{\begin{bmatrix} M_x & a_{12} \\ a_{12} & a_{22}\end{bmatrix}}_{\mathbf M}\begin{bmatrix}\ddot x \\ \ddot\theta\end{bmatrix}
= \begin{bmatrix} 0 \\ m_b g l \end{bmatrix}\theta
+ 2b\begin{bmatrix} -1/r^2 & 1/r \\ 1/r & -1 \end{bmatrix}\begin{bmatrix}\dot x \\ \dot\theta\end{bmatrix}
+ \begin{bmatrix} 1/r \\ -1 \end{bmatrix} u,
\qquad J_{\psi 0}\,\ddot\psi = \frac{d}{2r}u_\psi - \frac{b\,d^2}{2r^2}\dot\psi
$$

Burada $u = \tau_R + \tau_L$ (ortak tork), $u_\psi = \tau_R - \tau_L$ (fark tork), $a_{12} = m_b l - 2J_m/r$ ve $J_{\psi 0} = J_\psi(0)$'dır. Motorlara verilecek komut $\tau_{R,L} = (u \pm u_\psi)/2$ olur. Doğrusallaştırmanın doğruluğu, doğrusal olmayan modelin sayısal Jakobiyeniyle karşılaştırılarak test edilmiştir ($b \neq 0$, $J_m \neq 0$ dahil).

Nominal (kutulu) değerler: $M_x = 1{,}370$ kg, $a_{12} = 0{,}09316$ kg·m, $a_{22} = 0{,}01335$ kg·m², $\Delta = M_x a_{22} - a_{12}^2 = 0{,}009614$ kg²·m², $m_b g l = 0{,}9136$ N·m, $J_{\psi 0} = 0{,}004683$ kg·m².

### 3.5 Durum-uzay modeli (A, B, C, D)

**Eğim + ileri alt sistemi.** Durum $\mathbf x = [x,\ \dot x,\ \theta,\ \dot\theta]^\mathsf{T}$, giriş $u = \tau_R + \tau_L$ [N·m]. $b = 0$ için kapalı biçim:

$$
A = \begin{bmatrix} 0 & 1 & 0 & 0 \\ 0 & 0 & -\dfrac{a_{12}\,m_b g l}{\Delta} & 0 \\ 0 & 0 & 0 & 1 \\ 0 & 0 & \dfrac{M_x\, m_b g l}{\Delta} & 0 \end{bmatrix},\qquad
B = \begin{bmatrix} 0 \\ \dfrac{a_{22} + a_{12} r}{r\Delta} \\ 0 \\ -\dfrac{M_x r + a_{12}}{r\Delta} \end{bmatrix},\qquad
C = I_4,\qquad D = 0_{4\times 1}.
$$

Sayısal (kutulu, nominal, SI birimler):

$$
A = \begin{bmatrix} 0 & 1 & 0 & 0 \\ 0 & 0 & -8{,}853 & 0 \\ 0 & 0 & 0 & 1 \\ 0 & 0 & 130{,}2 & 0 \end{bmatrix},\qquad B = \begin{bmatrix} 0 \\ 52{,}42 \\ 0 \\ -440{,}7 \end{bmatrix} .
$$

$C = I_4$ seçimi, durumların hepsinin ölçüldüğünü varsayar: $x, \dot x$ enkoderden, $\theta$ 5. haftanın filtresinden, $\dot\theta$ jiroskoptan gelir. $B_4 < 0$ olması şu demektir: ileri tork gövdeye geri yönde tepki uygular.

**Sapma alt sistemi.** Durum $[\psi,\ \dot\psi]^\mathsf{T}$, giriş $u_\psi = \tau_R - \tau_L$:

$$
A_\psi = \begin{bmatrix} 0 & 1 \\ 0 & 0 \end{bmatrix},\qquad B_\psi = \begin{bmatrix} 0 \\ 657{,}0 \end{bmatrix},\qquad C_\psi = I_2,\qquad D_\psi = 0 .
$$

**Ayrık model (MPC veya ayrık LQR için).** Sıfırıncı derece tutucu (ZOH), $T_s$ = 5 ms (200 Hz [öneri]):

$$
A_d = \begin{bmatrix} 1 & 0{,}0050000 & -1{,}1069\times 10^{-4} & -1{,}8447\times 10^{-7} \\ 0 & 1 & -0{,}044289 & -1{,}1069\times 10^{-4} \\ 0 & 0 & 1{,}0016 & 0{,}0050027 \\ 0 & 0 & 0{,}65129 & 1{,}0016 \end{bmatrix},\qquad B_d = \begin{bmatrix} 6{,}554\times 10^{-4} \\ 0{,}2622 \\ -0{,}005510 \\ -2{,}204 \end{bmatrix} .
$$

**Kontrol edilebilirlik ve gözlenebilirlik.** $(A, B)$ kontrol edilebilirlik rangı 4/4'tür, yani tam. $C = [x;\ \theta]$ ile (enkoder + IMU) gözlenebilirlik rangı 4/4'tür. Yalnız $\theta$ ölçülürse rang 2/4'e düşer: konum ve hız gözlenemez, bu yüzden enkoder şarttır (§4.6).

**Motor seçilince gerilim girişi.** Endüktans ihmal edilirse redüktörlü DC motor teker milinde $\tau = (K_t/R)V - (K_t K_e/R)\,\omega_b$ verir. İki motora aynı $V$ uygulanırsa model, $b \to b + K_tK_e/R$ ve $B \to B\cdot 2K_t/R$ değişiklikleriyle aynı kalır (`model.gerilim_girisli_durum_uzay`). $K_t, K_e, R$ değerleri veri sayfasından hesaplanır (`motor.MotorAdayi.motor_modeli`).

### 3.6 Transfer fonksiyonları ve açık çevrim kutuplar

$b = 0$ için kapalı biçimler:

$$
G_\theta(s) = \frac{\Theta(s)}{U(s)} = \frac{-K_\theta}{s^2 - p^2},\qquad
K_\theta = \frac{M_x r + a_{12}}{r\Delta},\qquad p^2 = \frac{M_x\, m_b g l}{\Delta}
$$

$$
G_x(s) = \frac{X(s)}{U(s)} = \frac{K_x\,(s^2 - z^2)}{s^2\,(s^2 - p^2)},\qquad
K_x = \frac{a_{22} + a_{12} r}{r\Delta},\qquad z^2 = \frac{m_b g l}{a_{22} + a_{12} r},
\qquad
G_\psi(s) = \frac{\Psi(s)}{U_\psi(s)} = \frac{d/(2rJ_{\psi 0})}{s^2}
$$

Sayısal (kutulu):

$$
G_\theta(s) = \frac{-440{,}7}{s^2 - 130{,}2} = \frac{-440{,}7}{(s - 11{,}41)(s + 11{,}41)},\qquad
G_x(s) = \frac{52{,}42\,(s^2 - 55{,}77)}{s^2\,(s^2 - 130{,}2)},\qquad
G_\psi(s) = \frac{657{,}0}{s^2}
$$

|  | Kutusuz [1/s] | Kutulu [1/s] |
| --- | ---: | ---: |
| Eğim kutupları (serbest teker, $u$ girişi) | ±11,57, 0, 0 | ±11,41, 0, 0 |
| Kilitli teker kutbu (redüktör geri sürülemezse) | ±6,71 | ±6,62 |
| Noktasal kütle, sabit pivot: $\sqrt{g/l}$ | 11,60 | 11,19 |
| $X/U$ sıfırları | ±7,62 | ±7,47 |
| Sapma kutupları | 0, 0 | 0, 0 |

![Şekil 2](sekiller/sekil_02_kutuplar.png)

*Şekil 2: Eğim alt sisteminin açık çevrim kutupları. Sağ yarı düzlemde bir kutup (+11,41 1/s) vardır, yani sistem açık çevrimde kararsızdır (test: `test_en_az_bir_kutup_sag_yari_duzlemde`). Turuncu: bilinmeyen rotor ataleti için örnek $J_m$ = 0,001 kg·m². Halkalar $X/U$'nun sıfırlarıdır.*

**Yorum ve kontrol tasarımına etkisi:**

- Kararsız kutup +11,41 1/s'dir, yani eğim hatası her 88 ms'de $e$ katına büyür. Önerilen 200 Hz döngü frekansı ($2\pi f$ = kutbun 110 katı) bunun için rahat bir paydır [öneri].
- $G_x$'te sağ yarı düzlemde bir sıfır vardır ($z$ = +7,47 1/s). Robot ileri gitmek için önce tekeri geri kaçırıp gövdeyi öne yatırmak zorundadır; bu, minimum fazlı olmayan davranıştır ve konum döngüsünün bant genişliğini sınırlar. Ö1'deki 1 m harekette bu geri kaçış milimetre düzeyindedir (§4.1).
- **PID:** iç döngü $G_\theta$, dış döngü (konum/hız) $G_x$. **LQR:** $(A, B)$ ve $C = I_4$; sapma için ayrıca $(A_\psi, B_\psi)$. **MPC:** $(A_d, B_d)$ ile tork sınırı (§4.4 çekiş sınırı) ve eğim sınırı (§5.6 yere değme açısı) kısıt olarak girilebilir.

### 3.7 Açık çevrim düşme simülasyonu (±10°)

Robot durağan hâlde ±10°'den bırakılır ve motorlar enerjisizdir ($u = 0$). Redüktörün geri sürülebilirliği motor seçilmeden bilinmediği için iki uç durum simüle edildi: **serbest teker** (redüktör serbest döner) ve **kilitli teker** (redüktör geri sürülemez, robot tek parça yuvarlanır). Simülasyon gövde yere değince durur (yere değme açısı ileri 58,9°, geri 74,2°, §5.6).

![Şekil 3](sekiller/sekil_03_dusme.png)

*Şekil 3: ±10°'den açık çevrim düşme. Kesikli çizgi doğrusal model. İleri düşüşte gövde serbest tekerde 0,24 s'de, kilitli tekerde 0,37 s'de yere değer; geri düşüş, yere değme açısı farklı olduğu için biraz daha uzun sürer. Dinamik olarak ±10° düşmeler birbirinin aynadaki görüntüsüdür (test edildi).*

| Durum | Yere değme süresi | Aks yer değiştirmesi |
|---|---:|---:|
| Doğrusal olmayan, serbest teker | 0,236 s | 4,6 cm (gövdenin tersine) |
| Doğrusal olmayan, kilitli teker | 0,370 s | 2,8 cm (gövdeyle aynı yöne yuvarlanır) |
| Doğrusal model ($\theta_0\cosh pt$), serbest teker | 0,216 s | - |

**4. hafta pasif kararlılık ön testi için öngörü:** Hem serbest hem kilitli teker durumunda, iki yönde de robot 5 s sınırının çok altında (0,24–0,40 s) düşer ve dikliğe hiç yaklaşmaz. Bu sonuç $l > 0$ olduğu sürece geçerlidir. Model, KM aksın altına indirildiğinde ($l < 0$) kararsız kutbun kaybolduğunu ve robotun pasif kararlı hâle geldiğini de gösterir (test: `test_km_aks_altindaysa_robot_pasif_kararli_olur`). Bu yüzden ağır parçaların (batarya) aksın altına taşınmaması gerekir. 4. hafta toplantısında kronometreyle ölçülecek düşme süresi bu öngörüyle karşılaştırılacaktır [öneri].

Doğrusal model yere değme süresini %8 kısa öngörür; ±10° civarında iki model örtüşür (Şekil 3), yani bu bölgede doğrusal model kontrol tasarımı için yeterlidir.

### 3.8 Bilinmeyen motor parametrelerinin kutba etkisi

Motor seçilmediği için yansıyan rotor ataleti $J_m$ ve sürtünme $b$ nominalde ihmal edildi. İkisi de kutbu belirgin biçimde yavaşlatır:

| $J_m$ [kg·m²] (ya da $b$) | Kararsız kutup [1/s] | Nominale göre |
| --- | ---: | ---: |
| 0,0000 | 11,41 | %0 |
| 0,0005 | 8,49 | %−26 |
| 0,0010 | 7,79 | %−32 |
| 0,0025 | 7,17 | %−37 |
| b = 0,005 N·m·s/rad | 8,28 | %−27 |
| b = 0,020 N·m·s/rad | 7,12 | %−38 |

Gerilim kontrollü bir sürücüde zıt EMK eşdeğer bir $b$ ekler ($K_tK_e/R$), bu da kutbu kilitli teker değerine doğru çeker. Bu yüzden motor geldiğinde ilk tanılanacak parametreler $J_m$ ve $b$'dir. Yöntem serbest yavaşlama (coast-down) deneyi ve veri sayfasıdır [öneri].

## 4. Motor tork/devir hesapları

Bütün torklar **teker milinde** (redüktör çıkışında) verilmiştir. "Toplam" iki motorun toplamı, "motor başı" tek motor içindir.

### 4.1 Ö1/Ö2 hareketleri için teker hızı ve devir

Simetrik trapez hız profili kullanıldı: sürenin oranı $\rho$ = 0,25 hızlanma, $\rho$ = 0,25 yavaşlama [öneri]. Mesafe $D$, süre $T$ için:

$$
v_\text{tepe} = \frac{D}{(1-\rho)T},\qquad a = \frac{v_\text{tepe}}{\rho T},\qquad n = \frac{60\, v}{2\pi r}\ \text{[dev/dk]},\qquad
\text{yerinde dönüşte } v = \frac{d}{2}\dot\psi .
$$

Sabit ivmede ($\ddot\theta = 0$) gereken toplam tork $\tau_R + \tau_L = M_x r a$, yerinde dönüşte fark torku $\tau_R - \tau_L = (2r/d)J_{\psi 0}\ddot\psi$'dir.

| Hareket | Miktar | Süre [s] [öneri] | Tepe teker hızı [m/s] | İvme | Teker devri [dev/dk] | İvme torku, motor başı [N·m] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ö1 ileri/geri | 1 m | 4,0 | 0,333 | 0,333 m/s² | 97,9 | 0,0074 |
| Ö2 ileri/geri | 0,5 m | 3,0 | 0,222 | 0,296 m/s² | 65,3 | 0,0066 |
| Ö2 yerinde 90° dönüş | 90° | 2,0 | 0,105 | 0,209 m/s² (teker çevresi) | 30,8 | 0,0016 |

Hareket için gereken tork, toparlanma torkunun yanında ihmal edilebilecek kadar küçüktür. Motor seçimini belirleyen hız değil, ±10° toparlanmasıdır.

![Şekil 4](sekiller/sekil_04_oteleme.png)

*Şekil 4: Ö1 için 1 m / 4 s referans öteleme (düz çıkış ile, dinamik olarak tutarlı). Robot önce 1,0 mm geri kaçar (minimum fazlı olmayan sıfır), hızlanmak için 4,1°'ye kadar öne yatar. Yumuşak polinom profilin tepe hızı 0,56 m/s'dir (165 dev/dk), yani trapezin 1,69 katı. Devir tablosundaki hız payı (×1,5) bu farkı kapsar.*

### 4.2 ±10°'den toparlanma torku: istenen el hesabı

İstenen biçim, statik terim ile dinamik payın toplamıdır (iki motor toplamı):

$$
\tau_\text{top} = \underbrace{m_b g l\sin\theta_0}_{\text{statik}} + \underbrace{J_O\,\ddot\theta_r}_{\text{dinamik pay}},\qquad
J_O = I_{yy} + m_b l^2,\qquad \ddot\theta_r = \frac{4\theta_0}{t_r^2}
$$

Burada $m_b$ ve $l$ gövdeye aittir: tekerlerin ağırlığı aksta etkir ve moment üretmez. $\ddot\theta_r$, gövdenin $\theta_0$ = 10°'den 0°'a $t_r$ sürede dönmesi için gereken açısal ivmedir: sürenin yarısında hızlanır, yarısında yavaşlar ($t_r$ = 0,5 s [öneri]).

| Terim | Değer |
|---|---:|
| Statik: $m_b g l\sin 10°$ | 0,159 N·m |
| $J_O$ (aks etrafında) | 13,35 g·m² |
| $\ddot\theta_r$ | 2,79 rad/s² |
| Dinamik pay: $J_O\ddot\theta_r$ | 0,037 N·m |
| **Toplam (iki motor)** | **0,196 N·m** |
| Motor başına | 0,098 N·m (1,00 kgf·cm) |
| **Motor başına × emniyet katsayısı 2,0 [öneri]** | **0,196 N·m (2,0 kgf·cm)** |

Dönüş süresinin etkisi:

| $t_r$ [s] | $\ddot\theta_r$ [rad/s²] | Dinamik pay [N·m] | Toplam [N·m] | Motor başı [N·m] | Motor başı × SF=2,0 [kgf·cm] |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0,3 | 7,76 | 0,104 | 0,262 | 0,131 | 2,67 |
| 0,5 | 2,79 | 0,037 | 0,196 | 0,098 | 2,00 |
| 1,0 | 0,70 | 0,009 | 0,168 | 0,084 | 1,71 |

### 4.3 Tam modelle kontrol

**Tutma torku.** $\theta$'da $\dot\theta = 0$ iken $\ddot\theta = 0$ tutmak için gereken toplam tork, doğrusal olmayan denklemlerden kapalı biçimde çıkar:

$$
\tau_\text{tutma} = \frac{m_b g l\sin\theta}{1 + a_{12}(\theta)/(M_x r)}
$$

Payda 1'den büyüktür, çünkü tekeri ileri iten tork tekeri ivmelendirir ve bu ivme de gövdeyi doğrultur. Nominal değerlerde ($J_m$ = 0) çarpan 0,327'tür, yani $\tau_\text{tutma}$ = 0,052 N·m = el hesabının statik teriminin %33'i (test: tutma torku uygulanınca doğrusal olmayan modelde $\ddot\theta = 0$).

**Referans toparlanma manevrası (kontrolcü değildir).** Kontrol yöntemi henüz seçilmediği için torku sınırlamak amacıyla doğrusal modelin **düz çıkışı** kullanıldı:

$$
F = (M_x r + a_{12})\,x + (a_{12} r + a_{22})\,\theta,\qquad \ddot F = m_b g l\,\theta .
$$

Motor torku ve sürtünme teker ile gövde arasında iç kuvvet olduğundan $F$'nin denkleminden düşer. $F$ için uç koşulları sağlayan (+10°'de durağan → 0°'da durağan, $T$ sürede) 7. derece polinom seçilince $x(t)$, $\theta(t)$ ve $u(t)$ cebirsel olarak bulunur. Son konum ∫u² dt'yi en küçük yapacak şekilde seçildi. Aynı $\theta(t)$ doğrusal olmayan modelde ters dinamikle izlenerek gerçek tork hesaplandı.

![Şekil 5](sekiller/sekil_05_toparlanma.png)

*Şekil 5: $T$ = 2,0 s referans toparlanma. Gövde aşımla −4,6°'ye kadar geri yatar, aks 27 cm ilerler, tepe hız 0,38 m/s'dir. Tepe tork 0,059 N·m'dir (doğrusal model 0,059). Doğrusal olmayan modelde son hız 1,2 mm/s'ye iner.*

![Şekil 6](sekiller/sekil_06_tork_sure.png)

*Şekil 6: Manevra süresine göre tepe tork ve tepe teker devri. Süre uzadıkça tork tutma torkuna iner, ama robotun gittiği yol ve tepe hız artar. Kısa manevralar torku, uzun manevralar devri zorlar.*

| T [s] | Tepe tork, doğrusal [N·m] | Tepe tork, doğrusal olmayan [N·m] | Tepe hız [m/s] | Tepe devir [dev/dk] | Yol $x_f$ [cm] |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0,50 | 0,123 | 0,126 | 0,27 | 80 | 5 |
| 0,75 | 0,090 | 0,092 | 0,26 | 76 | 7 |
| 1,00 | 0,076 | 0,077 | 0,27 | 80 | 10 |
| 1,50 | 0,064 | 0,065 | 0,32 | 93 | 17 |
| 2,00 | 0,059 | 0,059 | 0,38 | 111 | 27 |
| 3,00 | 0,055 | 0,055 | 0,52 | 152 | 55 |
| 4,00 | 0,054 | 0,054 | 0,67 | 196 | 94 |
| 6,00 | 0,052 | 0,053 | 0,97 | 286 | 204 |

**Rotor ataleti hesabı değiştirir.** Yukarıdaki sonuçlar $J_m = 0$ içindir. Teker miline yansıyan rotor ataleti büyüdükçe motor torkunun bir kısmı rotoru hızlandırmaya harcanır ve gövdeye etkiyen tepki azalır, yani tork gereksinimi artar:

| $J_m$ [kg·m²] | Kutup [1/s] | 10°'de tutma torku [N·m] | Referans manevra T = 2,0 s, tepe [N·m] | Agresif manevra T = 0,5 s, tepe [N·m] |
| --- | ---: | ---: | ---: | ---: |
| 0,0000 | 11,41 | 0,052 | 0,059 | 0,126 |
| 0,0005 | 8,49 | 0,088 | 0,109 | 0,289 |
| 0,0010 | 7,79 | 0,123 | 0,159 | 0,451 (çekiş sınırını aşar) |
| 0,0025 | 7,17 | 0,231 | 0,307 | 0,939 (çekiş sınırını aşar) |

**Sonuç.** $J_m = 0$'da el hesabı referans manevranın 3,3 katıdır. $J_m$ = 0,0025 kg·m²'de ise referans manevra 0,307 N·m ister ve el hesabını aşar. Aynı $J_m$'de $T$ = 0,5 s'lik agresif bir toparlanma 0,939 N·m ister; bu çekiş sınırının üstündedir, yani fiziksel olarak yapılamaz. Motor seçilene kadar **el hesabı × emniyet katsayısı tasarım değeri olarak tutuldu**. Emniyet katsayılı değer (2,0 × 0,196 N·m), referans manevrayı $J_m$'nin bütün tahmini aralığında karşılar. Yüksek redüksiyon oranı $J_m$'yi $N^2$ ile büyüttüğü için redüksiyon seçimi yalnız devir ve tork açısından değil, bu açıdan da değerlendirilmelidir [öneri].

### 4.4 Çekiş sınırı

Teker kaymadan zemine aktarılabilecek en büyük toplam tork yaklaşık şudur:

$$
\tau_\text{max} \approx \mu\, m_\text{top}\, g\, r
$$

Tahmini μ = 0,7 ile bu değer 0,292 N·m (toplam), yani motor başına 0,146 N·m'dir.

Referans manevra (2,0 s, $J_m$ = 0) yalnız μ ≥ 0,14 ister ve rahattır. El hesabının emniyet katsayılı değeri ise μ ≥ 0,94 gerektirir, yani çekiş sınırını aşar. Bu tutarsızlık değildir: önerilen motorun torku zemine tamamen aktarılamaz, bu yüzden toparlanmada sınırı motor değil zemin koyar. Kontrolcünün tork doyumu çekiş sınırının altına ayarlanmalıdır, aksi hâlde teker kayar ve enkoder hız kestirimi bozulur [öneri].

### 4.5 Motor gereksinimi

Gereksinim noktaları motor başına ve teker milindedir:

| Nokta | Tork | Devir | Anlamı |
|---|---:|---:|---|
| **A (önerilen)** | 0,196 N·m (2,0 kgf·cm) | 111 dev/dk | El hesabı × SF (2,0). Devir, 2,0 s referans toparlanmanın tepe hızından gelir. |
| A' (asgari) | 0,146 N·m (1,5 kgf·cm) | 111 dev/dk | Çekiş sınırı: bundan güçlü motorun fazlası kullanılamaz. Yalnız $J_m$ ≤ 0,0009 kg·m² ise referans manevrayı SF ile karşılar. |
| B (seyir) | 0,015 N·m | 147 dev/dk | Ö1 ileri/geri tepe hızı (0,333 m/s) × hız payı 1,5 [öneri]; yavaşlama torku × SF. |

Doğrusal tork-devir eğrili bir DC motorun ($\tau(n) = \tau_s(1 - n/n_0)$) noktaların hepsinin üstünde kalması için şu koşul gerekir:

$$
\tau_s \ \ge\ \max_i \frac{\tau_i}{1 - n_i/n_0}\qquad (n_0 > n_i) .
$$

Boşta devir ($n_0$) ve durma torku ($\tau_s$) gerilimle orantılıdır. Bu yüzden aday, veri sayfasındaki nominal gerilimden **batarya minimum gerilimine** ölçeklenerek sınanır. Seçilen tahmini paket 3S Li-ion: 9,9 V (boş) / 11,1 V (nominal) / 12,6 V (tam dolu).

![Şekil 7](sekiller/sekil_07_motor_secim.png)

*Şekil 7: Solda gereksinim noktaları ve sınırdaki doğrusal motor eğrileri. Sağda seçim diyagramı: adayın (batarya min. gerilimindeki) $(n_0, \tau_s)$ noktası mavi eğrinin üstünde olmalıdır.*

Sınırdaki motorlar (batarya min. geriliminde):

| Boşta devir $n_0$ [dev/dk] | Önerilen $\tau_s$ [N·m] | [kgf·cm] | Asgari $\tau_s$ [N·m] | [kgf·cm] |
| --- | ---: | ---: | ---: | ---: |
| 235 | 0,372 | 3,8 | 0,278 | 2,8 |
| 294 | 0,316 | 3,2 | 0,235 | 2,4 |
| 367 | 0,281 | 2,9 | 0,210 | 2,1 |
| 500 | 0,252 | 2,6 | 0,188 | 1,9 |

Ön listedeki batarya paketinin şartname §4.1 ile uyumu:

| Paket | Boş [V] | Nominal [V] | Tam dolu [V] | Şartname §4.1 (≤ 24 V DC) |
| --- | ---: | ---: | ---: | --- |
| 3S Li-ion (ön liste) | 9,9 | 11,1 | 12,6 | uygun |

### 4.6 Enkoder gereksinimi

Hız, enkoder sayımının $T_v$ penceresindeki farkından kestirilir. Bir sayımlık nicemleme adımının hız karşılığı $\Delta v = 2\pi r / (\text{CPR}\cdot T_v)$'dir. Hedef $\Delta v \le$ 0,02 m/s ve $T_v$ = 10 ms [öneri]; bu hedef, Ö1'deki 3 s durmada hız kestiriminin gürültüsüz olması için seçildi:

$$
\text{CPR}_\text{teker} \ \ge\ \frac{2\pi r}{\Delta v\, T_v} = 1021\ \text{sayım/teker devri},\qquad
\text{CPR}_\text{teker} = 4\cdot\text{PPR}_\text{motor}\cdot N\ \ (\text{x4 kuadratür}) .
$$

Tepe devirde (147 dev/dk) sayım frekansı ≈ 2,5 kHz'dir. Bir sayımın yol karşılığı ≤ 0,20 mm, sapma karşılığı ≤ 0,057°'dir.

| Motor PPR | Redüksiyon | Teker başına sayım (x4) | Yol/sayım [mm] | Hız adımı (10 ms) [m/s] | Sapma/sayım [°] | Sayım frekansı [kHz] | Sonuç |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 7 | 1:20 | 560 | 0,365 | 0,036 | 0,104 | 1,4 | yetersiz |
| 7 | 1:30 | 840 | 0,243 | 0,024 | 0,070 | 2,1 | yetersiz |
| 7 | 1:50 | 1400 | 0,146 | 0,015 | 0,042 | 3,4 | yeterli |
| 11 | 1:20 | 880 | 0,232 | 0,023 | 0,066 | 2,2 | yetersiz |
| 11 | 1:30 | 1320 | 0,155 | 0,015 | 0,044 | 3,2 | yeterli |
| 11 | 1:50 | 2200 | 0,093 | 0,009 | 0,027 | 5,4 | yeterli |
| 13 | 1:20 | 1040 | 0,196 | 0,020 | 0,056 | 2,5 | yeterli |
| 13 | 1:30 | 1560 | 0,131 | 0,013 | 0,038 | 3,8 | yeterli |
| 13 | 1:50 | 2600 | 0,079 | 0,008 | 0,022 | 6,4 | yeterli |

**Notlar:**

1. **Enkoder tekerin gövdeye göre açısını ölçer** (stator gövdeye bağlıdır). Gerçek teker dönüşü $\varphi = \varphi_\text{enk} + \theta$ olduğundan $x = r(\varphi_\text{enk} + \theta)$, $\dot x = r(\dot\varphi_\text{enk} + \dot\theta)$ olur. Bu düzeltme yapılmazsa 10°'de 5,7 mm konum, $\dot\theta$ = 1 rad/s'de 3 cm/s hız hatası oluşur. Bu düzeltme 5. haftanın durum kestiricisine eklenmelidir [öneri].
2. Sapma açısı iki tekerin farkından $\psi = r(\varphi_R - \varphi_L)/d$ olarak hesaplanır. Fark alındığında $\theta$ terimi sadeleşir.
3. Kuadratür sayımı için donanım sayacı (STM32 zamanlayıcı enkoder kipi veya ESP32 PCNT gibi) önerilir. Tablodaki frekanslar kesme tabanlı sayım için de düşüktür, ama donanım sayacı işlemci yükünü sıfırlar [öneri].

## 5. İlaç kutusu yuvası kütle merkezi analizi

### 5.1 Yöntem

Kutu ve yuva, kütle bütçesine (§2.2) bileşen olarak eklendi. Her yuva seçeneği için kutusuz ve kutulu gövdenin KM'si, atalet tensörü, model kutupları, torkları ve düşme süresi yeniden hesaplandı. Yatay ofset $x_c$'nin etkisi denge (trim) açısıyla ifade edildi. KM aksın tam üstüne gelsin diye gövdenin alması gereken eğim şudur:

$$
\theta_\text{trim} = -\arctan\frac{x_c}{z_c}.
$$

### 5.2 Kutulu ve kutusuz KM

| Durum | $m_b$ [kg] | KM yüksekliği $z_c$ [mm] | Yatay ofset $x_c$ [mm] | Denge (trim) açısı | Kutup [1/s] | $m_b g l \sin 10°$ [N·m] | Yere değme süresi [s] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Üst plaka, kutusuz | 1,140 | 72,9 | 1,97 | −1,55° | 11,57 | 0,142 | 0,232 |
| Üst plaka, kutulu | 1,190 | 78,3 | 1,89 | −1,38° | 11,41 | 0,159 | 0,236 |
| Orta kat, kutusuz | 1,140 | 69,4 | 1,97 | −1,63° | 12,08 | 0,135 | 0,222 |
| Orta kat, kutulu | 1,190 | 71,5 | 1,89 | −1,51° | 12,31 | 0,145 | 0,219 |
| Alt kat, kutusuz | 1,140 | 65,9 | 1,97 | −1,72° | 11,95 | 0,128 | 0,224 |
| Alt kat, kutulu | 1,190 | 64,8 | 1,89 | −1,67° | 12,08 | 0,131 | 0,221 |

| Yuva | Kutu eklenince $\Delta l$ [mm] | Kutup değişimi | $m_b g l \sin 10°$ değişimi |
| --- | ---: | ---: | ---: |
| Üst plaka | 5,4 | %−1,4 | %12,1 |
| Orta kat | 2,1 | %1,9 | %7,6 |
| Alt kat | −1,1 | %1,1 | %2,7 |

**Yorum.** Bütün seçeneklerde kutu KM'yi en fazla 5,4 mm oynatır ve kutbu en fazla %1,9 değiştirir. Yatay ofset ($x_c$ = 1,89 mm, trim −1,38°) kutudan değil, öne yerleştirildiği varsayılan IR/şarj kontağı modülünden gelir. Kutu aksın tam üstünde olduğu için takılıp çıkarılması trimi neredeyse değiştirmez. Trim açısı 5./6. haftada IMU montaj hatasıyla birlikte kalibre edilecektir [öneri].

### 5.3 Kutunun yuvadaki boşluk kadar kayması

Kutu yuvada ±δ kayabilir. Kayma KM'yi $\Delta x_c = m_\text{kutu}\,\delta / m_b$ kadar öteler ve trim açısını değiştirir. Kutu karşı duvara $2\delta$ yol alarak çarparsa gövdeye küçük bir açısal itme verir. Çarpma hızı, yuvadaki en büyük özgül kuvvetle (§5.5, 0,83 m/s²) hesaplandı.

| Boşluk δ (her yönde) | KM kayması $\Delta x_c$ [mm] | Trim açısı değişimi | Duvara çarpma hızı [m/s] | Gövdede $\Delta\dot\theta$ [rad/s] |
| --- | ---: | ---: | ---: | ---: |
| 1 mm | 0,042 | −0,031° | 0,058 | 0,043 |
| 2 mm | 0,084 | −0,061° | 0,082 | 0,061 |
| 5 mm | 0,210 | −0,154° | 0,129 | 0,097 |
| 10 mm | 0,420 | −0,307° | 0,183 | 0,137 |

En ağır tahmini kutuda (150 g) bile 2 mm boşluk trimi −0,152° değiştirir. Bu değer IMU ölçüm gürültüsü mertebesindedir. **Boşluğun asıl riski dengeye değil, kutunun tutulmasına ilişkindir.** Bu yüzden boşluk ≤ 2 mm önerilir [öneri].

### 5.4 KM yüksekliğinin düşme hızına ve torka etkisi

En ağır taşınabilir bileşen batarya olduğundan KM yüksekliği bataryanın konumuyla tarandı (z = 3 → 23 cm, $l$ = 67 → 94 mm). Kütle bütçesi tutarlı kaldığı için hem $l$ hem $I_{yy}$ birlikte değişir.

![Şekil 8](sekiller/sekil_08_km_yuksekligi.png)

*Şekil 8: KM yüksekliğinin etkisi. Solda kararsız kutup: tam model (serbest ve kilitli teker) ile noktasal kütle yaklaşımı $\sqrt{g/l}$. Ortada 10°'deki tork, sağda 10°'den yere değme süresi.*

- **Düşme hızı.** Noktasal kütle ve sabit pivot için $p = \sqrt{g/l}$ olur ve KM yükseldikçe düşme yavaşlar. Bu formül modelde doğru sınır olarak çıkar (test: teker ataleti çok büyük ve $I_{yy} \to 0$ iken $p \to \sqrt{g/l}$). Bu robotta ise tekerler hafiftir ve $u = 0$ iken gövde kabaca kendi KM'si etrafında döner. Bu durumda $p \approx \sqrt{m_b g l / I_{yy}}$ olur ve $l$ ile birlikte $I_{yy}$ de değiştiği için kutup monoton değişmez, dar bir aralıkta (10,15–11,42 1/s) kalır. Kilitli teker kutbu da benzer biçimde düzdür. **Sonuç: KM'yi yükseltmek bu tasarımda kontrolü belirgin kolaylaştırmaz.**
- **Tork.** $m_b g l\sin 10°$, $l$ ile doğrusal artar (0,135 → 0,190 N·m, +%40). Tam modeldeki tutma torku da aynı yönde, daha az artar.
- **Düşme süresi.** 10°'den yere değme süresi 235–264 ms arasında kalır. Pasif test her yükseklikte sağlanır.
- **Öneri:** Batarya orta katta tutulmalıdır. Aşağı indirmek torku azaltır ama aksın altına inmemelidir (§3.7, pasif test). Yukarı taşımak kontrol açısından kazanç sağlamadan torku artırır [öneri].

### 5.5 Yuva konumu karşılaştırması ve öneri

Kutunun yuvada hissettiği yük için gövde ekseni üzerindeki bir noktada gövdeye dik özgül kuvvet ($b = 0$, $J_m = 0$) şöyle yazılır:

$$
f_x = (z - z_{cp})\,\ddot\theta - \frac{u}{m_b l},\qquad z_{cp} = l + \frac{I_{yy}}{m_b l} = 143\ \text{mm (vuruş merkezi)}
$$

Bu özdeşlik doğrusal olmayan yörüngede test edildi. Kutu yüksekliği yalnız $\ddot\theta$ terimini etkiler, tork terimi yükseklikten bağımsızdır. Kutunun görünür eğimi $\alpha = \arctan(f_x / f_z)$ referans manevralarda hesaplandı (Şekil 9). Kutu, yuva tabanında sürtünmeyle kaymadan durabilmek için $\alpha < \arctan\mu_k$ = 16,7° koşulunu sağlamalıdır (μ_k = 0,3, tahmini).

![Şekil 9](sekiller/sekil_09_kutu_yuvasi.png)

*Şekil 9: Kutu yüksekliğinin etkisi. Solda kutu eklenince KM değişimi (yuva aynı yerde), sağda yuvada en büyük görünür eğim. Dikey çizgiler değerlendirilen üç yuva yüksekliğidir; turuncu olan önerilen seçenektir.*

| Ölçüt | Üst plaka | Orta kat | Alt kat |
| --- | :---: | :---: | :---: |
| Kutu merkezinin yüksekliği [mm] | 200 | 120 | 40 |
| Kutu eklenince $\Delta l$ [mm] | 5,4 | 2,1 | −1,1 |
| Kutu eklenince kutup değişimi | %−1,4 | %1,9 | %1,1 |
| Kutu eklenince statik tork değişimi | %12,1 | %7,6 | %2,7 |
| Yuvada en büyük görünür eğim, toparlanma | 4,8° | 3,3° | 2,1° |
| Yuvada en büyük görünür eğim, Ö1 öteleme | 1,4° | 1,3° | 1,2° |
| Kamera görüşü (Ö4, §5.2 'taşınan eşyanın durumu') | açık | gövde içinde, kısmen kapalı | kapalı |
| Her test başında kutuyu yerleştirme | kolay | yandan, zor | zor |
| İç yerleşime etkisi | yok | kat düzeni değişir | elektronik katıyla çakışır |

**Öneri: üst plaka yuvası [öneri].**

1. **Konum:** Üst plakada, aksın tam üstünde ($x = 0$) ve yanal merkezde ($y = 0$). Böylece kutu takılıp çıkarılınca trim değişmez ve 90° dönüşlerde kutu dönme ekseni üzerinde kaldığı için merkezkaç yükü almaz.
2. **Dinamik bedeli küçüktür:** Kutu eklenince kutup %−1,4, statik tork %12,1 değişir. Yuvadaki en büyük görünür eğim 4,8°'dir ve kayma sınırının (16,7°) 3,5 katı paya sahiptir. Duvarsız bir tabla bile kutuyu sürtünmeyle tutabilir; duvarlar darbe ve çarpışmalara karşı güvencedir.
3. **Sistem gerekçesi:** Mobil uygulama "taşınan eşyanın durumu"nu kameradan değerlendirir (şartname §5.2; Oytun'un 5. hafta görevi: kutunun kamerada tespiti). Üst yuva kutuyu kameraya açık tutar, her testin başında kutunun konmasını kolaylaştırır ve iç yerleşime dokunmaz.
4. **Yuva geometrisi:** Kutu yatık (en geniş yüzü altta) ve uzun kenarı yanal. Bu hâlde devrilme için $\alpha$ > 63° gerekir. Boşluk her yönde ≤ 2 mm. Duvar yüksekliği ≈ 20 mm, yani kutu yüksekliğinin (25 mm) yaklaşık %80'i; böylece kutunun KM'si duvar üst kenarının altında kalır. Yuva gövdeye sabitlenir, kutu yuvaya **sabitlenmez** (şartname §4.1).
5. **Alternatif:** Alt yuva yükleri en aza indirir ($\alpha$ en küçük, statik tork en az artar), ama kutu kameraya kapalı kalır, yerleştirmesi zordur ve elektronik katıyla çakışır. Testlerde üst yuvada kutu tutma sorunu çıkarsa (9. hafta, Mete) ikinci seçenek orta kattır.

### 5.6 Yere değme açısı

İki teker dışında bir parçanın yere değmesi alt testi düşürür (şartname §7). Gövdedeki $(x_b, z_b)$ noktası, $r - x_b\sin\theta + z_b\cos\theta = 0$ olduğunda yere değer. Aksa uzaklığı $r$'den küçük olan noktalar hiç değmez.

| Gövde noktası | İleri eğimde yere değme | Geri eğimde yere değme |
| --- | ---: | ---: |
| Gövde alt-ön köşe | 74,2° | değmez |
| Gövde alt-arka köşe | değmez | 74,2° |
| Gövde üst-ön köşe | 87,7° | 111,7° |
| Gövde üst-arka köşe | 111,7° | 87,7° |
| IR/kontak modülü alt köşe | 58,9° | değmez |
| IR/kontak modülü üst köşe | 72,4° | 162,4° |
| Motor braketi alt-ön köşe | değmez | değmez |
| Motor braketi alt-arka köşe | değmez | değmez |

Toparlanma ±10°'den başlar ve aşım yapabilir. Önerilen alt sınır ≥ 25°'dir [öneri]; tahmini gövdede en küçük açılar ileri 58,9° (IR/kontak modülü alt köşe) ve geri 74,2° (Gövde alt-arka köşe) ile bu sağlanır. Alçak ve öne taşan parçalar (IR alıcıları, şarj kontakları) sınırı küçültür. Mete'nin şasi çiziminde ve Ömer Faruk'un kontak yerleşiminde bu açı kontrol edilmelidir.

## 6. Belirsizlik: hangi tahmin sonucu en çok değiştiriyor?

Aralığı tanımlı her fiziksel parametre, diğerleri nominalde tutularak aralığın iki ucuna çekildi. Nominal değerler: kutup 11,41 1/s, el hesabı 0,196 N·m, tutma 0,052 N·m.

| Parametre | Aralık | Kutup [1/s] | El hesabı toplam [N·m] | Tutma torku [N·m] | En büyük değişim |
| --- | --- | ---: | ---: | ---: | ---: |
| `motor.rotor_ataleti_yansimis` | 0 – 0,0025 kg·m² | 11,41 – 7,17 | 0,196 – 0,196 | 0,052 – 0,231 | %346 |
| `motor.viskoz_surtunme` | 0 – 0,02 N·m·s/rad | 11,41 – 7,12 | 0,196 – 0,196 | 0,052 – 0,052 | %38 |
| `teker.yaricap` | 0,03 – 0,05 m | 11,41 – 11,41 | 0,196 – 0,196 | 0,049 – 0,068 | %31 |
| `yuk.kutu.kutle` | 0,02 – 0,15 kg | 11,49 – 11,31 | 0,182 – 0,241 | 0,050 – 0,058 | %23 |
| `govde.acil_durdurma.kutle` | 0,02 – 0,1 kg | 11,47 – 11,30 | 0,187 – 0,224 | 0,051 – 0,056 | %14 |
| `govde.sasi.kutle` | 0,25 – 0,45 kg | 11,13 – 11,73 | 0,176 – 0,220 | 0,048 – 0,057 | %12 |
| `yuk.yuva.kutle` | 0,02 – 0,1 kg | 11,48 – 11,35 | 0,183 – 0,218 | 0,050 – 0,055 | %11 |
| `teker.kutle` | 0,03 – 0,12 kg | 11,79 – 10,86 | 0,196 – 0,196 | 0,049 – 0,056 | %8 |
| `govde.batarya.kutle` | 0,13 – 0,22 kg | 11,26 – 11,70 | 0,189 – 0,210 | 0,050 – 0,055 | %7 |
| `govde.motor.kutle` | 0,08 – 0,2 kg | 12,08 – 11,06 | 0,196 – 0,196 | 0,048 – 0,054 | %7 |
| `govde.elektronik.kutle` | 0,1 – 0,3 kg | 11,22 – 11,60 | 0,188 – 0,204 | 0,048 – 0,055 | %7 |
| `govde.ir_ve_sarj_kontaklari.kutle` | 0,02 – 0,1 kg | 11,42 – 11,40 | 0,194 – 0,200 | 0,051 – 0,053 | %3 |
| `teker.atalet_katsayisi` | 0,5 – 0,9 - | 11,41 – 11,24 | 0,196 – 0,196 | 0,052 – 0,053 | %2 |
| `teker.iz_genisligi` | 0,15 – 0,25 m | 11,41 – 11,41 | 0,196 – 0,196 | 0,052 – 0,052 | %0 |

**Ölçüm önceliği:** (1) yansıyan rotor ataleti ve sürtünme (motor seçilince tanılama), (2) kutu, şasi ve batarya kütleleri (tartı), (3) teker yarıçapı. El hesabı rotor ataletine ve teker yarıçapına bağlı değildir. Tam model ise bu ikisine duyarlıdır; el hesabının tasarım değeri olarak tutulmasının bir nedeni de budur.

## 7. Mete'den ve diğer üyelerden beklenen girdiler

| Girdi | Kimden | Neden gerekli / hangi sonucu değiştirir | Ne zaman |
|---|---|---|---|
| Batarya: ön liste 3S (3 × Orion 18650P) diyor; bizim ekibin seçimi ve BMS kesim gerilimi | Mete Özgen | Gerilim aralığı → motor $n_0$, $\tau_s$ ölçeklemesi (§4.5); boş batarya gerilimi motorun emniyet payını belirler | 3. hafta (Mete'nin BOM'u) |
| Batarya kütlesi ve boyutu | Mete Özgen | KM ve $I_{yy}$ (§5); duyarlılık tablosunda 9. sırada (§6) | 3. hafta |
| Yerleşim: kat yükseklikleri, bataryanın ve elektroniğin konumu, şasi malzemesi ve zarf ölçüleri | Mete Özgen | KM yüksekliği (§5.4); yere değme açısı (§5.6); pasif test için KM aksın üstünde olmalı | 3.–4. hafta |
| Motorun ölçümü: teker turu başına sayım, boşta devir/akım, kilitlenme torku/akımı, kütle | Mete Özgen, Sefa Nurali Uçak | §10; değerler `motor_olcum` alanlarına | Hemen |
| Motor sürücüsü: sürekli/tepe akım, akım sınırı, enerjisizken serbest mi frenli mi | Mete Özgen | Tork sınırı; pasif testte serbest/kilitli teker durumu (§3.7) | 3.–4. hafta |
| Ana hat sigortası: ön liste 5 A diyor | Mete Özgen | A noktasındaki tepe akım sigortanın altında; iki motor kilitlenmesi (4,8 A) sınırda, ölçülmeli | 4. hafta |
| Teker: ön liste 65 mm diyor; teker kütlesi ve iz genişliği | Mete Özgen | Devir (∝ 1/r), çekiş sınırı, enkoder CPR (∝ r), sapma modeli | 3. hafta |
| Kutu yuvası iç ölçüsü, boşluk, duvar yüksekliği, kütlesi | Mete Özgen | §5.3 ve §5.5; yuva üretimi 4. hafta, iyileştirme 9. hafta | 4. hafta |
| IR alıcı + şarj kontağı modülünün kütlesi, konumu (ön/arka) ve yüksekliği | Ömer Faruk Arslan | Trim açısı (şu an −1,38°), yere değme açısı (§5.6) | 3.–4. hafta |
| İlaç kutusunun seçimi: ölçü ve kütle | Ekip | Yuva boyutu; kutu kütlesi duyarlılık tablosunda 4. sırada (§6) | 4. hafta öncesi |
| Kameranın kutuyu hangi açıdan göreceği | Oytun Utkan Yeşilyurt | Üst yuva önerisinin doğrulanması (§5.5) | 5. hafta |
| Eldiven → robot komut gecikmesi (sınıflandırma + kablosuz), ölçülmüş | Ousmane Dicko, Mohamad Al Nehlawi | İkizde 0,20 s tahmini; Ö2'nin 2 s tepki sınırı (§11.7) | 8. hafta öncesi |
| IMU'nun gövdedeki yeri (aksa yükseklik) | Mete Özgen | İvme telafisi ve kestirim hatası (§11.4); aksa yakın olması önerilir | 4. hafta |
| Motorda rotor ataleti (serbest yavaşlama) ve dişli boşluğu ölçümü; pil iç direnci | Sefa Nurali Uçak, Mete Özgen | Simülasyon sonucunu en çok değiştiren değerler (§11.8) | Hemen |
| Telemetrideki eğim açısının işaret ve birim tanımı | Ousmane Dicko, Oytun Utkan Yeşilyurt | Bu modeldeki tanım (ileri eğim pozitif, derece) uygulamada da kullanılmalı [öneri] | 6. hafta |

## 8. Doğrulama

Testler `pytest` ile çalıştırılır. Bu belge üretilirken alınan sonuç:

> **109 passed in 20.83s**

| İstenen kontrol | Nasıl yapıldı | Test dosyası |
|---|---|---|
| Simülasyon çalışıyor; en az bir kutup sağ yarı düzlemde | Kutulu ve kutusuz için $\max\operatorname{Re}(\lambda) > 0$; ±10° düşme simülasyonu | `test_model.py`, `test_simulasyon.py` |
| Model doğru türetildi | Sembolik türetim = el ile yazılan denklemler; doğrusallaştırma = doğrusal olmayan modelin sayısal Jakobiyeni; $u = 0$, $b = 0$'da toplam enerji korunur (bağıl sapma < 10⁻⁸); ±10° simetrisi; küçük açıda doğrusal ve doğrusal olmayan model örtüşür | `test_model.py`, `test_simulasyon.py` |
| Birimler | Formüller `pint` ile birimli büyüklüklerle yeniden hesaplanır; boyut ve değer karşılaştırılır ($p^2$ [1/s²], $K_\theta$ [1/(kg·m²)], torklar [N·m], devir, kgf·cm dönüşümü, enkoder) | `test_birimler.py` |
| Parametre değişince sonuçlar mantıklı değişiyor | Bütün kütleler ×2 → KM ve kutup aynı, torklar ×2; $g$ ×4 → kutup ×2; sabit pivot + noktasal kütle → $\sqrt{g/l}$; batarya yukarı → $l$ ve statik tork artar; $r$ büyür → devir ∝ 1/r, CPR ∝ r; süre yarıya → devir ×2; $t_r$ yarıya → dinamik pay ×4; SF → tork doğrusal; $J_m$, $b$ artar → kutup yavaşlar; kutu ağırlaşır → Δl artar; kayma δ → trim doğrusal | `test_duyarlilik.py` |
| Şartname kısıtları | Pasif test: ±10°'den 5 s içinde dikleşmez; KM aksın altına inerse ihlal yakalanır; batarya ≤ 24 V | `test_simulasyon.py`, `test_parametreler.py` |
| Parametre dosyasının bütünlüğü | Her parametrede birim/durum/kaynak var; fiziksel parametrelerin hepsi "tahmini"; hatalı dosya reddedilir | `test_parametreler.py` |
| Kullanılan motor | Veri sayfası değerleri okunur; ölçüm girilince ölçülen değerler kullanılır; PWM oranı boşta devirde 1; sınama tutarlı | `test_satin_alinan.py` |
| Dijital ikiz | Kısıtlar etkinken fizik çekirdeği §3 modeliyle aynı ivmeleri verir; serbest düşme açık çevrim simülasyonuyla örtüşür; fizik adımı yarıya inince sonuç değişmez; boşta devir ve kilitlenme akımı motor sabitleriyle tutarlı; kaymada sürtünme μN'de; enkoder boşluğu görür; sensör gürültüsü veri sayfasıyla tutarlı; Kalman sapmayı kestirir; kontrolcüler aynı arayüzü kullanır ve kazançlar dosyadan gelir; LQI kararlı; değerlendirici düşmeyi, kutuyu ve nedenleri doğru yazar; senaryolar tekrarlanabilir | `test_ikiz.py` |
| Motor hesapları | Tutma torku doğrusal olmayan modelde $\ddot\theta = 0$ verir; tutma ≤ referans manevra ≤ el hesabı; uzun manevrada tepe tork → tutma torku; sınır motor eğrisi noktalara teğet | `test_motor.py` |

## 9. Sınırlamalar ve sonraki adımlar

**Sınırlamalar.** Bütün fiziksel değerler tahminidir. §3–§4'te motor elektrik dinamiği, teker kayması, zemin eğimi ve esnek yapı modellenmedi; ilk ikisi §11'deki dijital ikizde vardır. Referans manevralar kontrolcü değildir; gerçek kontrolcünün tepe torku başlangıçta daha yüksek olabilir. Emniyet katsayısı bunun için konmuştur. Kutu yuvada rijit kabul edildi (kayma ayrıca incelendi).

**Sonraki adımlar.**

1. **4. hafta (Mete ile):** Şasi ve motorlar takılınca bileşenleri tartıp `parametreler.toml`'u güncellemek, belgeyi yeniden üretmek. Pasif kararlılık ön testinde düşme süresini (öngörü 0,24–0,40 s) video ve kronometreyle ölçmek. IMU'yu şasiye monte etmek.
2. **Motor gelince:** Serbest yavaşlama deneyiyle $J_m$ ve $b$'yi tanılamak; durma torkunu, durma akımını ve boşta devri batarya geriliminde ölçüp veri sayfası değerlerinin ([doğrulanamadı]) yerine koymak.
3. **5. hafta:** Kalman veya tamamlayıcı filtre. Enkoder bağıl açı düzeltmesi $x = r(\varphi_\text{enk} + \theta)$ ve trim kalibrasyonu da buraya eklenecek.
4. **6. hafta:** Kontrol yöntemi seçimi (PID, LQR veya MPC). Bu belgedeki $(A, B, C, D)$, $G_\theta$, $G_x$ ve $(A_d, B_d)$ doğrudan kullanılır. Tork doyumu çekiş sınırına göre ayarlanır.
5. **Motor:** §10'daki değerlerin ölçümle (ek olarak rotor ataleti ve dişli boşluğu) güncellenmesi ve simülasyonun yeniden üretilmesi.
6. **Dijital ikiz:** kestirici ve kontrolcünün ESP32'ye taşınması, 3D simülasyon önerisi (§11.9).

## 10. Kullanılan motor: JGB37-520 12 V 1000 RPM

> **Durum (18.12.2026).** Ekip 2 adet JGB37-520 12 V 1000 RPM, Hall enkoderli motor aldı (direnc.net). Değerlerin kaynağı: satıcının veri sayfası, [doğrulanamadı]; motor henüz ölçülmedi. El hesabına göre motor robotu dengeleyebilir, ama boş pilde 2 kat emniyet payını sağlamaz ve enkoder çözünürlüğü hedefin altında kalır. Kapalı çevrim simülasyonunda (§11) final testlerini geçiyor.

### 10.1 Veriler

Ürün sayfası yalnız "12 V, 1000 RPM" veriyor; diğer alanlar satıcının bütün JGB37-520 sayfalarında aynı olan genel metindir ("21KG", 0,08–0,15 A). Asıl değerler satıcının sayfada bağladığı veri sayfasındaki 12 V tablosundan alındı. Hepsi [doğrulanamadı].

| Değer | Satıcının veri sayfası (12 V) | Ölçüm |
| --- | --- | --- |
| Redüksiyon oranı | 1:10 | teker turu başına sayımdan |
| Boşta devir / akım | 1000 dev/dk / 120 mA | enkoder + multimetre |
| Kilitlenme torku | 1,6 kgf·cm = 0,157 N·m | kol + mutfak tartısı |
| Kilitlenme akımı | 2,3 A | multimetre, kısa süreli |
| Anma noktası | 1,0 kgf·cm, 770 dev/dk, 1 A | - |
| Enkoder | 11 darbe/motor turu, 3,3–5 V; x4 ile 440 sayım/teker turu | teker elle 10 tur |
| Kütle | bulunamadı (150 g kabul edildi, tahmini) | tartı |
| Mil | çıkıntı 15,5 mm, düzlük 12 mm; çap yazmıyor | kumpas |

### 10.2 Gereksinime karşı sınama

§4'teki gereksinimlere karşı ($J_m$ = 0), boş ve dolu pilde.

| Pil [V] | Tork @ 111 dev/dk [N·cm] | Sağlanan SF | A (SF 2) | A₀ (katsayısız) | Tork / çekiş | Referans / agresif manevra payı | B (seyir) | Enkoder (≥ 1021) | PWM: seyir / B |
| ---: | ---: | ---: | :---: | :---: | ---: | ---: | :---: | ---: | ---: |
| 9,9 | 11,2 | 1,14 | **kalmaz** | geçer | 0,77 | 3,8 / 1,8 | geçer | 440 | %18 / %34 |
| 12,6 | 14,7 | 1,50 | **kalmaz** | geçer | 1,01 | 5,0 / 2,3 | geçer | 440 | %14 / %27 |

*Sağlanan SF: A devrindeki motor torku / katsayısız el hesabı (9,8 N·cm). Tork / çekiş: 1'in altındaysa toparlanmayı zemin değil motor sınırlar. Referans / agresif manevra payı: §4.3'teki T = 2 s ve T = 0,5 s manevraların tepe torkuna (3,0 ve 6,3 N·cm) göre pay. PWM: Ö1 seyir hızında (98 dev/dk) ve B noktasında gereken doluluk oranı.*

**Yorum:**

- **Tork.** Boş pilde 111 dev/dk'da 11,2 N·cm verir: katsayısız el hesabını (9,8 N·cm) 1,14 katıyla karşılar, 2 kat emniyetli değeri (19,6 N·cm) karşılamaz. Dolu pilde SF 1,50'dir. Katsayısız gereksinim ancak pil 8,8 V'un altına inince karşılanamaz, yani pil aralığının tamamında robot ±10°'den toparlanabilir. §4.3'teki T = 2 s referans manevrayı boş pilde 3,8 kat payla, T = 0,5 s'lik agresif manevrayı 1,8 kat payla karşılar.
- **Çekiş.** Boş pilde motor torku çekiş sınırının (14,6 N·cm) yalnız 0,77 katıdır. Toparlanmayı zemin değil motor sınırlar.
- **Enkoder.** 4 × 11 × 10 = 440 sayım/teker turu, hedef 1021. 10 ms pencerede bir sayımın hız karşılığı 0,046 m/s olur. Hedef (0,02 m/s) için pencere en az 23 ms olmalıdır; ya da düşük hızda sayım yerine iki darbe arası süre ölçülür [öneri].
- **PWM kullanımı.** Seyir hızında PWM'in yalnız %14–18'i kullanılır; motorun dönmeye başlaması bile ≈ %6 ister. Yani hız aralığının çoğu boşta kalır ve düşük hızdaki ölü bölge seyir doluluk oranının üçte biri kadardır. Kontrol yapılabilir (10 bit PWM'de seyirde yaklaşık 150–180 kademe kalır), ama ölü bölge telafisi daha önemli hâle gelir.
- **Rotor ataleti.** Teker miline yansıyan atalet redüksiyonun karesiyle büyür; 1:10 oran bunu küçük tutar, bu yüzden §4.3'teki $J_m$ kaynaklı ek tork küçük kalır.
- **Sigorta.** İki motor kilitlenirse dolu pilde 4,83 A çeker, 5 A sigortanın altında kalır.

## 11. Simülasyon: kapalı çevrim dijital ikiz

> **Durum (18.12.2026).** Donanım gelmeden kontrolcüyü, durum kestirimini ve kullanılan motoru şartnamenin final testlerine karşı sınamak için §3'teki modelin üstüne kapalı çevrim bir simülasyon kuruldu. Kullanılan 1000 RPM motorla ana matriste (2 kontrolcü × 2 kestirici × kutu takılı/değil × dolu/boş pil) **128/128 alt test geçti**. ±10° yerine toparlanabilen en büyük eğim boş pilde 27,4°'dir. Bütün sonuçlar ölçülmemiş parametrelere dayanır; en hassas olanlar rotor ataleti, dişli boşluğu ve motor sürtünmesidir (§11.8). Tek komut: `python -m denge.ikiz` (80 koşu, 8 çekirdekte ≈ 1 dk).

### 11.1 Amaç, kapsam ve döngü

İkiz, firmware'in bir kontrol periyodunda yapacağı her şeyi aynı sırayla yapar. Kontrolcü ve kestirici ESP32'ye taşınabilecek biçimde yazıldı (§11.5). Döngü:

```
Eldiven komutu ──(komut gecikmesi 0,20 s)──► Referans üreteci (trapez profil + 2. derece süzgeç)
                                                          │ x_ref, ẋ_ref, ẍ_ref, ψ_ref, ψ̇_ref, ψ̈_ref
MPU6050 (gürültü, sapma, DLPF, nicemleme) ─┐              ▼
Enkoder (rotor açısı, sayım nicemlemesi) ──┼─► Kestirici ─► Kontrolcü (PID ya da LQI, aynı arayüz)
Pil gerilimi (ADC, kazanç hatası) ─────────┘   (Kalman /   │ τ_toplam, τ_fark
                                               tamamlayıcı)▼
                                                          Çıkış katı: τ → I → V → PWM (akım sınırı, zıt EMK, ölü bölge)
                                                          │ (hesaplama gecikmesi 1,0 ms)
                                                          ▼
Robot fiziği (dt = 0,5 ms) ◄── Sürücü (10 bit PWM, ölü bölge) ◄── PWM;  Motor: V → I → τ;  Pil: V_açık − R_iç·I
```

Kontrol periyodu 5 ms (200 Hz). Her periyodun başında sensörler okunur, kestirim ve kontrol hesaplanır, PWM hesaplama gecikmesinden sonra uygulanır. Gürültü tohumu senaryo ve yük/pil durumundan türetilir; kontrolcü, kestirici ve motor karşılaştırmaları aynı gürültüyle yapılır ve sonuçlar tekrarlanabilir. 3D fizik motoru kullanılmadı (öneri §11.9).

### 11.2 Simülasyon çekirdeği

**Hareket denklemleri.** Serbest hızlar $\nu = (v, \dot\psi, \dot\theta, \omega_R, \omega_L, \omega_{mR}, \omega_{mL})$: §3'teki üç hıza her tekerin ve her rotorun (teker miline yansıtılmış) mutlak açısal hızı eklendi. Kinetik ve potansiyel enerji §3.2 ile aynıdır, yanal kaymama korunur. §3'te kalıcı olan kaymadan yuvarlanma ve dişli kısıtları burada "etkin olabilen" kısıtlardır:

| Kısıt | Etkinken | Etkin değilken |
|---|---|---|
| Teker–zemin, $s = v \pm \tfrac{d}{2}\dot\psi - r\omega = 0$ | tutunma, sürtünme kuvveti $\lvert F\rvert \le \mu N$ | kayma, $F = -\mu N\,\mathrm{işaret}(s)$, μ = 0,7 |
| Rotor sürtünmesi, $\omega_m - \dot\theta = 0$ | motor dönmüyor, $\lvert\tau\rvert \le K_t I_0$ | Coulomb, $\tau_f = K_t I_0$ (boşta akım = sürtünme) |
| Dişli boşluğu, $\delta = \varphi_m - \varphi \in [-\beta, \beta]$ | uçta temas (tek yönlü) | boşlukta, rotor serbest; toplam boşluk 2,0° |

Normal kuvvet $N = (m_b + 2m_w)g - m_b l(\ddot\theta\sin\theta + \dot\theta^2\cos\theta)$, dönüşte yanal yük aktarımıyla iki tekere paylaştırılır. Üç kısıt da etkinken denklemler §3.3'teki modelle aynıdır: testte rastgele durumlarda ivmeler makine hassasiyetinde eşleşir. Zaman adımlama hız düzeyinde yarı örtük Euler'dir: her adımda etkin kısıtlarla KKT sistemi çözülür, sürtünme konisi ve tek yönlü temas koşulları sağlanana kadar etkin küme güncellenir; çarpmalar plastiktir.

**Motor ve pil.** PWM doluluk oranı $d$ → uç gerilimi $d\,V_\text{bara}$ → akım $I = (dV_\text{bara} - K_e\omega_\text{rel})/R$ → tork $K_t I$. Sargı endüktansı ihmal edildi ($L/R \ll$ 1 ms). Pil: $V_\text{bara} = V_\text{açık} - R_\text{iç}(\sum d I + I_\text{lojik})$, $R_\text{iç}$ = 0,15 Ω; açık devre gerilimi dolu pilde 12,6 V, boş pilde 9,9 V. Akım doyumu fiziksel olarak gerilimden gelir (durma akımı $V/R$); yazılım ayrıca motor başına 2,5 A sınır koyar. Tork doyumu bunların sonucudur. Ölü bölgenin fiziksel kaynağı sürtünmedir; sürücü ayrıca çok kısa darbeleri iletmez. Teker miline yansıyan rotor ataleti $J_m = J_\text{rotor} N^2$, $J_\text{rotor}$ = 1,5e-06 kg·m² (kaba hesap, tahmini).

| Motor | Oran | K_t [N·m/A] | K_e [V·s/rad] | R [Ω] | I₀ [A] | Sürtünme K_t·I₀ [N·cm] | J_m = J_rotor·N² [kg·m²] | Boşta hız, 9,9 V [m/s] | Enkoder [sayım/tur] |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1000 RPM (1:10) | 1:10 | 0,072 | 0,109 | 5,22 | 0,12 | 0,86 | 1,50e-04 | 2,78 | 440 |

*Motor sabitleri satıcının veri sayfasından (§10.1) türetildi [doğrulanamadı]: $K_t$ = durma torku / durma akımı, $R$ = gerilim / durma akımı, $K_e$ boşta devirden. Sürtünme torku boşta akımdan ($K_t I_0$), yansıyan atalet redüksiyonun karesiyle ($J_\text{rotor}N^2$) hesaplanır.*

İkize özgü fiziksel parametreler (hiçbiri ölçülmedi):

| Parametre | Değer | Birim | Durum | Kaynak |
| --- | ---: | --- | --- | --- |
| `ikiz.lojik_gucu` | 2 | W | tahmini | Mühendislik tahmini: ESP32, MPU6050, IR alıcılar, regülatör kayıpları. Ölçülmedi. |
| `ikiz.rotor_ataleti_motor` | 1,5e-06 | kg·m² | tahmini | Kaba hesap: 520 boyutu motorun rotoru ≈ Ø20 × 25 mm, ≈ 30 g; dolu silindir ½ m r² ≈ 1,5e-6 kg·m². Veri sayfalarında yok. Teker miline yansıyan değer × N² (1:10 → 1,5e-4; 1:30 → 1,35e-3). Serbest yavaşlama deneyiyle tanılanacak. |
| `ikiz.reduktor_boslugu` | 0,035 | rad | tahmini | Kaba tahmin: düz dişli kutusunun teker milindeki toplam boşluğu 1–4°, nominal 2°. Ölçülmedi. Ölçüm: motor enerjisizken teker iki yöne elle döndürülür, enkoder sayımı değişmeden tekerin döndüğü açı okunur. |
| `ikiz.pil_ic_direnci` | 0,15 | ohm | tahmini | Kaba tahmin: 3S Li-ion, hücre başına ≈ 30–60 mΩ + BMS + sigorta + kablo. Ölçülmedi: yüklü ve yüksüz gerilim farkından ölçülecek. |
| `ikiz.surucu_olu_bolge` | 0,02 | - | tahmini | Kaba tahmin: 20 kHz PWM'de çok kısa darbelerde BTS7960 çıkışı tam anahtarlanmaz; bu doluluk oranının altı sıfır sayılır. Ölçülmedi. |
| `ikiz.pil_olcum_hatasi` | 0,02 | - | tahmini | Kaba tahmin: ESP32 ADC + gerilim bölücü ile pil gerilimi ölçümünün kazanç hatası (oran). Ölçülmedi; kalibre edilirse küçülür. |
| `imu.jiroskop_gurultu_yogunlugu` | 0,005 | °/s/√Hz | [doğrulanamadı] | InvenSense MPU-6000/MPU-6050 Product Specification PS-MPU-6000A-00 Rev 3.4, Tablo 6.1: Rate Noise Spectral Density 0,005 °/s/√Hz (10 Hz'de, tipik). Modül klon olabilir [doğrulanamadı]. |
| `imu.jiroskop_kalan_sapma` | 0,2 | °/s | tahmini | Açılışta 2 s ortalamayla kalibrasyondan sonra kalan sapma, kaba tahmin. Kalibrasyonsuz değer çok daha büyüktür: veri sayfası Rev 3.4 Tablo 6.1, Initial ZRO Tolerance ±20 °/s, sıcaklıkla ±20 °/s. |
| `imu.ivme_gurultu_yogunlugu` | 400 | µg/√Hz | [doğrulanamadı] | InvenSense PS-MPU-6000A-00 Rev 3.4, Tablo 6.2: Power Spectral Density @10 Hz, AFS_SEL = 0, 400 µg/√Hz (tipik). Modül klon olabilir [doğrulanamadı]. |
| `imu.ivme_kalan_sapma` | 10 | mg | tahmini | Düz zeminde kalibrasyondan sonra x ekseninde kalan sapma, kaba tahmin (≈ 0,6° eğim hatası). Kalibrasyonsuz: Rev 3.4 Tablo 6.2, Zero-G Initial Calibration Tolerance X/Y ±50 mg. |
| `imu.konum` | (0; 0,025) | m | tahmini | IMU'nun gövdedeki (x, z) konumu, aksa göre: alt plakanın üstü, ortada (tahmini yerleşim). Ön liste: IMU teker eksenine yakın ve ortada (cdtp-robot.netlify.app referans malzeme listesi › Şema); Mete'nin seçimiyle kesinleşecek. Aksa yakın olması teğetsel ivme hatasını küçültür. |
| `imu.jiroskop_olcegi` | 131 | LSB/(°/s) | [doğrulanamadı] | Rev 3.4 Tablo 6.1, FS_SEL = 0 (±250 °/s): 131 LSB/(°/s) [doğrulanamadı]. Nicemleme için. |
| `imu.ivme_olcegi` | 16384 | LSB/g | [doğrulanamadı] | Rev 3.4 Tablo 6.2, AFS_SEL = 0 (±2 g): 16384 LSB/g [doğrulanamadı]. Nicemleme için. |
| `zamanlama.hesaplama_gecikmesi` | 0,001 | s | tahmini | Örnekleme ile PWM güncellemesi arası, kaba tahmin: MPU6050'den 14 bayt I²C okuma (400 kHz) ≈ 0,4 ms + kestirim ve kontrol hesabı. ESP32'de ölçülecek (micros()). |
| `zamanlama.komut_gecikmesi` | 0,2 | s | tahmini | Eldivenden komutun robota ulaşma süresi (sınıflandırma + kablosuz), kaba tahmin. Ousmane Dicko ve Mohamad Al Nehlawi'den ölçülmüş değer beklenir. Şartname sınırı: fiziksel tepki 2 s. |

### 11.3 Sensörler ve zamanlama

- **MPU6050:** Jiroskop ve ivmeölçer gürültüsü veri sayfasındaki yoğunluklardan (Rev 3.4, Tablo 6.1 ve 6.2), açılış kalibrasyonundan sonra kalan sabit sapma (işareti rastgele), iç alçak geçiren süzgeç (DLPF ≈ 42 Hz) ve 16 bit nicemleme. DLPF çıkışında jiroskop gürültüsü ≈ 0,041 °/s (etkin değer). İvmeölçer, IMU'nun bulunduğu noktadaki (aksın 25 mm üstü) özgül kuvveti ölçer: robot hızlandıkça ve eğim ivmesi oluştukça ivmeölçer açısı bozulur.
- **Enkoder:** Motor milinde; rotorun gövdeye göre açısı teker turu başına `cpr` sayımla tamsayıya kesilir (tablo §11.2). Enkoder motor milinde olduğu için dişli boşluğu içindeki rotor hareketini de görür. Hız 10 ms'lik sayım farkından bulunur ve süzülür.
- **Pil gerilimi:** ESP32 ADC, sabit kazanç hatasıyla; çıkış katı torku gerilime çevirirken bunu kullanır.
- **Zamanlama:** Kontrol 200 Hz, hesaplama gecikmesi 1,0 ms, eldiven komut gecikmesi 0,20 s (Ousmane ve Mohamad'dan ölçülmüş değer bekleniyor).

### 11.4 Durum kestirimi

İki kestirici de aynı arayüzle çalışır ve ikisi de matriste sınandı:

- **Tamamlayıcı süzgeç:** $\hat\theta \leftarrow \alpha(\hat\theta + \omega T) + (1-\alpha)\theta_\text{ivme}$, $\tau$ = 0,5 s, $\alpha$ = 0,990.
- **Kalman süzgeci:** iki durumlu (eğim + jiroskop sapması), giriş jiroskop, ölçüm ivmeölçer açısı. Sapmayı kestirdiği için jiroskop sapmasının yarattığı kalıcı açı hatası yoktur.
- **İvme telafisi [öneri]:** Robot ileri ivmelenirken ivmeölçer $a_x \approx a\cos\theta - g\sin\theta$ ölçer ve eğimi $a/g$ kadar yanlış gösterir. ±10° toparlanmada ileri ivme 2–3 m/s²'dir, yani telafisiz hata 10°'yi aşar. Enkoder hızının türevinden bulunan ileri ivme ile IMU yüksekliğinden gelen teğetsel ($z\ddot\theta$) ve merkezcil ($z\dot\theta^2$) terimler ölçümden çıkarılır.
- Konum ve hız: teker açısı = enkoderin bağıl açısı + gövde eğimi, $x = r \cdot$ ortalama teker açısı; sapma $\psi = r(\varphi_R - \varphi_L)/d$.

| Senaryo (LQI, kutulu, boş pil) | Kalman | Tamamlayıcı | Kalman, ivme telafisiz | Tamamlayıcı, ivme telafisiz |
| --- | ---: | ---: | ---: | ---: |
| Ö1-1 statik denge (30 s) | 0,60° (geçti) | 0,68° (geçti) | 1,35° (geçti) | 0,85° (geçti) |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | 0,67° (geçti) | 0,73° (geçti) | 3,93° (**kaldı**) | 1,57° (**kaldı**) |
| Ö1-4 +10°'den toparlanma | 0,54° (geçti) | 0,48° (geçti) | 1,59° (**kaldı**) | 0,90° (geçti) |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | 0,62° (geçti) | 0,68° (geçti) | 2,30° (**kaldı**) | 1,09° (**kaldı**) |

*Eğim kestirim hatasının etkin değeri (simülasyon boyunca) ve senaryonun sonucu; LQI, kutulu, boş pil.*

![Şekil 18](sekiller/sekil_18_ikiz_kestirim.png)

*Şekil 18: Ö1-2/3'te eğim kestirim hatası; alttaki hız, telafili Kalman koşusundandır. İvme telafisi olmadan hata ilk hızlanmada büyür ve ±6°'ye varan kalıcı bir salınıma dönüşür: yanlış eğim kontrolcüyü, kontrolcünün yarattığı ivme de kestirimi bozar. Telafiyle iki kestirici de ≈ 1°'nin altında kalır; kalan sabit fark ivmeölçerin kalibrasyon sonrası sapmasından gelir (tahmini).*

**Sonuç:** İvme telafisi olmadan Kalman süzgeci ±10° toparlanmayı geçemez (tablo). Telafiyle Kalman ve tamamlayıcı süzgeç benzer çalışır; Kalman jiroskop sapmasını kestirdiği için firmware'de Kalman önerilir [öneri]. 5. haftanın seri port gösteriminde ivme telafisinin açık ve kapalı hâli birlikte gösterilebilir.

### 11.5 Kontrolcüler

İki kontrolcü aynı arayüzü kullanır: `hesapla(s, ref) → (τ_toplam, τ_fark)`. Torku PWM'e çıkış katı çevirir: $I^* = \tau/K_t$ (akım sınırı), $V^* = R I^* + K_e\hat\omega$ (zıt EMK telafisi), $d = V^*/\hat V_\text{pil}$, ölü bölge telafisi $d \mathrel{+}= k\,d_0\,\mathrm{sınırla}(d/d_0, -1, 1)$, $d_0 = I_0R/\hat V_\text{pil}$, k = 0,5. Böylece aynı kazançlar her motorla kullanılabilir; motorun kendisi yalnız çıkış katındaki sabitlerdir. Kazançlar parametre dosyasından okunur.

- **PID (kademeli):** dış döngü PD konum ve hız hatasından eğim komutu üretir (sınırlı), iç döngü PID eğimi bu komuta getirir; dönüş PD. İntegral doyumda dondurulur ve sınırlanır.
- **LQI:** konum integralli ayrık LQR, durum $[x - x_\text{ref}, \dot x - \dot x_\text{ref}, \theta - \theta_\text{ref}, \dot\theta, \int(x - x_\text{ref})dt]$, ZOH ile 5 ms'de ayrıklaştırılmış §3.5 modelinden (kutulu, kullanılan motorun $J_m$'siyle). Konum integrali, motor sürtünmesinin yarattığı konum ölü bölgesini kapatır: integralsiz LQR'de bu ölü bölge $2\tau_f/K_x$ kadardır. Dönüş için ayrı 2 durumlu LQR.
- **İleri besleme:** sabit ivmede gövde $\theta_{ff} = (c_1/mgl)\ddot x_\text{ref}$ kadar eğilmeli ve $\tau_{ff} = M_x r \ddot x_\text{ref}$ gerekir; dönüşte $(2r/d)J_\psi\ddot\psi_\text{ref}$. Referans trapez profili $\tau$ = 0,10 s'lik kritik sönümlü ikinci dereceden süzgeçten geçer; ivme sürekli olur.
- **Güvenlik:** kestirilen eğim ±45°'yi aşarsa firmware motorları keser.

| Kontrolcü | Kazanç | Değer | Birim / not |
| --- | --- | ---: | --- |
| PID | İç döngü (K_p, K_i, K_d) | 2,500; 5,000; 0,250 | N·m/rad; N·m/(rad·s); N·m·s/rad |
| PID | Dış döngü (K_px, K_dx) | 0,200; 0,250 | rad/m; rad·s/m → eğim komutu |
| PID | Eğim komutu sınırı | 6,0° | dış döngü çıkışı |
| PID | Dönüş (K_p, K_d) | 0,250; 0,030 | N·m/rad; N·m·s/rad (τ_R − τ_L) |
| LQI | Q (x, ẋ, θ, θ̇, ∫x) | 200; 30; 300; 5; 50 | R = 400 |
| LQI | K | −0,912; −0,684; −1,926; −0,236; −0,315 | N·m/m; N·m·s/m; N·m/rad; N·m·s/rad; N·m/(m·s) |
| LQR (dönüş) | Q (ψ, ψ̇) / R | 50; 2 / 2000 |  |
| LQR (dönüş) | K_ψ | 0,151; 0,041 | N·m/rad; N·m·s/rad |
| İkisi | İleri besleme (c₁/mgl, M_x r, 2r J_ψ/d) | 0,1507; 0,0538; 0,0024 | rad/(m/s²); N·m/(m/s²); N·m/(rad/s²) |
| İkisi | İntegral katkı sınırı | 0,050 | N·m |

LQI kapalı çevrim kutupları (kutulu, sürekli zaman karşılığı): −33,9, −7,8, −1,8 ± 1,2j, −0,5 1/s; açık çevrim kararsız kutup +9,86 1/s (yansıyan rotor ataletiyle). Ayrık kapalı çevrimde en büyük $\lvert\lambda\rvert$ = 0,9975, bir örnek gecikmeyle 0,9975 (kutulu ve kutusuz): ikisi de birim çemberin içinde. Dosyadaki K ile Q, R'den yeniden hesaplanan K arasındaki en büyük fark %0,7 (parametreler değişince `python -m denge.ikiz --lqr-tasarla` ile yenilenir).

**ESP32'ye taşınabilirlik.** `denge/ikiz/kestirim.py` ve `denge/ikiz/kontrol.py` içindeki her sınıf bir C yapısına karşılık gelir: alanlar `__slots__` ile sabittir, diziler kurulurken bir kez ayrılır, adım fonksiyonları sabit periyotla çağrılır ve numpy kullanmaz. Yalnız `lqr_tasarla` çevrim dışı bir tasarım aracıdır.

Kestirim, kontrol ve senaryo ayarları:

| Parametre | Değer | Birim | Durum | Kaynak |
| --- | ---: | --- | --- | --- |
| `kestirim.imu_suzgeci` | 42 | Hz | [öneri] | MPU6050 iç sayısal alçak geçiren süzgeci DLPF_CFG = 3 [öneri]: jiroskop ≈ 42 Hz, ivmeölçer ≈ 44 Hz, ≈ 5 ms gecikme. Değerler Register Map belgesinden okunamadı [doğrulanamadı]; ikizde birinci dereceden süzgeçle temsil edilir. |
| `kestirim.yontem` | kalman | - | [öneri] | Firmware'in kullanacağı eğim kestiricisi: 'kalman' ya da 'tamamlayici' [öneri]. İkiz ikisini de çalıştırır (§11.4). |
| `kestirim.tamamlayici_zaman_sabiti` | 0,5 | s | [öneri] | Tamamlayıcı süzgecin zaman sabiti [öneri]: 0,5 s'den kısa olaylarda jiroskop, uzunlarda ivmeölçer ağır basar. 200 Hz'de α = τ/(τ + T) = 0,990. |
| `kestirim.kalman_q_aci` | 0,001 | rad²/s | [öneri] | Kalman süreç gürültüsü, açı [öneri]: yaygın kullanılan iki durumlu (açı + jiroskop sapması) süzgecin başlangıç ayarı; ikizde ayarlandı. |
| `kestirim.kalman_q_sapma` | 3e-05 | rad²/s^3 | [öneri] | Kalman süreç gürültüsü, jiroskop sapması [öneri]. |
| `kestirim.kalman_r` | 0,03 | rad² | [öneri] | Kalman ölçüm gürültüsü, ivmeölçer açısı [öneri]: ivmeölçer gürültüsünden çok daha büyük seçildi, çünkü hareket sırasında doğrusal ivme açıyı bozar. |
| `kestirim.ivme_telafisi` | evet | - | [öneri] | İvmeölçer açısından enkoderle bulunan ileri ivmeyi ve IMU yüksekliğinden gelen teğetsel/merkezcil ivmeyi çıkarmak [öneri]: ±10° toparlanmada ileri ivme ≈ 2–3 m/s², telafisiz eğim hatası 10°'yi aşar (§11.4). |
| `kestirim.ivme_suzgec_zaman_sabiti` | 0,02 | s | [öneri] | İvme telafisinde kullanılan ileri ivme ve eğim ivmesi kestirimlerinin süzgeci [öneri]. |
| `kestirim.hiz_suzgec_zaman_sabiti` | 0,02 | s | [öneri] | Enkoderden hız kestirimine birinci dereceden alçak geçiren süzgeç [öneri]: 1000 RPM motorda bir sayımın hız karşılığı büyük olduğu için gerekir. |
| `kontrol.yontem` | lqr | - | [öneri] | Firmware'in kullanacağı kontrolcü: 'lqr' ya da 'pid' [öneri]. İkiz ikisini de çalıştırır (§11.5). |
| `kontrol.denge_acisi` | -1,38 | ° | [öneri] | Kontrolcünün dik duruş referansı (gövdenin fiziksel eğimi) [öneri]: kutulu KM tahmininden (§5.2). Parça gelince robot elle dengede tutulup IMU'dan ölçülerek kalibre edilecek. |
| `kontrol.dusme_esigi` | 45 | ° | [öneri] | |eğim| bunu aşınca firmware motorları durdurur [öneri]: düşmüş robotun tekerleri boşa dönmesin. |
| `kontrol.akim_siniri` | 2,5 | A | [öneri] | Motor başına yazılım akım sınırı [öneri]: çıkış katı, model akımı (d·V − K_e ω)/R bunu aşmayacak biçimde PWM'i kırpar. İki motor 5 A sigortanın altında kalır. |
| `kontrol.olu_bolge_telafisi` | 0,5 | - | [öneri] | Ölü bölge telafisi [öneri]: motoru döndürmeye başlatan PWM'in (boşta akım × R / V_pil) bu oranı komutun işaretiyle eklenir, sıfır civarında doğrusal geçişle. İkizde 0 / 0,5 / 0,8 denendi: 0,8 dişli boşluğunda rotoru serbestçe savurup titreşimi artırır, 0 duruşta kaymayı artırır. |
| `kontrol.zit_emk_telafisi` | evet | - | [öneri] | Çıkış katı istenen torku gerilime çevirirken enkoder hızıyla zıt EMK'yı ekler [öneri]: V = R τ/K_t + K_e ω. |
| `kontrol.ileri_besleme` | evet | - | [öneri] | Referans ivmesinden ileri besleme [öneri]: sabit ivmede gereken eğim (c1/mgl)·ẍ ve tork M_x r ẍ, dönüşte (2r/d) J_ψ ψ̈. Katsayılar doğrusal modelden (kutulu, satın alınan motor) hesaplanır; parametreler ölçülünce kendiliğinden güncellenir. |
| `kontrol.referans_suzgeci` | 0,1 | s | [öneri] | Trapez hız profili kritik sönümlü ikinci dereceden süzgeçten geçer [öneri]: ivme sürekli olur, ileri besleme sıçramaz. |
| `senaryo.baslangic_egimi` | 2 | ° | [öneri] | Ö1-1, Ö1-2/3 ve Ö2'de robot elle dik konuma bırakılırken dengeden sapma [öneri]. |
| `senaryo.mesafe_toleransi` | 0,1 | - | [öneri] | 'Yaklaşık 1 m' ve 'yaklaşık 0,5 m' için kabul payı, oran [öneri]: şartnamede sayısal tolerans yok. |
| `senaryo.aci_toleransi` | 10 | ° | [öneri] | 'Yaklaşık 90°' dönüş için kabul payı [öneri]: şartnamede sayısal tolerans yok. |
| `senaryo.durma_hizi` | 0,05 | m/s | [öneri] | Durma penceresi boyunca robotun hızı (0,5 s kayan ortalama) bunun altında kalmalı [öneri]: ortalama, gözlemcinin ve kameranın gördüğü hareketi temsil eder; dişli boşluğundaki anlık titreşimi saymaz. |
| `senaryo.toparlanma_acisi` | 2 | ° | [öneri] | Ö1-4 toparlanma ölçütü [öneri]: gövde eğimi dik duruşun (KM aksın üstünde) ±2°'si içine girer ve simülasyon sonuna (12 s) kadar orada kalır. Sonrasında robotun yavaşça gidip gelmesi not olarak raporlanır. |
| `senaryo.statik_kayma_siniri` | 0,25 | m | [öneri] | Ö1-1'de başlangıç noktasından uzaklaşma için uyarı eşiği [öneri]: şartnamede sınır yok, geçti/kaldıyı etkilemez. |
| `senaryo.tepki_esigi` | 0,01 | m | [öneri] | Ö2 tepki süresi: komut verildikten sonra teker 1 cm (dönüşte 2°) hareket edince fiziksel tepki başlamış sayılır [öneri]. |
| `simulasyon.fizik_adimi` | 0,0005 | s | [öneri] | Fizik çekirdeğinin sabit adımı [öneri]: kontrol periyodunun onda biri; yakınsama testi tests/test_ikiz.py'de. |
| `simulasyon.tohum` | 2026 | - | [öneri] | Gürültü üreteci tohumu [öneri]: her senaryo bundan türetilen sabit tohumla koşar, sonuçlar tekrarlanabilir. |

### 11.6 Senaryolar ve geçti/kaldı ölçütleri

Her senaryo şartnamedeki testi birebir uygular; robot BÜTÜN kutulu senaryolarda kutuyu taşır. Bütün alt testler için ortak koşullar: denge korunur (iki teker dışında bir parça yere değmez, yere değme açısı ileri 58,9°, geri 74,2°), kutu düşmez (kutunun yuvada gördüğü görünür eğim 0,1 s ortalamada devrilme açısını, 63°, aşmaz) ve sigorta atmaz (1 s etkin akım ≤ 5 A). Şartnamede sayısal tolerans olmayan yerlerde seçilen eşikler [öneri] diye işaretlidir ve parametre dosyasındadır.

| Senaryo | Akış | Geçme ölçütü (alt testin kendi koşulları) |
| --- | --- | --- |
| Ö1-1 statik denge (30 s) | Robot dik konumun 2° önünde bırakılır; 30 s | 30 s düşmez (şartname); başlangıçtan uzaklaşma 0,25 m'yi aşarsa uyarı [öneri] |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | t = 1 s: ileri 1,0 m (4 s profil); yerleşme 1 s + 3 s dur; geri 1,0 m; 3 s dur | Her yönde 1,0 m ± %10 [öneri]; 3 s boyunca ortalama hız ≤ 0,05 m/s [öneri] |
| Ö1-4 +10°'den toparlanma | Gövde +10°'de durağan bırakılır (kontrolcü açık); 12 s | 10 s içinde eğim dik duruşun ±2°'sine girer ve kalır [öneri]; iki yön birlikte geçmeli (şartname) |
| Ö1-4 −10°'den toparlanma | Gövde −10°'de durağan bırakılır; 12 s | Aynı |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | Eldivenden sırayla: ileri 0,5 m (3 s), geri, sola 90° (2 s), sağa; her komuttan sonra yerleşme + 1 s dur | Komuttan sonra 2 s içinde tepki (şartname; tepki = teker 1 cm ya da 2° hareket [öneri]); 0,5 m ± %10, 90° ± 10° [öneri]; durur [öneri] |

Düşen senaryoda neden otomatik yazılır: düşmeden önceki 1 s'de PWM ya da akım doyumundaysa "motor doyumu" (akım düşükse devir sınırı, yüksekse tork sınırı), teker kayıyorsa "teker kayması", kestirim hatası 3°'yi aşıyorsa "kestirim hatası", hiçbiri değilse "kontrolcü kararsızlığı".

### 11.7 Sonuçlar (1000 RPM motor)

| Kontrolcü + kestirici | Kutu | Pil | Ö1-1 | Ö1-2 | Ö1-3 | Ö1-4 | Ö2 ileri | Ö2 geri | Ö2 sol 90° | Ö2 sağ 90° | Toplam |
| --- | --- | --- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | ---: |
| LQI + Kalman | takılı | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Kalman | takılı | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Kalman | yok | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Kalman | yok | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Tamamlayıcı | takılı | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Tamamlayıcı | takılı | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Tamamlayıcı | yok | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| LQI + Tamamlayıcı | yok | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Kalman | takılı | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Kalman | takılı | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Kalman | yok | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Kalman | yok | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Tamamlayıcı | takılı | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Tamamlayıcı | takılı | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Tamamlayıcı | yok | dolu | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |
| PID + Tamamlayıcı | yok | boş | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | 8/8 |

*✓ geçti, ✗ kaldı. Ö1-4, +10° ve −10° ikisi birlikte geçince geçer. Toplamlar: LQI + Kalman 32/32, LQI + tamamlayıcı 32/32, PID + Kalman 32/32, PID + tamamlayıcı 32/32.*

Ölçütler, LQI + Kalman:

| Senaryo | Kutu | Pil | En büyük eğim [°] | Yere değme payı [°] | Doyum süresi [s] | Tepe akım [A] | 1 s etkin akım [A] | Teker kayması [s] | Kutu görünür eğimi [°] | Kestirim hatası [°] | Ölçülen | Sonuç |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| Ö1-1 statik denge (30 s) | takılı | dolu | 2,4 | 58,3 | 0,00 | 1,12 | 0,08 | 0,43 | 3,2 | 0,62 | Ö1-1: en çok 0,04 m uzaklaştı | geçti |
| Ö1-1 statik denge (30 s) | takılı | boş | 2,3 | 58,3 | 0,00 | 1,21 | 0,10 | 0,49 | 3,0 | 0,60 | Ö1-1: en çok 0,02 m uzaklaştı | geçti |
| Ö1-1 statik denge (30 s) | yok | dolu | 2,8 | 58,5 | 0,00 | 1,63 | 0,10 | 0,57 | - | 0,57 | Ö1-1: en çok 0,04 m uzaklaştı | geçti |
| Ö1-1 statik denge (30 s) | yok | boş | 2,7 | 58,4 | 0,00 | 1,18 | 0,12 | 0,59 | - | 0,59 | Ö1-1: en çok 0,03 m uzaklaştı | geçti |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | takılı | dolu | 6,4 | 55,4 | 0,00 | 1,33 | 0,16 | 0,35 | 3,8 | 0,64 | Ö1-2: +0,946 m / Ö1-3: -0,976 m | geçti |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | takılı | boş | 6,2 | 55,3 | 0,00 | 1,37 | 0,18 | 0,33 | 3,5 | 0,67 | Ö1-2: +0,939 m / Ö1-3: -0,993 m | geçti |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | yok | dolu | 6,0 | 55,7 | 0,00 | 1,47 | 0,18 | 0,46 | - | 0,59 | Ö1-2: +1,006 m / Ö1-3: -0,985 m | geçti |
| Ö1-2/3 ≈1 m ileri/geri + 3 s dur | yok | boş | 6,5 | 56,3 | 0,00 | 1,41 | 0,22 | 0,51 | - | 0,64 | Ö1-2: +0,963 m / Ö1-3: -0,980 m | geçti |
| Ö1-4 +10°'den toparlanma | takılı | dolu | 10,0 | 48,9 | 0,01 | 4,56 | 0,57 | 0,22 | 6,5 | 0,59 | Ö1-4 (+10°): 0,71 s | geçti |
| Ö1-4 +10°'den toparlanma | takılı | boş | 10,0 | 48,9 | 0,02 | 3,58 | 0,56 | 0,23 | 7,1 | 0,54 | Ö1-4 (+10°): 0,69 s | geçti |
| Ö1-4 +10°'den toparlanma | yok | dolu | 10,0 | 48,9 | 0,01 | 4,56 | 0,57 | 0,33 | - | 0,63 | Ö1-4 (+10°): 0,72 s | geçti |
| Ö1-4 +10°'den toparlanma | yok | boş | 10,0 | 48,9 | 0,02 | 3,58 | 0,53 | 0,25 | - | 0,63 | Ö1-4 (+10°): 0,71 s | geçti |
| Ö1-4 −10°'den toparlanma | takılı | dolu | 10,0 | 57,0 | 0,00 | 4,19 | 0,45 | 0,21 | 7,2 | 0,57 | Ö1-4 (−10°): 0,66 s | geçti |
| Ö1-4 −10°'den toparlanma | takılı | boş | 10,0 | 57,7 | 0,00 | 3,23 | 0,37 | 0,17 | 6,9 | 0,57 | Ö1-4 (−10°): 0,76 s | geçti |
| Ö1-4 −10°'den toparlanma | yok | dolu | 10,0 | 57,8 | 0,00 | 3,99 | 0,40 | 0,24 | - | 0,61 | Ö1-4 (−10°): 0,58 s | geçti |
| Ö1-4 −10°'den toparlanma | yok | boş | 10,0 | 58,0 | 0,00 | 3,38 | 0,38 | 0,22 | - | 0,72 | Ö1-4 (−10°): 0,61 s | geçti |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | takılı | dolu | 5,7 | 55,9 | 0,00 | 1,22 | 0,12 | 0,57 | 3,8 | 0,61 | Ö2 ileri: +0,476 m / Ö2 geri: -0,502 m / Ö2 sol 90°: +89,9° / Ö2 sağ 90°: -89,7° | geçti |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | takılı | boş | 5,3 | 56,2 | 0,00 | 1,20 | 0,15 | 0,57 | 3,7 | 0,62 | Ö2 ileri: +0,474 m / Ö2 geri: -0,502 m / Ö2 sol 90°: +89,8° / Ö2 sağ 90°: -89,6° | geçti |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | yok | dolu | 6,1 | 57,1 | 0,00 | 1,78 | 0,14 | 0,82 | - | 0,59 | Ö2 ileri: +0,524 m / Ö2 geri: -0,497 m / Ö2 sol 90°: +89,9° / Ö2 sağ 90°: -89,7° | geçti |
| Ö2 0,5 m ileri/geri, 90° sol/sağ | yok | boş | 6,0 | 57,0 | 0,00 | 1,28 | 0,19 | 0,77 | - | 0,59 | Ö2 ileri: +0,463 m / Ö2 geri: -0,492 m / Ö2 sol 90°: +89,8° / Ö2 sağ 90°: -89,6° | geçti |

*Yere değme payı: yere değme açısına kalan en küçük açı. Doyum süresi: PWM %100'de ya da akım sınırında geçen toplam süre. Kutu görünür eğimi: 0,1 s ortalama.*

**Kalan alt testler ve nedenleri (ana matris, 0 adet):**

- Ana matriste kalan alt test yok.

**Yorum.**

- **Denge ve toparlanma.** Hareketli senaryolarda en büyük eğim 6,5°, yere değme payı en az 48,9°: gövdenin yere değmesine çok uzaktır. ±10°'den toparlanma boş pilde LQI ile 0,69 s, PID ile 0,51 s (şartname sınırı 10 s).
- **Motor kullanımı.** En uzun doyum süresi 0,02 s (Ö1-4'ün ilk anları), tepe akım 4,56 A (iki motor toplamı), 1 s etkin akım en çok 0,57 A: 5 A sigortanın çok altında. §4'teki el hesabı ±10°'yi 0,5 s'de ve 2 kat emniyetle istediği için kapalı çevrimin gerçek talebinden yüksektir.
- **Ö2.** Komuttan tepkiye geçen süre (kablosuz gecikme dahil; ileri, geri, sol, sağ): 0,82, 0,76, 0,52, 0,58 s; sınır 2 s.
- **Kutu.** Kutunun gördüğü görünür eğim en çok 7,2° (0,1 s ortalama): sürtünme açısı (16,7°) ve devrilme açısının (63°) altında. Dişli boşluğundaki çarpmalar ms'lik darbelerle çok daha büyük anlık değerler üretir; bunlar kutuyu ancak duvara kadar (boşluk kadar) kaydırabilir.
- **Notlar:** toparlandıktan sonra yavaş salınım (4 alt testte, ör. Ö1-4 (+10°), LQI + Kalman).
- **Dişli boşluğu.** Robot dengede dururken gereken tork sıfıra yakındır, bu yüzden dişliler zamanın büyük kısmında boşlukta kalır ve kontrolcü onları iki yöne çarptırır. Simülasyonda bu, PWM'de ve akımda yüksek frekanslı salınım olarak görünür (Şekil 14–16) ve tekerin çarpma anında kısa süre kaymasına yol açar. Ölü bölge telafisi 0,8'den 0,5'e indirilince titreşim azaldı. Boşluk ölçülünce bu sonuçlar yenilenmelidir.

![Şekil 14](sekiller/sekil_14_ikiz_denge.png)

*Şekil 14: Ö1-1 (30 s statik denge) ve Ö1-4 (±10°'den toparlanma), LQI ve PID, Kalman, kutulu, boş pil. Satırlar: gövde eğimi (yatay çizgi: dik duruş, KM aksın üstünde), aks konumu, sağ motor PWM'i, sağ motor akımı. PWM ve akımdaki yoğun salınım dişli boşluğundandır.*

![Şekil 15](sekiller/sekil_15_ikiz_oteleme.png)

*Şekil 15: Ö1-2/3 (1 m ileri, 3 s dur, 1 m geri, 3 s dur), solda boş, sağda dolu pil.*

![Şekil 16](sekiller/sekil_16_ikiz_o2.png)

*Şekil 16: Ö2 komut dizisi (eldivenden, 0,20 s gecikmeli): eğim, konum, sapma; LQI için iki motorun PWM'i ve akımı.*

![Animasyon](sekiller/ikiz_o1_4.gif)

*Animasyon: Ö1-4, +10°'den toparlanma (LQI + Kalman, boş pil, kutulu), yarı hızda. `python -m denge.ikiz --senaryo O2 --gif o2.gif` ile her senaryo için üretilebilir.*

### 11.8 Sınırlamalar

- Fiziksel parametrelerin hiçbiri ölçülmedi. Sonuçları en çok değiştirenler: rotor ataleti (kaba hesap), dişli boşluğu, motor sürtünmesinin modeli (boşta akım bütün hızlarda Coulomb sürtünmesi sayıldı), motor sabitleri (veri sayfası, [doğrulanamadı]) ve pil iç direnci.
- Dişliler rijit ve çarpmalar plastik kabul edildi; gerçek dişlinin esnekliği ve yağı çarpmayı yumuşatır. Bu yüzden simülasyondaki çarpma anı teker kayması ve PWM titreşimi büyük olasılıkla abartılıdır.
- Zemin düz ve tektir (μ = 0,7, tahmini); tekerin yanal kayması, yuvarlanma direnci, lastik esnekliği yok. Kutu gövdeye rijit bağlı kabul edildi; kayması ve devrilmesi görünür eğimden değerlendirildi.
- MPU6050'nin DLPF'i birinci dereceden süzgeçle temsil edildi; sıcaklıkla sapma kayması, eksen kaçıklığı ve titreşimin jiroskoba etkisi modellenmedi. ESP32'nin zamanlama titremesi (jitter) yok.
- Kazançlar ikizde ayarlandı; donanımda yeniden ayarlanacaklar. Final kuralı gereği 13. haftada, farklı pil doluluklarında doğrulandıktan sonra dondurulmalıdır.

### 11.9 Sonraki adımlar ve 3D simülasyon önerisi

1. **Motor ölçümü (hemen):** §10.1'deki değerlere ek olarak rotor ataleti (motor boşta tam hızdayken besleme kesilir, enkoderden yavaşlama eğrisi kaydedilir) ve dişli boşluğu (§11.2 tablosundaki yöntem). Değerler girilince `python -m denge` her şeyi yeniden üretir.
2. **5. hafta:** `kestirim.py`'deki Kalman süzgeci ESP32'ye taşınır; seri port çizicisinde ivme telafisi açık/kapalı karşılaştırılır. Simülasyondaki kestirim hatası (Şekil 18) gerçek kayıtla karşılaştırılarak sensör parametreleri güncellenir.
3. **6. hafta:** `kontrol.py`'deki LQI ve çıkış katı C'ye çevrilir; ilk aktif denge LQI ile, PID yedek olarak. Ölü bölge telafisi gerçek motorda başlatma PWM'i ölçülerek ayarlanır.
4. **Ousmane ve Mohamad:** eldiven → robot komut gecikmesinin ölçülmüş değeri (şu an 0,20 s tahmini).
5. **3D simülasyon önerisi [öneri].** 2D ikiz kontrolcü ve motor kararları için yeterlidir; 3D ancak şu sorular için gerekir: IR ile istasyona yaklaşma (Ö3; ışın geometrisi, açılı yaklaşma), şarj kontaklarının hizalanması, eğik zeminde ya da eşikte davranış, kutunun yuvada gerçekten kayıp devrilmesi. Bunun için **MuJoCo** önerilir: açık kaynaklıdır, temas ve sürtünme modeli robot kontrolü çalışmalarında yaygın kullanılır, MJCF dosyasındaki eklem ve aktüatörler buradaki parametre dosyasından üretilebilir ve Python bağlantısı mevcut kontrolcü kodunu doğrudan çalıştırabilir. **PyBullet** kurulumu daha kolaydır ve robot tanımı URDF ile yapılır, ama son yıllarda güncellemeleri seyrekleşti ve temas sonuçları adım süresine duyarlı olabilir [doğrulanamadı]. Önerilen yol: (a) `parametreler.toml`'dan MJCF üreten küçük bir betik, (b) aynı `kestirim.py` ve `kontrol.py`'yi MuJoCo döngüsünde koşturup bu 2D ikizle aynı senaryolarda sonuçların örtüştüğünü göstermek, (c) ardından yalnız Ö3 ve kutu senaryolarını 3D'de eklemek. 9.–10. haftalardaki Ö3 çalışmasından önce, Ömer Faruk'un IR verisi geldikten sonra başlanması uygundur.

## Ek A: Dosyalar ve yeniden üretim

```
parametreler.toml        Bütün parametreler (değer, birim, durum, kaynak, aralık)
denge/model.py           Lagrange türetimi, doğrusallaştırma, durum-uzay, transfer fonksiyonu
denge/simulasyon.py      Açık çevrim düşme, referans manevralar (düz çıkış), ters dinamik
denge/motor.py           Devir, tork, çekiş, enkoder; motor sınama aracı (python -m denge.motor)
denge/satin_alinan.py    Kullanılan motorun gereksinimlere karşı sınanması
denge/kutle_merkezi.py   KM, atalet, yere değme açısı, yuvadaki özgül kuvvet
denge/yuva_analizi.py    Kutulu/kutusuz KM, kayma, KM yüksekliği ve yuva karşılaştırması
denge/ikiz/              Dijital ikiz (python -m denge.ikiz): fizik, sensörler, kestirim, kontrol, senaryolar, çizim
denge/rapor.py           Bu belgeyi ve şekilleri üretir (python -m denge)
tests/                   Doğrulama testleri (pytest)
```

```
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python -m denge          # şekiller + bu belge + test özeti
.venv/bin/python -m pytest -q      # testler
.venv/bin/python -m denge.ikiz     # dijital ikiz: senaryo matrisi, özet tablo, docs/simulasyon/sonuclar.csv
```

## Kaynaklar

1. Danışman ekip iş planı (`Danisman_Is_Plani.pdf`): Sefa Nurali Uçak 3. hafta görevi; 3. hafta toplantı teslimatı; haftalık bireysel değerlendirme rubriği; ortak kontrol noktaları.
2. YTÜ EEF ÇDTP, *İki Tekerlekli Ev İçi Hasta Destek Robotu, Güncel Proje Teknik Şartnamesi*, TR v14, 24 Eylül 2026: §4.1, §4.2, §5.2, §5.3, §7, §8.
3. cdtp-robot.netlify.app, *ÇDTP · Hasta Destek Robotu Proje Ortamı*, Malzeme ve Şema bölümleri (18 Ekim 2026'da okundu). Ön malzeme listesi bu referans listeden derlendi; Mete'nin seçimiyle kesinleşecek.
4. direnc.net, *JGB37-520 - 12V 1000RPM Enkoderli Motor* ürün sayfası ve bağlı veri sayfası (pdf.direnc.net/upload/jgb37-520-datasheet.pdf), 22 Kasım 2026'da okundu. Değerler [doğrulanamadı].
5. InvenSense, *MPU-6000 and MPU-6050 Product Specification*, PS-MPU-6000A-00, Revision 3.4, 19 Ağustos 2013: Tablo 6.1 (jiroskop) ve 6.2 (ivmeölçer), 22 Kasım 2026'da mikrocontroller.net kopyasından okundu. DLPF tablosu Register Map belgesindedir, okunamadı [doğrulanamadı].
6. MuJoCo (Google DeepMind, açık kaynak) ve PyBullet (Bullet Physics): 3D simülasyon önerisi için genel bilgi; sürüm ve özellikler kurulumda doğrulanmalı [doğrulanamadı].
