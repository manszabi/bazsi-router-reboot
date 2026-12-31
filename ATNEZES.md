# Átnézés – 2026. december 31.

- **Branch:** `claude/atnezes-2026-12-31` (a `main` 7757bf2 állapotából). PR nincs, semmi nincs beolvasztva.
- **Verzió:** a firmware-nek nincs verziószáma, így nem is változott.
- **Röviden:** a repó jó állapotban volt: a saját tesztjei, a lint és a fordítás is hibátlan. Hét olyan hibát találtam, amit a meglévő tesztek nem fedtek le. A két legfontosabb: gyenge tápnál az eszköz körbe-körbe áramtalaníthatta a routert, és egy ingadozó, de használható Wi-Fi mellett két nap után magától beállító módba ment, majd elaludt.

A változtatásokat így tudod egyben megnézni:
`https://github.com/manszabi/bazsi-router-reboot/compare/main...claude/atnezes-2026-12-31`

---

## 1. Javított hibák

A „mérve" adatok a szimulált eszközön, a régi kóddal készültek.

### Feleslegesen nyúlt a routerhez, vagy feladta a figyelést

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 1 | **Reset-kör: nagyjából négypercenként elvette a routertől az áramot, és magától nem állt helyre.** Mérve: 61 perc alatt 15 áramtalanítás. | Ha a táp a relé kapcsolásakor beesik, és az ESP feszültségesés miatt újraindul. Az RTC memória ilyenkor megmaradhat, és abban az állt, hogy „az ESP-újraindítás már megvolt, jöhet a router". | A feszültségesés ugyanolyan tiszta lap, mint az áramszünet: nullázott számlálók, 10 perc türelmi idő. A szimulációban egyetlen reset után helyreáll. |
| 2 | **Két nap után beállító módba ment, és 5 perc múlva elaludt**, pedig a leghosszabb kiesés 10 perc volt. Mérve: 48,5 óránál. | Ingadozó Wi-Fi mellett. A 48 órás határ az első kieséstől számolt, a közbeni visszatérések nem állították le. | A 48 óra megszakítás nélküli kiesést jelent; amint a Wi-Fi visszajön, nulláról indul. |
| 3 | A Wi-Fi-lépcső túl korán nullázódott. Mérve: 30 perc helyett 15 perc kapcsolat után. | Ha a „30 perc stabil kapcsolat" közben volt egy rövid kiesés vagy egy router reset. | Mindkettő elölről indítja a 30 percet. |

### Nem jött be a beállító oldal

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 4 | **A beállító hálózat látszott, de a `192.168.4.1` oldal nem töltődött be.** Csak áramtalanítás vagy a reset gomb segített. | Ha a kiesés alatti saját hálózat be van kapcsolva, nyitva van rajta az állapotoldal, és az eszköz közben beállító módba vált. A régi szerver kapcsolatai 2 percig foglalva tartják a 80-as portot, a másik szerver ezért nem tudott elindulni. | Az állapotoldal és a beállító oldal egyetlen közös szervert használ, így nincs mit újraindítani. |
| 5 | A webszerver indítási hibájáról a program nem szólt, a portált sikeresnek hitte. | Ha a szerver bármi miatt nem tud elindulni. | Kiírja a soros portra, és 10 másodpercenként újrapróbálja. |

### Hibás beállítást mentett el

| # | Mi volt a baj | Mikor jön elő | Javítás |
|---|---|---|---|
| 6 | Elmentette az 1–7 karakteres Wi-Fi-jelszót, pedig azzal sosem tud csatlakozni. Utána újraindult, és csak kb. 2 perc múlva jött vissza a beállító hálózat. | Elgépelt, túl rövid jelszónál. | Azonnali, magyarázó hibaüzenet; semmi nem íródik ki. |
| 7 | A nulla bájtot (`%00`) tartalmazó SSID, IP vagy gateway csonkolva mentődött el. | Csak kézzel összeállított kérésnél, böngészőből nem. | Hibaüzenet. |

A `/log` oldal alján álló „a napló az áramtalanítást nem éli túl" mondat sem volt igaz: a fájlba mentett rész megmarad. Kijavítottam.

---

## 2. Viselkedésváltozások – ezekre figyelj

- **Feszültségesés után** (nem csak áramszünet után) az eszköz 10 perces türelmi idővel indul, és nullázza a watchdog-, a heap- és a Wi-Fi-számlálókat.
- **Rövid jelszó nem menthető.** Jelszó nélküli hálózathoz hagyd üresen a mezőt, és jelöld be a „Nyílt hálózat"-ot. Egy régi, WEP-es hálózat 5 karakteres jelszavát sem fogadja el; ilyenhez az eszköz a javítás előtt sem csatlakozott, mert az ESP32 alapból legalább WPA2-t kér.
- **Ingadozó Wi-Fi mellett** az eszköz mostantól napokon át figyel tovább, nem áll át magától beállító módba.
- Normál üzemben a `/log` és a `/ping` továbbra sem érhető el (404), és menteni sem lehet: a közös szerver ezeket csak beállító módban nyitja meg.

## 3. Modernizálás, rendbetétel

- **Verziók:** nincs teendő. Az ESP32 core 4.0.0, az AsyncTCP 3.6.1, az ESPAsyncWebServer 3.12.1, az ESPping 1.0.5 és a GitHub Actions (`@v7`) is a legfrissebb.
- A tápellátási okú indulás felismerése egy közös függvénybe került (`powerLossReset()`); eddig két helyen, eltérő feltétellel szerepelt.
- Kilenc új tesztforgatókönyv (413 → 422). A tesztekben a 80-as port foglaltsága is modellezve van, és a `make stubcheck` a valódi könyvtárak forrásához köti ezt (81 → 89 egyeztetés).
- A POST-elemző fuzz tesztje most már nulla bájtot is ad a mezőkbe.
- A MUKODES.md, az ATTEKINTES.md és a `test/README.md` a mostani működést írja le. Néhány régi mérési adat (a naplóoldal mérete, a puffer képlete) már korábban elavult, ezeket is frissítettem.

## 4. Amit nem változtattam meg, de érdemes eldöntened

1. **Beállító módból csak gombnyomásra tér vissza.** Ha 48 órás kiesés után elalszik, akkor sem csatlakozik újra, ha a Wi-Fi később megjavul. Ha az eszköz nehezen elérhető helyen van, jobb volna, ha időnként (például óránként) felébredne és próbálkozna, ha a beállítás már egyszer bizonyítottan működött. **Ezt javaslom elsőként.**
2. **Egyetlen elutasított csatlakozás (202-es ok) azonnal beállító módba visz**, akkor is, ha a jelszó hónapokig jó volt. Néhány router újraindulás közben átmenetileg is ad ilyet. Két-három egymás utáni elutasítás biztosabb jel volna.
3. **Statikus IP-nél a reset után pingre nem válaszoló gateway is beállító módba visz**, akkor is, ha a cím addig működött. Itt is segítene, ha a program megjegyezné, hogy a beállítás már bizonyított.
4. **Minden sikeres internet-ellenőrzés nullázza a router-resetek lépcsőjét.** Ez szándékos, de ingadozó vonalnál minden hosszabb kiesés újra 2 perc után hoz resetet.
5. **A LittleFS csatolási hibánál formázhat** (`begin(true)`), és ezzel a mentett Wi-Fi is elveszhet. A STABILITAS.md is említi.
6. **Mentés utáni első próbánál a gyenge jel rossz jelszónak látszhat** (15-ös és 204-es ok), és a program törli a frissen beírt adatokat.

---

## 5. Ellenőrzés

| Mit | Eredmény |
|---|---|
| Host-tesztek, 422 forgatókönyv, 2540 ellenőrzés | rendben, IDF 5 és IDF 6 ágon is |
| Az új tesztek a régi kódon | mindegyik javított hibánál elbuknak |
| A javítások visszarontása egyenként (23 változat) | mindet elkapja legalább egy teszt |
| ASan/UBSan, lint, fordítói figyelmeztetések, verem | hibátlan |
| Sorlefedettség | 99,37% (a küszöb 98,8%) |
| Fuzz, 5 célpont, 20-20 mp | nincs találat |
| Valódi fordítás XIAO ESP32-C3-ra (core 4.0.0) | 0 figyelmeztetés; 1 227 431 bájt (+134), 40 788 bájt globális memória (−48) |
| A webszerver és a hálózati réteg feltételezett viselkedése | a valódi AsyncTCP, ESPAsyncWebServer és lwIP forrásában megnézve |

**Amit nem tudtam kipróbálni:** valódi eszközt, routert és relét. Az 1. pont hibájánál azt sem tudom, hogy a te tápoddal előfordul-e; ha a naplóban `BOOT` sor áll 9-es vagy 14-es paraméterrel (feszültségesés), akkor igen.
