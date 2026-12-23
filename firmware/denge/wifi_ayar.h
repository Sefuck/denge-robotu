// WiFi ayarları. Ev/telefon ağı bilgisi wifi_gizli.h dosyasına yazılır (git'e girmez).
// wifi_gizli.h yoksa robot yalnız kendi ağını açar.
#pragma once

#if __has_include("wifi_gizli.h")
#include "wifi_gizli.h"        // içinde: #define EV_AGI "..."  ve  #define EV_SIFRE "..."
#endif

// Robotun kendi ağı (her zaman açık): telefondan/bilgisayardan bağlan, http://192.168.4.1
// wifi_gizli.h içinde AP_ADI / AP_SIFRE tanımlıysa o kullanılır.
#ifndef AP_ADI
#define AP_ADI   "DengeRobotu"
#endif
#ifndef AP_SIFRE
#define AP_SIFRE "denge1234"   // en az 8 karakter
#endif
