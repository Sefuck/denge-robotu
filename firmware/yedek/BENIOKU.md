# ESP32 yedekleri

`arkadas_iki_motor_testi_2026-12-17_0x0.bin`: Ekipten birinin yüklediği "IKI MOTOR TESTI" kodu
(açılışta 5 s bekler, iki motoru tam hızda döndürür). 17 Aralık 2026'da robotun ESP32'sinden
(MAC 70:4b:ca:90:2e:54, 4 MB flash) 0x0–0x150000 aralığı okundu: önyükleyici, bölüm tablosu ve app0.
Cihazdaki MD5 ile doğrulandı. SHA-256: 045345abc91334f1159303062415dd4de431d2744486cc1b133718219695897f

Geri yükleme (batarya takılı değilken, USB ile):

    esptool --port /dev/cu.usbserial-0001 -b 115200 write-flash 0x0 arkadas_iki_motor_testi_2026-12-17_0x0.bin

Not: Bu USB-seri bağlantısı 460800 baud'da kopuyor; 115200 kullanın.
