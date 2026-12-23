// İlk denge firmware'i: tamamlayıcı filtre + PID (+ isteğe bağlı hız/konum geri beslemesi),
// ESP32'nin sunduğu WiFi ayar sayfası (sayfa.h) ve güvenlik kilitleri.
//
// Donanım: firmware/donanim_testi ile 17 Aralık 2026'da doğrulanan pinler ve yönler.
// İşaretler: eğim ileri = artı, motor komutu artı = ileri, enkoder ileri = artı.
//
// Durumlar:
//   KAPALI  : sürücü EN LOW, motorlar enerjisiz.
//   BEKLIYOR: "Başlat" basıldı, robot dik konuma (±bekleme açısı) getirilince DENGE'ye geçer.
//   DENGE   : kontrolcü çalışıyor.
//   TEST    : elle motor sürme (süreyle sınırlı).
// Kesmeler (hepsi KAPALI'ya götürür, yeniden "Başlat" gerekir):
//   |eğim - dik açı| > kesme açısı, IMU okunamadı, web bağlantısı koptu (kalp atışı açıksa),
//   seri 's' / web "DUR".
//
// Seri 115200: s=dur, b=başlat, t <sol%> <sag%> <ms>=motor testi, o=ölü bölge ölç, j=jiro sıfırı, v=dik kaydet, d=durum, c=CSV akışı aç/kapat, a=parametreleri yaz,
//              k=parametreleri kaydet, "p <ad> <değer>" parametre değiştir.
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "wifi_ayar.h"
#include "sayfa.h"

// ---------------- Pinler ----------------
const int PIN_SDA = 21, PIN_SCL = 22;
const uint8_t MPU = 0x68;  // MPU6500 (WHO_AM_I 0x70), MPU6050 ile aynı yazmaçlar
const int PIN_EN = 4;      // iki sürücünün R_EN+L_EN'i, 10k ile aşağı çekili
const int SOL_RPWM = 27, SOL_LPWM = 14;
const int SAG_RPWM = 16, SAG_LPWM = 17;
const int SOL_A = 32, SOL_B = 33;
const int SAG_A = 25, SAG_B = 26;
const int PIN_PIL = 35;
const int PIN_DUGME = 0;   // ESP32 kartındaki BOOT düğmesi: bas = başlat / durdur (bilgisayarsız, telefonsuz)
const float PIL_BOLUCU = (100.0f + 27.0f) / 27.0f;
const bool SOL_TERS = false, SAG_TERS = true;  // sağ motor ayna takılı
const float SAYIM_TUR = 440.0f;                 // 11 PPR x4 x 1:10, teker turu başına

const int PWM_HZ = 20000, PWM_BIT = 10;  // 0..1023
const float DT = 0.005f;                 // 200 Hz

// 3S Li-ion için yaklaşık doluluk: 9,9 V = %0, 12,6 V = %100 (doğrusal). 6 V altı: ölçüm bağlı değil → -1
const float PIL_BOS = 9.9f, PIL_DOLU = 12.6f, PIL_YOK = 6.0f;
int pilYuzde(float v) { return v < PIL_YOK ? -1 : (int)lroundf(constrain((v - PIL_BOS) / (PIL_DOLU - PIL_BOS), 0.0f, 1.0f) * 100); }

// ---------------- Parametreler ----------------
struct Param { const char *ad; float *p; float min, max, vars; };
float kp, ki, kd, kv, kx, kt, aciSifir, oluSol, oluSag, oluRampa, maxDoluluk, kesmeAci, beklemeAci, filtreTau,
      jiroIsaret, aciIsaret, motorIsaret, solKazanc, sagKazanc, integralSinir, kalpAtisi, hizTau,
      hizPencereMs, dSuzgecHz, cikisSuzgecHz, egimSinir, hizKaynak, sagTekKanal, ktd, profilHiz, profilIvme,
      donHiz, donIvme, tekerArasi, sagEnkYon, kTrim, trimSinir, solEnkYon, montajAci, solSayimTur, sagSayimTur;
Param PARAM[] = {
  {"kp", &kp, 0, 60, 10.0f},            // %/derece
  {"ki", &ki, 0, 200, 0.0f},            // %/(derece*s)
  {"kd", &kd, 0, 5, 0.9f},              // %/(derece/s)
  {"kv", &kv, -50, 50, 40.0f},           // %/(tur/s)   teker hızı (LQR ile aynı işaret: artı)
  {"kx", &kx, -50, 50, 25.0f},           // %/tur       teker konumu
  {"kt", &kt, 0, 100, 40.0f},           // %/tur       sol-sağ farkı (yön tutma ve dönüş)
  {"ktd", &ktd, 0, 50, 12.0f},          // %/(tur/s)   sol-sağ fark hızı (dönüş sönümü)
  {"aciSifir", &aciSifir, -20, 20, 0.0f},  // derece, dik duruş açısı (kalibrasyon)
  {"oluSol", &oluSol, 0, 30, 0.0f},        // %, sol motoru döndürmeye başlatan doluluk
  {"oluSag", &oluSag, 0, 30, 0.0f},        // %, sağ motor
  {"oluRampa", &oluRampa, 0.1f, 20, 3.0f}, // %, ölü bölge telafisi bu komuta kadar yumuşak girer
  {"maxDoluluk", &maxDoluluk, 10, 90, 60.0f},
  {"kesmeAci", &kesmeAci, 5, 60, 30.0f},   // derece
  {"beklemeAci", &beklemeAci, 1, 15, 3.0f},
  {"filtreTau", &filtreTau, 0.05f, 5, 1.5f},  // s, tamamlayıcı filtre zaman sabiti
  {"jiroIsaret", &jiroIsaret, -1, 1, 1.0f},
  {"aciIsaret", &aciIsaret, -1, 1, 1.0f},
  {"motorIsaret", &motorIsaret, -1, 1, 1.0f},
  {"solKazanc", &solKazanc, 0.2f, 3.0f, 1.0f},   // teker başına güç çarpanı (ölü bölge eklenmeden önce)
  {"sagKazanc", &sagKazanc, 0.2f, 3.0f, 1.0f},
  {"integralSinir", &integralSinir, 0, 50, 15.0f},  // % (integral katkısının sınırı)
  {"kalpAtisi", &kalpAtisi, 0, 1, 1.0f},  // 1: web sayfası 1,5 s susarsa hareketi durdur, yerinde dengede kal
  {"hizTau", &hizTau, 0.001f, 1, 0.01f},  // s, teker hızı süzgeci (pencereden sonra)
  {"hizPencereMs", &hizPencereMs, 5, 60, 25.0f},  // ms, teker hızı bu süredeki sayımdan
  {"dSuzgecHz", &dSuzgecHz, 0, 100, 30.0f},       // Hz, D terimindeki jiro süzgeci (0 = kapalı)
  {"cikisSuzgecHz", &cikisSuzgecHz, 0, 100, 0.0f}, // Hz, motor komutu süzgeci (0 = kapalı)
  {"egimSinir", &egimSinir, 1, 100, 10.0f},       // %, 5 ms'de en çok doluluk değişimi
  {"hizKaynak", &hizKaynak, 0, 2, 0.0f},
  {"sagTekKanal", &sagTekKanal, 0, 1, 1.0f},     // 1: sağ enkoder yalnız B kanalı, yön soldan          // 0: iki teker ortalaması, 1: yalnız sol, 2: yalnız sağ (18 Ara: sağ A kanalı ölü)
  {"profilHiz", &profilHiz, 0.1f, 5, 1.0f},      // tur/s, ileri/geri giderken en büyük hız (1 tur ≈ 20 cm)
  {"profilIvme", &profilIvme, 0.1f, 10, 1.5f},   // tur/s², ileri/geri ivme
  {"donHiz", &donHiz, 0.1f, 5, 1.0f},            // tur/s, dönüşte sol-sağ fark hızı
  {"donIvme", &donIvme, 0.1f, 10, 2.0f},         // tur/s²
  {"tekerArasi", &tekerArasi, 0.1f, 0.4f, 0.20f}, // m, iki teker temas noktası arası (dönüş açısı için)
  {"sagEnkYon", &sagEnkYon, -1, 1, -1.0f},
  {"solEnkYon", &solEnkYon, -1, 1, 1.0f},
  {"solSayimTur", &solSayimTur, 50, 3000, 440.0f}, // sol enkoder sayımı / teker turu (23 Ara: sol motor değişti)
  {"sagSayimTur", &sagSayimTur, 50, 3000, 440.0f},        // sol enkoder sayım yönü (A/B kablo sırası)
  {"montajAci", &montajAci, -180, 180, 0.0f},    // derece: MPU X ekseni etrafında döndürülmüş takılıysa (23 Ara: ~140)
  {"kTrim", &kTrim, 0, 5, 1.0f},                 // derece/(tur*s): dengedeyken konum hatasıyla aciSifir'i düzeltir (0 = kapalı)
  {"trimSinir", &trimSinir, 0, 10, 3.0f},        // derece: düzeltme başlangıç değerinden en çok bu kadar uzaklaşır       // sağ enkoder iki kanalda sayım yönü (A/B kablo sırası)
};
const int NPARAM = sizeof(PARAM) / sizeof(PARAM[0]);
Preferences nvs;

void varsayilan() { for (int i = 0; i < NPARAM; i++) *PARAM[i].p = PARAM[i].vars; }
void yukle() {
  nvs.begin("denge", true);
  for (int i = 0; i < NPARAM; i++) *PARAM[i].p = nvs.getFloat(PARAM[i].ad, PARAM[i].vars);
  nvs.end();
}
void kaydet() {
  nvs.begin("denge", false);
  for (int i = 0; i < NPARAM; i++) nvs.putFloat(PARAM[i].ad, *PARAM[i].p);
  nvs.end();
}
bool paramAyarla(const String &ad, float v) {
  for (int i = 0; i < NPARAM; i++)
    if (ad == PARAM[i].ad) {
      if (isnan(v)) return false;
      *PARAM[i].p = constrain(v, PARAM[i].min, PARAM[i].max);
      return true;
    }
  return false;
}

// ---------------- Enkoder ----------------
volatile long sayacSol = 0, sayacSag = 0;
volatile uint8_t durumSol = 0, durumSag = 0;
const int8_t QTAB[16] = {0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0};
// Tanı: kanal başına kenar sayısı ve geçersiz geçiş (iki kanal birden değişti) sayısı
volatile uint32_t kenar[2][2] = {{0, 0}, {0, 0}}, gecersiz[2] = {0, 0};
// Geçersiz geçişte (iki kanal birden değişti, bir ara durum kaçtı) son yöne 2 adım say.
// 18 Aralık: sağ enkoderde Hall sensörleri arası faz dar, ileri dönüşte ~%12 geçiş böyle.
volatile int8_t sonYon[2] = {1, 1};
// 18 Aralık: sağ A kanalı (GPIO 25) sinyal vermiyor. sagTekKanal=1 iken sağ teker yalnız B kenarlarından
// sayılır (kenar başına 2 sayım, tur başına yine ~440) ve yön sol tekerden alınır (denge/düz gidişte aynı yön).
volatile bool sagTekKanalV = true;
volatile int8_t sagEnkYonV = 1, solEnkYonV = 1;  // 18 Ara akşam: onarımdan sonra sağ enkoder A/B yer değiştirdi
void IRAM_ATTR isrSol() {
  uint8_t y = (digitalRead(SOL_A) << 1) | digitalRead(SOL_B);
  uint8_t f = y ^ durumSol; if (f & 2) kenar[0][0]++; if (f & 1) kenar[0][1]++;
  int8_t a = QTAB[(durumSol << 2) | y] * solEnkYonV;
  if (f == 3) { gecersiz[0]++; sayacSol += 2 * sonYon[0]; } else if (a) { sayacSol += a; sonYon[0] = a; }
  durumSol = y;
}
void IRAM_ATTR isrSag() {
  uint8_t y = (digitalRead(SAG_A) << 1) | digitalRead(SAG_B);
  uint8_t f = y ^ durumSag; if (f & 2) kenar[1][0]++; if (f & 1) kenar[1][1]++;
  if (sagTekKanalV) {
    // ham sayımda ileri = eksi; sol ile aynı ham yön işaretini kullan
    if (f & 1) sayacSag += 2 * sonYon[0];
    durumSag = y;
    return;
  }
  int8_t a = QTAB[(durumSag << 2) | y] * sagEnkYonV;
  if (f == 3) { gecersiz[1]++; sayacSag += 2 * sonYon[1]; } else if (a) { sayacSag += a; sonYon[1] = a; }
  durumSag = y;
}

// ---------------- Motor ----------------
void pwmYaz(int kanal, int d) { ledcWrite(kanal, d); }
void motorYaz(int kr, int kl, float yuzde) {
  int d = (int)(fabsf(yuzde) * ((1 << PWM_BIT) - 1) / 100.0f);
  if (yuzde >= 0) { pwmYaz(kl, 0); pwmYaz(kr, d); }
  else            { pwmYaz(kr, 0); pwmYaz(kl, d); }
}
void motorlar(float sol, float sag) {
  motorYaz(0, 1, SOL_TERS ? -sol : sol);
  motorYaz(2, 3, SAG_TERS ? -sag : sag);
}

// ---------------- IMU ----------------
bool mpuYaz(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU); Wire.write(reg); Wire.write(v);
  return Wire.endTransmission() == 0;
}
bool mpuOku(int16_t *ay, int16_t *az, int16_t *gx) {
  Wire.beginTransmission(MPU); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)14) != 14) return false;
  uint8_t b[14];
  for (int i = 0; i < 14; i++) b[i] = Wire.read();
  *ay = (b[2] << 8) | b[3]; *az = (b[4] << 8) | b[5]; *gx = (b[8] << 8) | b[9];
  return true;
}
void mpuKur() {
  mpuYaz(0x6B, 0x00);  // uyan
  delay(50);
  mpuYaz(0x19, 0x00);  // örnekleme 1 kHz
  mpuYaz(0x1A, 0x03);  // DLPF ~44 Hz
  mpuYaz(0x1B, 0x08);  // jiro ±500 °/s → 65,5 LSB/(°/s)
  mpuYaz(0x1C, 0x00);  // ivme ±2 g
}
const float JIRO_LSB = 65.5f;

// ---------------- Paylaşılan durum ----------------
enum Durum { KAPALI, BEKLIYOR, DENGE, TEST };
const char *DURUM_AD[] = {"KAPALI", "BEKLIYOR", "DENGE", "TEST"};
volatile Durum durum = KAPALI;
const char *volatile sebep = "acilis";
char mesajTam[96] = "";   // son işlem sonucu (ölü bölge ölçümü, motor testi)
volatile bool oluOlcIste = false;
volatile long testBasSol = 0, testBasSag = 0;
volatile uint32_t sonKalp = 0;      // web sayfasından son istek (ms)
volatile bool webBaslatti = false;
volatile bool jiroKalIste = false;
volatile bool dikIste = false;
volatile bool sifirlaIste = false;
volatile float testSol = 0, testSag = 0;
volatile uint32_t testBitis = 0;
// Hareket komutları: hedef konum/yön; referans bunlara yamuk profille gider
const float TEKER_CEVRE = 2 * PI * 0.0325f;   // m (65 mm teker)
float ileriKomut = 0, donusKomut = 0;          // elle sürüş: tur/s (ileri), tur/s (sol-sağ fark)
volatile float hedefKonum = 0, hedefFark = 0;  // tur
volatile bool hareketSifirla = false;
float konumRef = 0, hizRef = 0, farkRef = 0, farkHizRef = 0;
volatile float fark = 0, farkHiz = 0;

// Kontrol döngüsü çıktıları (web/seri için)
volatile float aci = 0, aciIvme = 0, jiro = 0, u = 0, uSol = 0, uSag = 0, hiz = 0, konum = 0, pil = 0;
volatile float jiroBias = 0, integral = 0;
volatile uint32_t donguUs = 0, donguMaxUs = 0, imuHata = 0;
volatile bool imuVar = false;

// 50 Hz kayıt halkası
struct Kayit { uint32_t t; float aci, jiro, u, hiz, konum; uint8_t d; };
const int HALKA = 512;
Kayit halka[HALKA];
volatile uint32_t halkaSay = 0;
portMUX_TYPE kilit = portMUX_INITIALIZER_UNLOCKED;
bool csvAkis = false;

void kes(const char *neden) {
  digitalWrite(PIN_EN, LOW);
  motorlar(0, 0);
  oluOlcIste = false;
  cikisSifirla();
  if (durum != KAPALI) { sebep = neden; Serial.printf("# KESILDI: %s\n", neden); }
  durum = KAPALI;
  integral = 0;
}

void baslat(bool web) {
  if (!imuVar) { sebep = "IMU yok"; return; }
  integral = 0;
  noInterrupts(); sayacSol = sayacSag = 0; interrupts();
  webBaslatti = web;
  sonKalp = millis();
  durum = BEKLIYOR;
  sebep = "dik konum bekleniyor";
}

float suzgecK(float hz) { return hz <= 0 ? 1.0f : 1.0f - expf(-2.0f * PI * hz * DT); }

// Yamuk hız profili: ref, hedefe vmax ve amax sınırlarıyla gider, hedefte durur
void profil(float hedef, float &ref, float &v, float vmax, float amax) {
  float e = hedef - ref;
  float vDur = sqrtf(2.0f * amax * fabsf(e));            // tam hedefte durmak için en büyük hız
  float vIst = constrain(e >= 0 ? vDur : -vDur, -vmax, vmax);
  v += constrain(vIst - v, -amax * DT, amax * DT);
  ref += v * DT;
  if (fabsf(hedef - ref) < 0.002f && fabsf(v) < 2 * amax * DT) { ref = hedef; v = 0; }
}
// Gidilecek mesafe (m) ve dönüş açısı (derece, artı = sağa) → tur
void git(float metre) { hedefKonum += metre / TEKER_CEVRE; }
void don(float derece) { hedefFark += derece / 360.0f * 2 * PI * tekerArasi / TEKER_CEVRE; }

// Ölü bölge ölçümü (KAPALI iken, tekerler HAVADA): doluluğu %0,5 adımlarla artırır,
// teker 150 ms'de 8 sayımdan fazla dönünce o değeri alır. Her teker ve yön için.
float oluOlcTek(int taraf, int yon) {
  for (float d = 1.0f; d <= 40.0f; d += 0.5f) {
    if (durum != KAPALI || !oluOlcIste) break;
    noInterrupts(); long b = taraf ? sayacSag : sayacSol; interrupts();
    digitalWrite(PIN_EN, HIGH);
    if (taraf == 0) motorlar(yon * d, 0); else motorlar(0, yon * d);
    vTaskDelay(pdMS_TO_TICKS(150));
    noInterrupts(); long e = taraf ? sayacSag : sayacSol; interrupts();
    if (labs(e - b) > 8) { motorlar(0, 0); digitalWrite(PIN_EN, LOW); vTaskDelay(pdMS_TO_TICKS(400)); return d; }
  }
  motorlar(0, 0); digitalWrite(PIN_EN, LOW);
  return -1;
}
void oluOlc() {
  float m[2][2];
  for (int t = 0; t < 2; t++) for (int y = 0; y < 2; y++) m[t][y] = oluOlcTek(t, y ? -1 : 1);
  motorlar(0, 0); digitalWrite(PIN_EN, LOW);
  if (!oluOlcIste) { snprintf(mesajTam, sizeof(mesajTam), "olu bolge olcumu iptal"); return; }
  oluOlcIste = false;
  snprintf(mesajTam, sizeof(mesajTam), "olu bolge: sol ileri %.1f geri %.1f | sag ileri %.1f geri %.1f (%%)",
           m[0][0], m[0][1], m[1][0], m[1][1]);
  Serial.printf("# %s\n", mesajTam);
  if (m[0][0] > 0 && m[0][1] > 0 && m[1][0] > 0 && m[1][1] > 0) {
    oluSol = 0.9f * fmaxf(m[0][0], m[0][1]);   // arkadaşın kodundaki gibi %90'ı: aşırı telafi titretir
    oluSag = 0.9f * fmaxf(m[1][0], m[1][1]);
  } else strncat(mesajTam, " DONMEYEN VAR, ayar degismedi", sizeof(mesajTam) - strlen(mesajTam) - 1);
}

// Komut → motor: süzgeç, yumuşak ölü bölge, sınır, değişim hızı sınırı
float cikisSuz[2] = {0, 0}, cikisOnceki[2] = {0, 0};
float motorCikis(int t, float x) {
  cikisSuz[t] += suzgecK(cikisSuzgecHz) * (x - cikisSuz[t]);
  x = cikisSuz[t];
  x *= (t == 0 ? solKazanc : sagKazanc);
  x += (t == 0 ? oluSol : oluSag) * constrain(x / oluRampa, -1.0f, 1.0f);
  x = constrain(x, -maxDoluluk, maxDoluluk);
  x = constrain(x, cikisOnceki[t] - egimSinir, cikisOnceki[t] + egimSinir);
  cikisOnceki[t] = x;
  return x;
}
void cikisSifirla() { cikisSuz[0] = cikisSuz[1] = cikisOnceki[0] = cikisOnceki[1] = 0; }

// ---------------- Kontrol görevi (çekirdek 1, 200 Hz) ----------------
void kontrolGorevi(void *) {
  TickType_t son = xTaskGetTickCount();
  const int HG = 13;               // kayan pencere geçmişi (en çok 12 örnek = 60 ms)
  long gecSol[HG] = {0}, gecSag[HG] = {0};
  int gi = 0;
  float hizSuz = 0, jiroD = 0;
  int dikSayac = 0, kayitBol = 0;
  bool ilk = true;
  for (;;) {
    vTaskDelayUntil(&son, pdMS_TO_TICKS(5));
    uint32_t t0 = micros();

    // Jiro sıfır kalibrasyonu (yalnız KAPALI iken, 1 s hareketsiz)
    if (jiroKalIste && durum == KAPALI) {
      double top = 0; int n = 0;
      for (int i = 0; i < 400; i++) {
        int16_t ay, az, gx;
        if (mpuOku(&ay, &az, &gx)) { top += gx; n++; }
        delayMicroseconds(2500);
      }
      if (n > 100) jiroBias = top / n / JIRO_LSB;
      jiroKalIste = false;
      son = xTaskGetTickCount();
      Serial.printf("# jiro sifiri = %.3f d/s\n", jiroBias);
      continue;
    }
    if (oluOlcIste && durum == KAPALI) { oluOlc(); oluOlcIste = false; son = xTaskGetTickCount(); continue; }

    int16_t ay, az, gx;
    bool ok = mpuOku(&ay, &az, &gx);
    if (!ok) {
      imuHata++;
      if (imuHata > 5) { imuVar = false; if (durum == DENGE || durum == BEKLIYOR) kes("IMU okunamadi"); }
      continue;
    }
    imuHata = 0; imuVar = true;

    // Eğim: MPU X ekseni etrafında; geri yatınca eksi, ileri artı.
    float ham = atan2f((float)ay, (float)az) * 57.29578f - montajAci;
    if (ham > 180) ham -= 360; else if (ham < -180) ham += 360;
    float ai = aciIsaret * ham;
    float g = jiroIsaret * aciIsaret * ((float)gx / JIRO_LSB - jiroBias);
    if (ilk) { aci = ai; ilk = false; }
    float alfa = filtreTau / (filtreTau + DT);
    aci = alfa * (aci + g * DT) + (1 - alfa) * ai;
    aciIvme = ai; jiro = g;
    jiroD += suzgecK(dSuzgecHz) * (g - jiroD);

    if (dikIste) { aciSifir = aci; dikIste = false; Serial.printf("# dik aci = %.2f\n", aciSifir); }

    // Teker hız/konum (tur/s, tur), iki teker ortalaması
    noInterrupts(); long sl = -sayacSol, sr = -sayacSag; interrupts();  // ileri = artı
    if (sifirlaIste) {
      noInterrupts(); sayacSol = sayacSag = 0; interrupts(); sl = sr = 0;
      for (int i = 0; i < HG; i++) gecSol[i] = gecSag[i] = 0;
      sifirlaIste = false;
    }
    // Teker hızı: son N örnekteki sayım / (N*DT). Tek 5 ms'de bir sayım ~0,5 tur/s sıçrama yapar.
    int n = constrain((int)lroundf(hizPencereMs / 5.0f), 1, HG - 1);
    int eski = (gi + 1 - n + HG) % HG;
    float dS = sl - gecSol[eski], dR = sr - gecSag[eski];
    dS /= solSayimTur; dR /= sagSayimTur;  // tur
    float tl = sl / solSayimTur, tr = sr / sagSayimTur;
    float hAni = (hizKaynak > 1.5f ? dR : hizKaynak > 0.5f ? dS : 0.5f * (dS + dR)) / (n * DT);
    gi = (gi + 1) % HG; gecSol[gi] = sl; gecSag[gi] = sr;
    float b = DT / (hizTau + DT);
    hizSuz += b * (hAni - hizSuz);
    hiz = hizSuz;
    konum = hizKaynak > 1.5f ? tr : hizKaynak > 0.5f ? tl : 0.5f * (tl + tr);
    fark = tl - tr;
    farkHiz += b * (((dS - dR) / (n * DT)) - farkHiz);
    if (hareketSifirla || durum != DENGE) {
      hedefKonum = konumRef = konum; hedefFark = farkRef = fark; hizRef = farkHizRef = 0;
      ileriKomut = donusKomut = 0; hareketSifirla = false;
    } else {
      hedefKonum += ileriKomut * DT; hedefFark += donusKomut * DT;
      profil(hedefKonum, konumRef, hizRef, profilHiz, profilIvme);
      profil(hedefFark, farkRef, farkHizRef, donHiz, donIvme);
    }

    // Otomatik dik açı düzeltmesi: kalıcı konum hatası, dik açının yanlışlığından gelir (konum hatasının integrali).
    // Kalıcı kayda yalnız "k" / sayfadaki kaydet ile geçer.
    static float aciSifir0 = 0;
    static bool trimAktif = false;
    if (durum == DENGE && kTrim > 0) {
      if (!trimAktif) { aciSifir0 = aciSifir; trimAktif = true; }
      aciSifir = constrain(aciSifir - kTrim * (konum - konumRef) * DT, aciSifir0 - trimSinir, aciSifir0 + trimSinir);
    } else trimAktif = false;
    float hata = aci - aciSifir;
    Durum d = durum;

    if ((d == DENGE || d == BEKLIYOR) && kalpAtisi > 0.5f && webBaslatti && millis() - sonKalp > 1500) {
      // 23 Ara: motorları kesme (robot düşer); yalnız elle sürüşü durdur, olduğu yerde dengede kal.
      webBaslatti = false; ileriKomut = donusKomut = 0; hareketSifirla = true;
      sebep = "web koptu, yerinde dengede";
    }

    if (d == BEKLIYOR) {
      digitalWrite(PIN_EN, LOW); motorlar(0, 0);
      if (fabsf(hata) < beklemeAci && fabsf(g) < 17.0f) { if (++dikSayac > 100) {  // 0,5 s dik ve sakin
          dikSayac = 0; integral = 0; cikisSifirla(); jiroD = g;
          noInterrupts(); sayacSol = sayacSag = 0; interrupts(); sl = sr = 0;
          for (int i = 0; i < HG; i++) gecSol[i] = gecSag[i] = 0;
          hizSuz = 0; farkHiz = 0; hareketSifirla = true;
          durum = DENGE; d = DENGE; sebep = "dengede"; Serial.println("# DENGE basladi"); } }
      else dikSayac = 0;
      u = uSol = uSag = 0;
    }

    if (d == DENGE) {
      if (fabsf(hata) > kesmeAci) { kes("egim kesme acisini asti"); u = uSol = uSag = 0; }
      else {
        float p = kp * hata, dd = kd * jiroD;
        float yeniI = integral + ki * hata * DT;
        yeniI = constrain(yeniI, -integralSinir, integralSinir);
        float hv = kv * (hiz - hizRef) + kx * (konum - konumRef);
        float ham = p + yeniI + dd + hv;
        // doyumda integrali dondur
        if (fabsf(ham) < maxDoluluk || (ham > 0) != (hata > 0)) integral = yeniI;
        ham = p + integral + dd + hv;
        ham *= motorIsaret;
        float cik = ham;
        float don = kt * (farkRef - fark) + ktd * (farkHizRef - farkHiz);
        float s1 = motorCikis(0, cik + don);
        float s2 = motorCikis(1, cik - don);
        digitalWrite(PIN_EN, HIGH);
        motorlar(s1, s2);
        u = cik; uSol = s1; uSag = s2;
      }
    }

    if (d == TEST) {
      if ((int32_t)(millis() - testBitis) >= 0) {
        kes("test bitti"); sebep = "test bitti"; u = uSol = uSag = 0;
        snprintf(mesajTam, sizeof(mesajTam), "test: sol %.2f tur, sag %.2f tur (ileri = arti)",
                 (sl - testBasSol) / solSayimTur, (sr - testBasSag) / sagSayimTur);
        Serial.printf("# %s\n", mesajTam);
      }
      else {
        float s1 = constrain(testSol, -maxDoluluk, maxDoluluk), s2 = constrain(testSag, -maxDoluluk, maxDoluluk);
        digitalWrite(PIN_EN, HIGH); motorlar(s1, s2); uSol = s1; uSag = s2; u = (s1 + s2) / 2;
      }
    }
    if (d == KAPALI) { digitalWrite(PIN_EN, LOW); motorlar(0, 0); u = uSol = uSag = 0; }

    if (++kayitBol >= 4) {
      kayitBol = 0;
      portENTER_CRITICAL(&kilit);
      Kayit &k = halka[halkaSay % HALKA];
      k.t = millis(); k.aci = aci - aciSifir; k.jiro = g; k.u = u; k.hiz = hiz; k.konum = konum; k.d = (uint8_t)durum;
      halkaSay++;
      portEXIT_CRITICAL(&kilit);
    }

    uint32_t gecen = micros() - t0;
    donguUs = gecen;
    if (gecen > donguMaxUs) donguMaxUs = gecen;
  }
}

// ---------------- Web ----------------
WebServer sunucu(80);

String paramJson() {
  String s = "{";
  for (int i = 0; i < NPARAM; i++) {
    if (i) s += ",";
    s += "\""; s += PARAM[i].ad; s += "\":"; s += String(*PARAM[i].p, 4);
  }
  return s + "}";
}

void webDurum() {
  sonKalp = millis();
  uint32_t son = sunucu.hasArg("son") ? strtoul(sunucu.arg("son").c_str(), nullptr, 10) : 0;
  String s;
  s.reserve(6000);
  s = "{\"durum\":\""; s += DURUM_AD[durum]; s += "\",\"sebep\":\""; s += sebep;
  s += "\",\"aci\":"; s += String(aci - aciSifir, 2);
  s += ",\"aciHam\":"; s += String(aci, 2);
  s += ",\"aciIvme\":"; s += String(aciIvme, 2);
  s += ",\"jiro\":"; s += String(jiro, 1);
  s += ",\"u\":"; s += String(u, 1);
  s += ",\"uSol\":"; s += String(uSol, 1);
  s += ",\"uSag\":"; s += String(uSag, 1);
  s += ",\"hiz\":"; s += String(hiz, 3);
  s += ",\"konum\":"; s += String(konum, 3);
  s += ",\"integral\":"; s += String(integral, 2);
  s += ",\"aciSifir\":"; s += String(aciSifir, 2);
  s += ",\"jiroBias\":"; s += String(jiroBias, 3);
  s += ",\"pil\":"; s += String(pil, 2);
  { int y = pilYuzde(pil); s += ",\"pilYuzde\":"; if (y < 0) s += "null"; else s += y; }
  s += ",\"donguUs\":"; s += donguUs;
  s += ",\"donguMaxUs\":"; s += donguMaxUs;
  s += ",\"imu\":"; s += imuVar ? "true" : "false";
  s += ",\"rssi\":"; s += WiFi.RSSI();
  s += ",\"mesaj\":\""; s += mesajTam; s += "\"";
  s += ",\"olcuyor\":"; s += oluOlcIste ? "true" : "false";
  // yeni kayıtlar: [t, aci, jiro, u, hiz, konum, durum]
  s += ",\"kayit\":[";
  portENTER_CRITICAL(&kilit);
  uint32_t n = halkaSay;
  portEXIT_CRITICAL(&kilit);
  if (son > n || n - son > 100) son = n > 100 ? n - 100 : 0;
  for (uint32_t i = son; i < n; i++) {
    portENTER_CRITICAL(&kilit);
    Kayit k = halka[i % HALKA];
    portEXIT_CRITICAL(&kilit);
    if (i > son) s += ",";
    s += "["; s += k.t; s += ","; s += String(k.aci, 2); s += ","; s += String(k.jiro, 1); s += ",";
    s += String(k.u, 1); s += ","; s += String(k.hiz, 3); s += ","; s += String(k.konum, 3); s += ","; s += k.d; s += "]";
  }
  s += "],\"son\":"; s += n; s += "}";
  sunucu.send(200, "application/json", s);
}

void webAyar() {
  sonKalp = millis();
  String hatali;
  for (int i = 0; i < sunucu.args(); i++) {
    if (!paramAyarla(sunucu.argName(i), sunucu.arg(i).toFloat())) hatali += sunucu.argName(i) + " ";
  }
  if (hatali.length()) { sunucu.send(400, "text/plain", "bilinmeyen: " + hatali); return; }
  sunucu.send(200, "application/json", paramJson());
}

void webKomut() {
  sonKalp = millis();
  String c = sunucu.arg("c");
  if (c == "dur") { kes("web DUR"); sebep = "web DUR"; }
  else if (c == "baslat") baslat(true);
  else if (c == "dik") dikIste = true;
  else if (c == "jirokal") { if (durum == KAPALI) jiroKalIste = true; else { sunucu.send(409, "text/plain", "once DUR"); return; } }
  else if (c == "sifirla") sifirlaIste = true;
  else if (c == "olu") {
    if (durum != KAPALI) { sunucu.send(409, "text/plain", "once DUR"); return; }
    snprintf(mesajTam, sizeof(mesajTam), "olu bolge olculuyor (~20 s), tekerler HAVADA");
    oluOlcIste = true;
  }
  else if (c == "kaydet") kaydet();
  else if (c == "yukle") yukle();
  else if (c == "varsayilan") varsayilan();
  else if (c == "maxsifirla") donguMaxUs = 0;
  else if (c == "test") {
    if (durum != KAPALI) { sunucu.send(409, "text/plain", "once DUR"); return; }
    testSol = constrain(sunucu.arg("sol").toFloat(), -60, 60);
    testSag = constrain(sunucu.arg("sag").toFloat(), -60, 60);
    int ms = constrain(sunucu.arg("ms").toInt(), 50, 3000);
    testBitis = millis() + ms;
    noInterrupts(); testBasSol = -sayacSol; testBasSag = -sayacSag; interrupts();
    webBaslatti = true; sonKalp = millis();
    durum = TEST; sebep = "motor testi";
  } else if (c == "surus") {
    ileriKomut = constrain(sunucu.arg("ileri").toFloat(), -2, 2);
    donusKomut = constrain(sunucu.arg("donus").toFloat(), -2, 2);
  } else if (c == "git") {
    git(constrain(sunucu.arg("m").toFloat(), -3, 3));
  } else if (c == "don") {
    don(constrain(sunucu.arg("derece").toFloat(), -360, 360));
  } else { sunucu.send(400, "text/plain", "bilinmeyen komut"); return; }
  sunucu.send(200, "application/json", paramJson());
}

// ---------------- Seri ----------------
void durumYaz() {
  Serial.printf("durum=%s (%s) aci=%.2f ivmeAci=%.2f jiro=%.1f u=%.1f hiz=%.3f konum=%.3f pil=%.2f dongu=%lu/%luus IP=%s / %s\n",
                DURUM_AD[durum], (const char *)sebep, aci - aciSifir, aciIvme, jiro, u, hiz, konum, pil,
                (unsigned long)donguUs, (unsigned long)donguMaxUs,
                WiFi.localIP().toString().c_str(), WiFi.softAPIP().toString().c_str());
  Serial.printf("# adc mV: pil(35)=%lu sarj(34)=%lu IR sol(36)=%lu IR sag(39)=%lu\n", (unsigned long)analogReadMilliVolts(35),
                (unsigned long)analogReadMilliVolts(34), (unsigned long)analogReadMilliVolts(36), (unsigned long)analogReadMilliVolts(39));
}
void seriIsle() {
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n'); c.trim();
  if (!c.length()) return;
  char k = c.charAt(0);
  if (k == 's') { kes("seri DUR"); sebep = "seri DUR"; }
  else if (k == 'b') baslat(false);
  else if (k == 'd') durumYaz();
  else if (k == 'c') csvAkis = !csvAkis;
  else if (k == 'a') Serial.println(paramJson());
  else if (k == 'k') { kaydet(); Serial.println("# kaydedildi"); }
  else if (k == 'e') {
    Serial.printf("# enkoder sol A(32)=%d B(33)=%d kenar A=%lu B=%lu gecersiz=%lu | sag A(25)=%d B(26)=%d kenar A=%lu B=%lu gecersiz=%lu\n",
      digitalRead(SOL_A), digitalRead(SOL_B), (unsigned long)kenar[0][0], (unsigned long)kenar[0][1], (unsigned long)gecersiz[0],
      digitalRead(SAG_A), digitalRead(SAG_B), (unsigned long)kenar[1][0], (unsigned long)kenar[1][1], (unsigned long)gecersiz[1]);
    { noInterrupts(); long sl = -sayacSol, sr = -sayacSag; interrupts();
      Serial.printf("# sayac (ileri = arti): sol %ld  sag %ld\n", sl, sr); }
    if (c.length() > 1 && c.charAt(1) == '0') { kenar[0][0] = kenar[0][1] = kenar[1][0] = kenar[1][1] = gecersiz[0] = gecersiz[1] = 0; }
  }
  else if (k == 'j') { if (durum == KAPALI) jiroKalIste = true; }
  else if (k == 'v') dikIste = true;
  else if (k == 'o') { if (durum == KAPALI) { oluOlcIste = true; Serial.println("# olu bolge olculuyor"); } }
  else if (k == 't') {
    float a1 = 0, a2 = 0; int ms = 1000;
    sscanf(c.c_str() + 1, "%f %f %d", &a1, &a2, &ms);
    if (durum == KAPALI) {
      testSol = constrain(a1, -60, 60); testSag = constrain(a2, -60, 60);
      testBitis = millis() + constrain(ms, 50, 3000);
      noInterrupts(); testBasSol = -sayacSol; testBasSag = -sayacSag; interrupts();
      webBaslatti = false; durum = TEST; sebep = "motor testi";
    }
  }
  else if (k == 'p') {
    char ad[24]; float v;
    if (sscanf(c.c_str() + 1, "%23s %f", ad, &v) == 2 && paramAyarla(ad, v)) Serial.printf("# %s=%.4f\n", ad, v);
    else Serial.println("# hatali parametre");
  }
  else if (k == 'g') { float m = c.substring(1).toFloat(); git(constrain(m, -3, 3)); Serial.printf("# git %.2f m\n", m); }
  else if (k == 'r') { float d = c.substring(1).toFloat(); don(constrain(d, -360, 360)); Serial.printf("# don %.0f derece\n", d); }
  Serial.println("# hazir");
}

// ---------------- Kurulum ----------------
void setup() {
  pinMode(PIN_EN, OUTPUT); digitalWrite(PIN_EN, LOW);
  pinMode(PIN_DUGME, INPUT_PULLUP);
  ledcSetup(0, PWM_HZ, PWM_BIT); ledcAttachPin(SOL_RPWM, 0);
  ledcSetup(1, PWM_HZ, PWM_BIT); ledcAttachPin(SOL_LPWM, 1);
  ledcSetup(2, PWM_HZ, PWM_BIT); ledcAttachPin(SAG_RPWM, 2);
  ledcSetup(3, PWM_HZ, PWM_BIT); ledcAttachPin(SAG_LPWM, 3);
  motorlar(0, 0);

  Serial.begin(115200);
  delay(200);
  varsayilan();
  yukle();

  pinMode(SOL_A, INPUT_PULLUP); pinMode(SOL_B, INPUT_PULLUP);
  pinMode(SAG_A, INPUT_PULLUP); pinMode(SAG_B, INPUT_PULLUP);
  durumSol = (digitalRead(SOL_A) << 1) | digitalRead(SOL_B);
  durumSag = (digitalRead(SAG_A) << 1) | digitalRead(SAG_B);
  attachInterrupt(SOL_A, isrSol, CHANGE); attachInterrupt(SOL_B, isrSol, CHANGE);
  attachInterrupt(SAG_A, isrSag, CHANGE); attachInterrupt(SAG_B, isrSag, CHANGE);
  analogSetPinAttenuation(PIN_PIL, ADC_11db);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(5);
  mpuKur();
  jiroKalIste = true;  // açılışta 1 s jiro sıfırı: robotu kıpırdatma

  // WiFi: kendi ağı her zaman açık; wifi_gizli.h varsa ev/telefon ağına da bağlanır
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t) {
    if (e == ARDUINO_EVENT_WIFI_AP_STACONNECTED) Serial.println("# wifi: cihaz baglandi");
    else if (e == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) Serial.println("# wifi: cihaz ayrildi");
    else if (e == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) Serial.println("# wifi: cihaz IP aldi");
  });
#ifdef EV_AGI
  WiFi.mode(WIFI_AP_STA);
#else
  WiFi.mode(WIFI_AP);
#endif
  WiFi.softAP(AP_ADI, AP_SIFRE);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#ifdef EV_AGI
  WiFi.begin(EV_AGI, EV_SIFRE);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) delay(100);
#endif
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // arkadaşın kodundan: düşük güç, gerilim düşümünü azaltır
  MDNS.begin("denge");

  sunucu.on("/", []() { sunucu.send_P(200, "text/html; charset=utf-8", SAYFA); });
  sunucu.on("/durum", webDurum);
  sunucu.on("/ayar", webAyar);
  sunucu.on("/komut", webKomut);
  sunucu.on("/param", []() { sunucu.send(200, "application/json", paramJson()); });
  sunucu.begin();

  xTaskCreatePinnedToCore(kontrolGorevi, "kontrol", 4096, nullptr, 20, nullptr, 1);

  Serial.printf("DENGE FIRMWARE HAZIR. Robot agi: %s / %s -> http://%s\n", AP_ADI, AP_SIFRE,
                WiFi.softAPIP().toString().c_str());
  if (WiFi.status() == WL_CONNECTED) Serial.printf("Ev agi IP: http://%s  (http://denge.local)\n", WiFi.localIP().toString().c_str());
  else Serial.println("Ev agina bagli degil (wifi_gizli.h yok ya da baglanamadi).");
  Serial.println("# hazir");
}

uint32_t sonPil = 0, sonCsv = 0;
uint32_t dugmeZaman = 0;
bool dugmeOnceki = true;
void dugmeIsle() {
  bool b = digitalRead(PIN_DUGME);  // basılıyken LOW
  if (!b && dugmeOnceki && millis() - dugmeZaman > 400) {
    dugmeZaman = millis();
    if (durum == KAPALI) { baslat(false); Serial.println("# dugme: BASLAT"); }
    else { kes("dugme DUR"); sebep = "dugme DUR"; }
  }
  dugmeOnceki = b;
}

void loop() {
  dugmeIsle();
  sagTekKanalV = sagTekKanal > 0.5f;
  sagEnkYonV = sagEnkYon < 0 ? -1 : 1;
  solEnkYonV = solEnkYon < 0 ? -1 : 1;
  sunucu.handleClient();
  seriIsle();
  if (millis() - sonPil > 500) { sonPil = millis(); 
    float v = analogReadMilliVolts(PIN_PIL) * PIL_BOLUCU / 1000.0f;
    pil = (pil < PIL_YOK || v < PIL_YOK) ? v : pil + 0.2f * (v - pil);  // motor akımıyla oynamasın
  }
  if (csvAkis && millis() - sonCsv >= 20) {
    sonCsv = millis();
    Serial.printf("%lu,%.2f,%.1f,%.1f,%.3f,%.3f,%d,%.3f,%.3f\n", (unsigned long)millis(), aci - aciSifir, jiro, u, hiz, konum,
                  (int)durum, (float)fark, konumRef);
  }
  delay(1);
}
