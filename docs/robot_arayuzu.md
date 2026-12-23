# Robotun kablosuz arayüzü (telefon uygulaması için)

Robotun ESP32'si kendi WiFi ağını açar. Uygulama bu ağa bağlanıp düz HTTP ile konuşur.

| | |
|---|---|
| Ağ adı / şifre | `DengeRobotu` / `firmware/denge/wifi_ayar.h` içinde |
| Adres | `http://192.168.4.1` |
| Biçim | GET istekleri, yanıtlar JSON |

Kaynak kod: [`firmware/denge/denge.ino`](../firmware/denge/denge.ino) (`webDurum`, `webKomut`).

## Durum: `GET /durum`

Şartnamedeki 1 Hz telemetri (Ö4-1: şarj ve eğim) için bunu saniyede bir çağırmak yeter.
Ayar sayfası 10 Hz ile çağırıyor.

```json
{
  "durum": "DENGE",          // KAPALI | BEKLIYOR | DENGE | TEST
  "sebep": "dengede",        // son durum değişikliğinin nedeni (ör. "egim kesme acisini asti")
  "aci": -0.42,              // gövde eğimi, dik konuma göre [derece], ileri = artı
  "jiro": 1.3,               // eğim hızı [derece/s]
  "hiz": 0.012,              // teker hızı [tur/s], 1 tur ≈ 0,204 m
  "konum": 0.48,             // dengeye geçtiğinden beri yol [tur]
  "u": 3.1,                  // motor komutu [% PWM]
  "pil": 11.9,               // pil gerilimi [V], GPIO35, 100k/27k bölücü
  "pilYuzde": 74,            // yaklaşık doluluk [%]; ölçüm bağlı değilse null
  "rssi": -48,               // WiFi sinyal gücü [dBm]
  "kayit": [[t, aci, jiro, u, hiz, konum, durum], ...],   // son 100 örnek (50 Hz), ?son=N ile yalnız yeniler
  "son": 1234
  // ayrıca: aciHam, aciIvme, uSol, uSag, integral, aciSifir, jiroBias, donguUs, imu, mesaj
}
```

`pilYuzde`: 3S Li-ion için 12,6 V = %100, 9,9 V = %0 doğrusal yaklaşım [öneri]. Motorlar yük çekerken biraz düşük okur.

## Komutlar: `GET /komut?c=...`

| İstek | İş |
|---|---|
| `c=baslat` | dengeyi başlat. Robot dik ve sakin olunca motorlar açılır |
| `c=dur` | motorları hemen kes |
| `c=git&m=0.5` | 0,5 m ileri (eksi = geri, en çok ±3 m) |
| `c=don&derece=90` | 90° sağa dön (eksi = sola) |
| `c=surus&ileri=0.5&donus=0` | elle sürüş hızı [tur/s], 0 = dur |

Yanıt, robotun bütün parametreleri (JSON). Parametre okuma: `GET /param`. Parametre ayarlama:
`GET /ayar?kp=10` (birden çok: `/ayar?kp=10&kd=0.9`). Uygulamanın parametre değiştirmesi gerekmez.

**Güvenlik kuralı:** robot sayfadan ya da uygulamadan (`c=baslat`) başlatıldıysa, `/durum` veya
`/komut` 1,5 s boyunca hiç çağrılmazsa motorlar kendiliğinden durur. Uygulama dengedeyken en az
saniyede bir `/durum` çağırmalı. Robot BOOT düğmesiyle başlatıldıysa bu kural yoktur.

## Şartname eşlemesi

| Şartname | Arayüz |
|---|---|
| Ö2: ileri / geri ~0,5 m, sağ / sol ~90°, dur | `git` (m = ±0,5), `don` (derece = ±90); hareket bitince robot kendiliğinden durur |
| Ö4-1: 1 Hz şarj ve eğim | `/durum` → `pil`, `aci` |
| Ö2: komut eldivenden gelir | Eldivenin komutları ESP32'ye nasıl ulaşacağı (WiFi / ESP-NOW) henüz kararlaştırılmadı |
