// WiFi ayarları. Ev/telefon ağı bilgisi wifi_gizli.h dosyasına yazılır (git'e girmez).
// wifi_gizli.h yoksa robot yalnız kendi ağını açar.
#pragma once

// Robotun kendi ağı (her zaman açık): telefondan/bilgisayardan bağlan, http://192.168.4.1
#define AP_ADI   "DengeRobotu"
#define AP_SIFRE "denge1234"   // en az 8 karakter

#if __has_include("wifi_gizli.h")
#include "wifi_gizli.h"        // içinde: #define EV_AGI "..."  ve  #define EV_SIFRE "..."
#endif
