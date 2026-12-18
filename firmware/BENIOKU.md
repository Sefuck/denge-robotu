# Denge firmware'i (ESP32)

`firmware/denge/`: robotun üstündeki ESP32'de çalışan denge ve hareket kontrolcüsü, ayar sayfası ve kablosuz arayüz.
Robotta doğrulandı: 18 Aralık 2026'da 147 s yüksüz denge, 0,5 m ileri/geri, 90° ve 180° dönüş.

## Ne yapar

- **Durum kestirimi:** MPU6500 (MPU6050 yazmaçları), tamamlayıcı filtre (τ = 1,5 s), 200 Hz.
- **Kontrol (200 Hz, çekirdek 1):**
  `u = kp·e + ki·∫e + kd·jiro + kv·(hız − hız_ref) + kx·(konum − konum_ref)`, `e = açı − dik açı`.
  Birimler firmware'de: derece, tur, % PWM doluluğu. Kazançlar dijital ikizde
  (`python -m denge.ikiz.firmware_pid --tara lqr`) seçildi: kp 10, ki 0, kd 0,9, kv 40, kx 25.
- **Hareket:** ileri/geri mesafe ve dönüş açısı komutları. Referans yamuk hız profiliyle gider
  (0,6 tur/s, 0,8 tur/s²; 1 tur ≈ 20 cm). Yön, sol–sağ teker farkıyla PD (kt, ktd).
- **Motor çıkışı:** sol/sağ ayrı ölü bölge telafisi, %60 sınır, değişim hızı sınırı. BTS7960, 20 kHz.
- **Güvenlik:**
  - Robot ±3° içinde 0,5 s sakin durmadan motorlar açılmaz.
  - 30° eğimde motorlar kesilir.
  - Sayfadan başlatıldıysa, sayfa 1,5 s susunca motorlar durur.
- **Başlat / durdur:**
  - ESP32 kartındaki **BOOT** düğmesi: bilgisayar ve telefon gerekmez.
  - Web sayfası ya da seri port.

## Derleme ve yükleme

[PlatformIO](https://platformio.org/) gerekir:

```
cd firmware/denge
pio run -t upload
```

Ayarlar (kazançlar, dik açı, ölü bölge…) ESP32'nin kalıcı belleğinde (NVS) tutulur. Yükleme bunları silmez.

## Kullanım

1. ESP32'yi robotun 5 V'undan (buck çıkışı → VIN) besle.
2. Telefonla **DengeRobotu** ağına bağlan (şifre `wifi_ayar.h` içinde) ve **http://192.168.4.1** adresini aç.
3. Robotu dik tutup **BAŞLAT**'a ya da BOOT düğmesine bas. Robot dik ve sakin olunca dengeye geçer.
4. "Hareket" bölümündeki düğmelerle sür. Durdurmak için **DUR**, boşluk tuşu ya da BOOT düğmesi.

Ayar sayfası (`sayfa.h`) şunları gösterir:
- canlı eğim, hız ve komut grafiği;
- bütün kazançlar ve kalibrasyonlar (jiroskop sıfırı, dik açı, ölü bölge ölçümü);
- motor testi, CSV kaydı ve parametre indirme.

Telefon uygulaması için HTTP arayüzü: [`docs/robot_arayuzu.md`](../docs/robot_arayuzu.md).

## Pinler

| İşlev | GPIO |
|---|---|
| MPU SDA / SCL | 21 / 22 |
| Sürücü EN (iki sürücü ortak) | 4 |
| Sol RPWM / LPWM | 27 / 14 |
| Sağ RPWM / LPWM | 16 / 17 |
| Sol enkoder A / B | 32 / 33 |
| Sağ enkoder A / B | 25 / 26 (kablo sırası ters, `sagEnkYon = −1`) |
| Pil gerilimi (bölücü) | 35 |
| Başlat / durdur düğmesi | 0 (BOOT) |

## Seri port komutları (115200)

| Komut | İş |
|---|---|
| `b` / `s` | başlat / dur |
| `g <m>` / `r <derece>` | ileri-geri git / dön (artı = sağ) |
| `p <ad> <değer>`, `a`, `k` | parametre ayarla, hepsini yaz, kalıcı kaydet |
| `d`, `c` | durum, 50 Hz CSV akışı |
| `j`, `v`, `o` | jiroskop sıfırı, dik açıyı kaydet, ölü bölge ölç (tekerler havada) |
| `t <sol%> <sağ%> <ms>`, `e` | motor testi, enkoder tanısı |
