// Donanım testi: MPU6050, enkoderler, iki BTS7960, pil gerilimi, IR alıcılar.
// Pinler ekibin "Robot ESP32 tüm bağlantıları" şemasından (17 Aralık 2026).
// Seri 115200. Komutlar:
//   d                     : bir kez durum yaz
//   p                     : 5 Hz durum akışını aç/kapat
//   m <sol%> <sag%> <ms>  : motorları sür (-60..60), <ms> sonra kendiliğinden durur (en çok 3000)
//   s                     : hemen dur
//   z                     : enkoder sayaçlarını sıfırla
// Güvenlik: açılışta EN (GPIO4) LOW; her komut süreyle sınırlı; doluluk %60 ile sınırlı.
#include <Wire.h>

// MPU6050
const int PIN_SDA = 21, PIN_SCL = 22, PIN_MPU_INT = 19;
const uint8_t MPU = 0x68;
// Sürücüler (R_EN + L_EN ikisi de GPIO4)
const int PIN_EN = 4;
const int SOL_RPWM = 27, SOL_LPWM = 14;
const int SAG_RPWM = 16, SAG_LPWM = 17;
// Enkoderler
const int SOL_A = 32, SOL_B = 33;
const int SAG_A = 25, SAG_B = 26;
// Analog / IR
const int PIN_PIL = 35, PIN_SARJ = 34;
const int PIN_IR_SOL = 36, PIN_IR_SAG = 39;
const float PIL_BOLUCU = (100.0f + 27.0f) / 27.0f;

const int PWM_HZ = 20000, PWM_BIT = 8;
const int DOLULUK_SINIR = 60;
// Motor yönleri (17 Aralık 2026 testi): sol +komut = ileri; sağ motor ayna takıldığı için ters
const bool SOL_TERS = false, SAG_TERS = true;

volatile long sayacSol = 0, sayacSag = 0;
volatile uint8_t durumSol = 0, durumSag = 0;
// Dörtlü çözme tablosu: [eski<<2 | yeni] -> -1, 0, +1
const int8_t QTAB[16] = {0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0};

void IRAM_ATTR isrSol() {
  uint8_t y = (digitalRead(SOL_A) << 1) | digitalRead(SOL_B);
  sayacSol += QTAB[(durumSol << 2) | y];
  durumSol = y;
}
void IRAM_ATTR isrSag() {
  uint8_t y = (digitalRead(SAG_A) << 1) | digitalRead(SAG_B);
  sayacSag += QTAB[(durumSag << 2) | y];
  durumSag = y;
}

// --- PWM (Arduino-ESP32 2.x ve 3.x) ---
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void pwmKur(int pin, int kanal) { ledcAttach(pin, PWM_HZ, PWM_BIT); }
void pwmYaz(int pin, int kanal, int deger) { ledcWrite(pin, deger); }
#else
void pwmKur(int pin, int kanal) { ledcSetup(kanal, PWM_HZ, PWM_BIT); ledcAttachPin(pin, kanal); }
void pwmYaz(int pin, int kanal, int deger) { ledcWrite(kanal, deger); }
#endif

void motorYaz(int rpwm, int kr, int lpwm, int kl, int yuzde) {
  yuzde = constrain(yuzde, -DOLULUK_SINIR, DOLULUK_SINIR);
  int d = abs(yuzde) * ((1 << PWM_BIT) - 1) / 100;
  if (yuzde >= 0) { pwmYaz(lpwm, kl, 0); pwmYaz(rpwm, kr, d); }
  else            { pwmYaz(rpwm, kr, 0); pwmYaz(lpwm, kl, d); }
}

uint32_t durmaZamani = 0;
bool motorAcik = false;

void dur() {
  motorYaz(SOL_RPWM, 0, SOL_LPWM, 1, 0);
  motorYaz(SAG_RPWM, 2, SAG_LPWM, 3, 0);
  digitalWrite(PIN_EN, LOW);
  motorAcik = false;
}

bool mpuYaz(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool mpuOku(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz) {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)14) != 14) return false;
  uint8_t b[14];
  for (int i = 0; i < 14; i++) b[i] = Wire.read();
  *ax = (b[0] << 8) | b[1]; *ay = (b[2] << 8) | b[3]; *az = (b[4] << 8) | b[5];
  *gx = (b[8] << 8) | b[9]; *gy = (b[10] << 8) | b[11]; *gz = (b[12] << 8) | b[13];
  return true;
}

uint8_t mpuKimlik() {
  Wire.beginTransmission(MPU);
  Wire.write(0x75);
  if (Wire.endTransmission(false) != 0) return 0;
  if (Wire.requestFrom(MPU, (uint8_t)1) != 1) return 0;
  return Wire.read();
}

void durumYaz() {
  int16_t ax, ay, az, gx, gy, gz;
  bool ok = mpuOku(&ax, &ay, &az, &gx, &gy, &gz);
  float pil = analogReadMilliVolts(PIN_PIL) * PIL_BOLUCU / 1000.0f;
  noInterrupts();
  // Enkoder işareti (17 Aralık 2026 testi): iki teker ileri dönünce ham sayım eksi → çevrildi
  long sl = -sayacSol, sr = -sayacSag;
  interrupts();
  if (ok) {
    // ±2 g → 16384 LSB/g, ±250 °/s → 131 LSB/(°/s)
    float egimX = atan2f(ay, az) * 57.2958f;
    float egimY = atan2f(-ax, sqrtf((float)ay * ay + (float)az * az)) * 57.2958f;
    Serial.printf("mpu ivme[g]=%.2f %.2f %.2f jiro[d/s]=%.1f %.1f %.1f egimX=%.1f egimY=%.1f | ",
                  ax / 16384.0f, ay / 16384.0f, az / 16384.0f, gx / 131.0f, gy / 131.0f, gz / 131.0f, egimX, egimY);
  } else {
    Serial.print("mpu YOK | ");
  }
  Serial.printf("enk sol=%ld sag=%ld | pil=%.2fV sarj=%d | ir sol=%d sag=%d | motor=%s\n",
                sl, sr, pil, digitalRead(PIN_SARJ), digitalRead(PIN_IR_SOL), digitalRead(PIN_IR_SAG),
                motorAcik ? "ACIK" : "kapali");
}

// I2C taraması: 21/22 iki yönde ve iki hızda, tüm adresler
void i2cTara() {
  const int cift[2][2] = {{21, 22}, {22, 21}};
  const uint32_t hiz[2] = {100000, 20000};
  for (int c = 0; c < 2; c++) for (int h = 0; h < 2; h++) {
    Wire.end();
    Wire.begin(cift[c][0], cift[c][1], hiz[h]);
    Wire.setTimeOut(20);
    Serial.printf("# SDA=%d SCL=%d %lu Hz:", cift[c][0], cift[c][1], (unsigned long)hiz[h]);
    for (uint8_t a = 8; a < 120; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) Serial.printf(" 0x%02X", a);
    }
    Serial.println();
  }
  Wire.end();
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Serial.println("# tarama bitti");
}

// Seviye kontrolü: her pini çekme yukarı ve aşağı ile oku (harici direnç/bağlantı var mı)
void seviye() {
  static const int P[] = {2, 5, 12, 13, 15, 18, 19, 21, 22, 23, 25, 26, 32, 33};
  Wire.end();
  detachInterrupt(SOL_A); detachInterrupt(SOL_B); detachInterrupt(SAG_A); detachInterrupt(SAG_B);
  for (int i = 0; i < 14; i++) {
    pinMode(P[i], INPUT_PULLUP); delay(3); int u = digitalRead(P[i]);
    pinMode(P[i], INPUT_PULLDOWN); delay(3); int d = digitalRead(P[i]);
    Serial.printf("# pin %2d yukari=%d asagi=%d %s\n", P[i], u, d,
                  (u && d) ? "YUKSEGE bagli (dis cekme direnci?)" : (!u && !d) ? "DUSUGE bagli" : "bosta");
  }
  for (int i = 10; i < 14; i++) pinMode(P[i], INPUT_PULLUP);
  attachInterrupt(SOL_A, isrSol, CHANGE); attachInterrupt(SOL_B, isrSol, CHANGE);
  attachInterrupt(SAG_A, isrSag, CHANGE); attachInterrupt(SAG_B, isrSag, CHANGE);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
}

// Yazılımla I2C: hat testi ve 0x68/0x69 WHO_AM_I okuma (donanım I2C'den bağımsız)
static int bbSDA = 21, bbSCL = 22;
static void hatBirak(int p) { pinMode(p, INPUT); }
static void hatCek(int p) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
static void bbBekle() { delayMicroseconds(20); }
static void bbBasla() { hatBirak(bbSDA); hatBirak(bbSCL); bbBekle(); hatCek(bbSDA); bbBekle(); hatCek(bbSCL); bbBekle(); }
static void bbBitir() { hatCek(bbSDA); bbBekle(); hatBirak(bbSCL); bbBekle(); hatBirak(bbSDA); bbBekle(); }
static bool bbYaz(uint8_t v) {
  for (int i = 7; i >= 0; i--) {
    if (v & (1 << i)) hatBirak(bbSDA); else hatCek(bbSDA);
    bbBekle(); hatBirak(bbSCL); bbBekle(); hatCek(bbSCL);
  }
  hatBirak(bbSDA); bbBekle(); hatBirak(bbSCL); bbBekle();
  bool ack = digitalRead(bbSDA) == 0;
  hatCek(bbSCL); bbBekle();
  return ack;
}
static uint8_t bbOku(bool ack) {
  uint8_t v = 0;
  hatBirak(bbSDA);
  for (int i = 0; i < 8; i++) {
    bbBekle(); hatBirak(bbSCL); bbBekle();
    v = (v << 1) | digitalRead(bbSDA);
    hatCek(bbSCL);
  }
  if (ack) hatCek(bbSDA); else hatBirak(bbSDA);
  bbBekle(); hatBirak(bbSCL); bbBekle(); hatCek(bbSCL); hatBirak(bbSDA);
  return v;
}
void yazilimI2C() {
  Wire.end();
  for (int s = 0; s < 2; s++) {
    bbSDA = s ? 22 : 21; bbSCL = s ? 21 : 22;
    hatBirak(bbSDA); hatBirak(bbSCL); delay(2);
    int r1 = digitalRead(bbSDA), r2 = digitalRead(bbSCL);
    hatCek(bbSDA); delayMicroseconds(50); int sdaSclDusuk = digitalRead(bbSCL); hatBirak(bbSDA);
    hatCek(bbSCL); delayMicroseconds(50); int sclSdaDusuk = digitalRead(bbSDA); hatBirak(bbSCL);
    Serial.printf("# SDA=%d SCL=%d bosta SDA=%d SCL=%d | SDA cekilince SCL=%d | SCL cekilince SDA=%d\n",
                  bbSDA, bbSCL, r1, r2, sdaSclDusuk, sclSdaDusuk);
    // takılı kalmış cihazı kurtarmak için 9 saat darbesi
    for (int i = 0; i < 9; i++) { hatCek(bbSCL); bbBekle(); hatBirak(bbSCL); bbBekle(); }
    bbBitir();
    for (uint8_t a = 0x68; a <= 0x69; a++) {
      bbBasla();
      bool ack = bbYaz(a << 1);
      if (!ack) { bbBitir(); Serial.printf("#   0x%02X: NACK\n", a); continue; }
      bbYaz(0x75);
      bbBasla();
      bbYaz((a << 1) | 1);
      uint8_t who = bbOku(false);
      bbBitir();
      Serial.printf("#   0x%02X: ACK, WHO_AM_I=0x%02X\n", a, who);
    }
  }
  hatBirak(21); hatBirak(22);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
}

// Bir hattı <sn> saniye aşağıda tut (multimetreyle ölçüm için)
void hatTut(int pin, int sn) {
  Wire.end();
  int diger = (pin == 21) ? 22 : 21;
  pinMode(diger, INPUT);
  hatCek(pin);
  for (int i = 0; i < sn; i++) {
    Serial.printf("# %d asagida, %d okunuyor=%d (%d/%d s)\n", pin, diger, digitalRead(diger), i + 1, sn);
    delay(1000);
  }
  hatBirak(pin);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
}

// Geçiş izleme: sürücü ve I2C dışındaki pinlerde 1 s'lik geçiş sayıları (enkoder kablosu nereye gidiyor?)
void gecisIzle(int sn) {
  static const int P[] = {2, 5, 12, 13, 15, 18, 19, 23, 25, 26, 32, 33, 34, 35, 36, 39};
  const int n = sizeof(P) / sizeof(P[0]);
  for (int i = 0; i < n; i++) if (P[i] < 34) pinMode(P[i], INPUT_PULLUP); else pinMode(P[i], INPUT);
  detachInterrupt(SOL_A); detachInterrupt(SOL_B); detachInterrupt(SAG_A); detachInterrupt(SAG_B);
  int son[40]; uint32_t say[40];
  for (int i = 0; i < n; i++) son[P[i]] = digitalRead(P[i]);
  for (int t = 0; t < sn; t++) {
    for (int i = 0; i < n; i++) say[P[i]] = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 1000) {
      for (int i = 0; i < n; i++) { int v = digitalRead(P[i]); if (v != son[P[i]]) { say[P[i]]++; son[P[i]] = v; } }
    }
    Serial.printf("w t=%d seviye 32=%d 33=%d 25=%d 26=%d | gecis:", t + 1, son[32], son[33], son[25], son[26]);
    for (int i = 0; i < n; i++) if (say[P[i]]) Serial.printf(" %d:%lu", P[i], (unsigned long)say[P[i]]);
    Serial.println();
  }
  attachInterrupt(SOL_A, isrSol, CHANGE); attachInterrupt(SOL_B, isrSol, CHANGE);
  attachInterrupt(SAG_A, isrSag, CHANGE); attachInterrupt(SAG_B, isrSag, CHANGE);
}

void setup() {
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, LOW);
  pwmKur(SOL_RPWM, 0); pwmKur(SOL_LPWM, 1);
  pwmKur(SAG_RPWM, 2); pwmKur(SAG_LPWM, 3);
  dur();

  Serial.begin(115200);
  delay(200);

  pinMode(SOL_A, INPUT_PULLUP); pinMode(SOL_B, INPUT_PULLUP);
  pinMode(SAG_A, INPUT_PULLUP); pinMode(SAG_B, INPUT_PULLUP);
  durumSol = (digitalRead(SOL_A) << 1) | digitalRead(SOL_B);
  durumSag = (digitalRead(SAG_A) << 1) | digitalRead(SAG_B);
  attachInterrupt(SOL_A, isrSol, CHANGE); attachInterrupt(SOL_B, isrSol, CHANGE);
  attachInterrupt(SAG_A, isrSag, CHANGE); attachInterrupt(SAG_B, isrSag, CHANGE);

  pinMode(PIN_SARJ, INPUT); pinMode(PIN_IR_SOL, INPUT); pinMode(PIN_IR_SAG, INPUT);
  analogSetPinAttenuation(PIN_PIL, ADC_11db);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  bool uyandi = mpuYaz(0x6B, 0x00);  // uykudan çıkar
  mpuYaz(0x1B, 0x00);                // jiro ±250 °/s
  mpuYaz(0x1C, 0x00);                // ivme ±2 g
  mpuYaz(0x1A, 0x03);                // DLPF ~44 Hz
  Serial.printf("DONANIM TESTI HAZIR. MPU WHO_AM_I=0x%02X (%s)\n", mpuKimlik(), uyandi ? "yanit var" : "YANIT YOK");
  Serial.println("Komutlar: d, p, m <sol%> <sag%> <ms>, s, z");
}

bool akis = false;
uint32_t sonAkis = 0;

void loop() {
  if (motorAcik && (int32_t)(millis() - durmaZamani) >= 0) {
    dur();
    Serial.println("# sure doldu, motorlar durdu");
    durumYaz();
    Serial.println("# hazir");
  }
  if (akis && millis() - sonAkis >= 200) {
    sonAkis = millis();
    durumYaz();
  }
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (c.length() == 0) return;
  char k = c.charAt(0);
  int a = 0, b = 0, ms = 0;
  sscanf(c.c_str() + 1, "%d %d %d", &a, &b, &ms);
  if (k == 'd') durumYaz();
  else if (k == 'i') i2cTara();
  else if (k == 'g') seviye();
  else if (k == 'b') yazilimI2C();
  else if (k == 'w') gecisIzle(constrain(a, 1, 120));
  else if (k == 'h') hatTut(a == 22 ? 22 : 21, constrain(b, 1, 60));
  else if (k == 'p') { akis = !akis; Serial.printf("# akis %s\n", akis ? "acik" : "kapali"); }
  else if (k == 's') { dur(); Serial.println("# durdu"); }
  else if (k == 'z') { noInterrupts(); sayacSol = sayacSag = 0; interrupts(); Serial.println("# sayaclar sifir"); }
  else if (k == 'm') {
    ms = constrain(ms, 50, 3000);
    digitalWrite(PIN_EN, HIGH);
    motorYaz(SOL_RPWM, 0, SOL_LPWM, 1, SOL_TERS ? -a : a);
    motorYaz(SAG_RPWM, 2, SAG_LPWM, 3, SAG_TERS ? -b : b);
    motorAcik = true;
    durmaZamani = millis() + ms;
    Serial.printf("# motor sol=%d%% sag=%d%% %d ms\n", constrain(a, -DOLULUK_SINIR, DOLULUK_SINIR),
                  constrain(b, -DOLULUK_SINIR, DOLULUK_SINIR), ms);
    return;  // '# hazir' süre dolunca yazılır
  }
  Serial.println("# hazir");
}
