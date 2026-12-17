"""ESP32'ye seri komut gönderip yanıtı yazar.

Kullanım: python seri.py [--port P] [--bekle SN] [--sifirla] KOMUT [KOMUT ...]
Her komuttan sonra '# hazir' satırını (ya da zaman aşımını) bekler.
"""
import argparse
import sys
import time

import serial


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", default="/dev/cu.usbserial-0001")
    ap.add_argument("--bekle", type=float, default=120.0)
    ap.add_argument("--sifirla", action="store_true", help="önce EN ile yeniden başlat")
    ap.add_argument("komutlar", nargs="*")
    a = ap.parse_args()

    s = serial.Serial(a.port, 115200, timeout=0.1)
    s.dtr = False
    s.rts = False  # açık kalırsa EN aşağıda kalır, ESP32 sıfırda bekler
    if a.sifirla:
        s.rts = True
        time.sleep(0.1)
        s.rts = False
        time.sleep(1.5)
    sys.stdout.write(s.read(8192).decode("utf-8", "replace"))
    for k in a.komutlar:
        s.write((k + "\n").encode())
        t0 = time.time()
        tampon = ""
        while time.time() - t0 < a.bekle:
            parca = s.read(4096).decode("utf-8", "replace")
            if parca:
                sys.stdout.write(parca)
                sys.stdout.flush()
                tampon += parca
                if "# hazir" in tampon:
                    break
    s.close()


if __name__ == "__main__":
    main()
