# Stabilitási felülvizsgálat

A kiinduló verzió a [3017693](https://github.com/manszabi/bazsi-router-reboot/commit/30176938e673c74a06a516c3f0dd64feb9fc8381) commit. A célhardver a Seeed Studio XIAO ESP32-C3, 4 MB flashsel és a projekt saját partíciós táblájával.

## Javított hibák

| Prioritás | Korábbi viselkedés | Javítás és ellenőrzés |
|---|---|---|
| Magas | Mentéskor az írásra megnyitott fájl azonnal kiürült. Ha a következő mező már nem fért el, a régi beállítás is elveszhetett. | A [configstore.cpp](configstore.cpp) ellenőrzi az átmeneti fájlokat, majd átnevezésekkel cseréli az aktívakat. A `/ssid.ready` jelzi, hogy áramkimaradás után a cseréket be kell fejezni. A RAM csak siker után frissül. Az `FS14` a megtelt tárhelyet, az `FS15` mind a hét átnevezés megszakítását modellezi. |
| Magas | A portál akkor is elindította az ötperces órát, amikor nem jött létre a hozzáférési pont. Így a készülék elaludhatott, mielőtt elérhetővé vált volna. | A [portál](webportal.cpp) ellenőrzi a rádió módváltását és a `softAP()` eredményét. A [főprogram](bazsi_router_reboot.ino) hiba esetén tíz másodpercenként újra próbálkozik. A sikeres indulástól öt perc áll rendelkezésre. Lásd `APP5`. |
| Magas | Statikus IP-nél egy újraindítás után a pingre nem válaszoló router akkor is AP módba küldhette az ESP-t, amikor már működött az internet. | A `runResetState()` figyelembe veszi a sikeres internetpróbát a korai visszatérés és a teljes kivárás után is. Lásd `GW4`. |
| Magas | A HTTP-próba minden bájtnál újrakezdte a várakozást. Egy megszakadt, de a várt szöveggel kezdődő válasz is sikeres lehetett. | A [netprobe.cpp](netprobe.cpp) a teljes választestre 1,5 másodpercet ad, ellenőrzi a jelzett méretet, a darabok végét és a beágyazott nullát. A keretezésre is van korlát. Lásd `CH6`. |
| Közepes | A mentés eltávolította a Wi-Fi-jelszó szélső szóközeit, a fájlból olvasás megőrizte őket. | A jelszó pontosan a megadott formában jut a rádióhoz. Lásd `P12`, `PW1`, `AP7`. |
| Közepes | A 255 egyszerre jelentette a telített resetszámlálót és az üres RTC-állapotot. Hosszú kiesés közben egy ESP-újraindítás elveszthette a négyórás várakozást. | Az RTC-ben a jelző 16 bites, az üres állapot 65535. Lásd `CARRY255`. |
| Közepes | A lefedettségmérés elnyelte a teszthibákat. A fuzz futás a naplófeldolgozó parancs kilépési kódját látta. | A [Makefile](test/Makefile) a futtatott program hibáját továbbítja. Az UBSan az első hibánál leáll. A veremellenőrzés üres munkakönyvtárból is indul. |

## Helyszíni hozzáférés

A [fix AP-jelszó](README.md#beállítás-usb-és-soros-monitor-nélkül) mindkét AP-módhoz tartozik, és azonos firmware mellett minden eszközön azonos. A hálózat neve továbbra is eszközfüggő. A beállító portálon a csatlakozott kliens módosíthatja a konfigurációt. A kieséskor választható AP csak állapotot mutat. A korábbi `/appass.txt` fájl érintetlen marad. A firmware cseréjéhez továbbra is helyi feltöltés kell, OTA nincs.

## Más projektekből átvett elvek

- A [WiFiManager](https://github.com/tzapu/WiFiManager#password-protect-the-configuration-access-point) külön kezeli az AP nevét, jelszavát és a portál időkorlátját. Itt a jelszó ellenőrzése már fordításkor megtörténik.
- Az [ESPHome Wi-Fi komponense](https://github.com/esphome/esphome/blob/dev/esphome/components/wifi/wifi_component.cpp) időben elválasztja a sikertelen AP-indításokat. A tíz másodperces újrapróbálkozás a projekt saját értéke, a gombok kezelése közben is fut.
- A [LittleFS](https://github.com/littlefs-project/littlefs#other-notes) egy átnevezést atomikusan hajt végre. Több fájl cseréjét a firmware külön jelzővel folytatja. A megoldás a fájlrendszer épségét feltételezi.

## Fennmaradó kockázatok és fejlesztési sorrend

1. **Elveszett beállítások csatolási hibánál.** A `LittleFS.begin(true)` egyes hibáknál formázhat. Az új mentési folyamat ezt nem védi ki. A következő hardveres próbán külön kell kezelni a gyárilag üres és a korábban használt partíciót. A későbbi változat csak igazoltan üres tárhelyen vagy külön fizikai jóváhagyás után formázzon.
2. **Hosszú leállás felügyelet nélkül.** A jelenlegi szabály szerint 48 óra Wi-Fi-kiesés után beállító mód, majd öt perc tétlenség után gombos ébresztésű alvás következik. A később helyreálló Wi-Fi önmagában nem ébreszt. Távoli telephelyhez érdemes külön, időzített újrapróbálkozást adni, a relé várakozási idejének megőrzésével. Ez üzemeltetési döntés, ezért a mostani működés változatlan.
3. **Bizonytalan hitelesítési hiba.** Mentés után a 15-ös és 204-es bontási ok gyenge rádiókapcsolatnál is előfordulhat. A jelenlegi program ilyenkor törölheti az új beállítást. Következő lépésként az utolsó igazoltan működő konfiguráció külön megőrzése javasolt.
4. **Hálózati korlátok.** A `HTTPClient::GET()` kapcsolódási és fejlécvárakozása külön időkerettel fut. A törzs korlátja erre nem vonatkozik. A darabolt válasz utólagos fejlécmezőit a szűk próbafeldolgozó nem kezeli. Tiltott ICMP és tartós WAN-hiba együtt továbbra is félreérthető. Ha a router szűri a pinget, DHCP ajánlott.
5. **Fordítás megismételhetősége.** Az Arduino CLI és a CI-ben rögzített verziók adják az ellenőrzött utat. A dokumentált PlatformIO-példát külön, verzióhoz kötött környezetben érdemes CI-ba emelni, mielőtt éles telepítés alapja lesz.

## Ellenőrzési eredmények

- A kiinduló verzió mindkét szimulált IDF-ágon 2424 ellenőrzést teljesített. A javított verzió IDF 5 és 6 mellett is 413 forgatókönyvet és 2472 sikeres ellenőrzést adott. Az IDF 6-os ASan és UBSan futás is végigment.
- A gcov által mért sorlefedettség 2185 / 2199, azaz 99,36%. A lint, a szigorú fordítói ellenőrzés és a veremteszt sikerült. A legnagyobb vizsgált függvénykeret a hoston 880 bájt. A könyvtárak forrásával 81 ellenőrzés egyezett.
- Az öt libFuzzer célpont a végső változaton célpontonként öt másodperces időkerettel, hiba nélkül futott. Egy mesterségesen hibával kilépő tesztprogram külön ellenőrzésénél a `make fuzz` hibát jelzett.
- A XIAO ESP32-C3 Arduino core 4.0.0-val lefordult az alapértelmezett és a helyi AP-jelszóval is. Az alkalmazás ellenőrzőösszege és partíciós táblája érvényes. Alapbeállítással a program 1 227 297 bájt, a globális adatok 40 836 bájtot foglalnak. Ezek fordítási adatok, a futás közbeni memóriaigényt hardveren kell mérni.
- A rádiót, a relét és a tényleges flashen végzett árammegszakítást a hostteszt nem igazolja. A következő lista hardveres próbákhoz készült.

## Hardveres átvételi próba

Az első méréseket a router helyett kisfeszültségű próbaterheléssel végezd. Az ESP tápja maradjon meg a relé átkapcsolásakor is.

| Próba | Elfogadási feltétel |
|---|---|
| Bekapcsolás USB-adatkapcsolat nélkül, üres konfigurációval, majd régi AP-jelszófájllal | Mindkét esetben ugyanazzal a fix jelszóval elérhető a `http://192.168.4.1/`. A relé nem szakítja meg a tápot. |
| Mentés, újraindítás, áramkimaradás mentés közben egy külön tesztpéldányon | A régi vagy az új teljes beállítás töltődik be. Sikertelen helyreállításnál hibajelzés látható, részleges adatokkal nem indul router-reset. |
| Szünetmentes helyi hálózat, megszakított WAN, pingelő átjáró | Az első beavatkozás legkorábban 15 perc után történik. A táp 90 másodperc után visszatér. |
| Statikus IP, szűrt átjáróping, visszatérő internet | A figyelés folytatódik, a beállító AP nem indul el. |
| ESP-reset a reléimpulzus alatt és hidegindítás | A relé nyugalmi állapotban visszaadja a tápot. Ellenőrizd az NC bekötést és a D10 lehúzását. |
| Legalább 72 óra folyamatos üzem, többszöri hálózatvesztéssel és nyitott állapotoldallal | Nincs váratlan watchdog-újraindulás, tartós memóriacsökkenés vagy indokolatlan reléimpulzus. Külön próbán ellenőrizd a 48 órás kiesés utáni alvást és a gombos ébresztést. |
