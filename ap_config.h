#pragma once

// A két AP közös, fix jelszava. Saját értéket az ap_local.h-ban adj meg.
#if __has_include("ap_local.h")
#include "ap_local.h"
#endif
#ifndef BAZSI_AP_PASSWORD
#define BAZSI_AP_PASSWORD "Bazsi-Setup-32"
#endif

constexpr char AP_PASSWORD[] = BAZSI_AP_PASSWORD;

constexpr bool validApPassword() {
  if (sizeof(AP_PASSWORD) < 9 || sizeof(AP_PASSWORD) > 64) return false;
  for (unsigned i = 0; i < sizeof(AP_PASSWORD) - 1; ++i) {
    if (AP_PASSWORD[i] < 32 || AP_PASSWORD[i] > 126) return false;
  }
  return true;
}
static_assert(validApPassword(), "AP jelszo: 8-63 nyomtathato ASCII karakter szukseges");
