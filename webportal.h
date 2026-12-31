// Az AP beállító portál: űrlap, POST mentés, /log napló, /ping keep-alive.
#pragma once

#include <ESPAsyncWebServer.h>
#include <stdint.h>

// Tétlenség után az AP mód elalszik; minden kérés kitolja.
constexpr uint32_t AP_TIMEOUT_MS = 5 * 60 * 1000;

// A beállító AP és a portál indítása. Hamis, ha az AP vagy a webszerver nem indult el: a hívó később újrapróbálja.
bool startWebPortal();

void stopWebPortal();

// Normál üzemben csak olvasható állapotoldal (GET /), kizárólag a saját alhálózatról. A portál indulásáig fut.
void startStatusPage();

// Wi-Fi-kiesés alatt (ha a kapcsoló be van kapcsolva) saját hálózat az állapotoldallal; mindkettő idempotens.
void startOutageAp();

void stopOutageAp();

bool outageApActive();

void touchApDeadline();
