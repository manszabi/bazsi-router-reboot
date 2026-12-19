# 🔄 Bazsi Router Reboot

ESP32-C3 alapú automatikus router-újraindító. Percenként megnézi, van-e
internet, és ha a hiba a routerben van, relével áramtalanítja a routert –
egyre ritkábban, ha az újraindítás nem segít.

## Dokumentáció

| | Miről szól |
|---|---|
| **[ATTEKINTES.md](ATTEKINTES.md)** | egyoldalas összefoglaló: bekötés, első beállítás, működés, napló |
| **[MUKODES.md](MUKODES.md)** | a teljes leírás: minden időzítés és döntés, hardver (17.), telepítés (18.), biztonság (19.), időzítések (20.), folyamatábrák (21.) |
| [STABILITAS.md](STABILITAS.md) | javítások, fennmaradó kockázatok, hardveres próbák |
| [test/README.md](test/README.md) | a host tesztkészlet |

## Gyors kezdés

1. Hardver és bekötés: [MUKODES.md 17. fejezet](MUKODES.md#17-hardver-és-bekötés).
2. Fordítás és feltöltés (Arduino IDE, a pontos
   könyvtárverziókkal): [MUKODES.md 18. fejezet](MUKODES.md#18-telepítés).
3. Első indításkor csatlakozz az **`ESP-ESP32-C3-XXXX`** hálózathoz a
   **`Bazsi-Setup-32`** jelszóval. A [http://192.168.4.1/](http://192.168.4.1/)
   oldalon add meg az otthoni Wi-Fi adatait.
4. Normál üzemben az állapot a böngészőből is látszik:
   `http://<az eszköz IP-je>/` (csak olvasható, csak a helyi hálózatról). Ha a
   beállító oldalon bekapcsolod, Wi-Fi-kiesés alatt az eszköz saját hálózatán, a
   `192.168.4.1` címen is.

## Beállítás USB és soros monitor nélkül

Az AP-jelszó újraindítás és Wi-Fi-reset után is ugyanaz. A frissítés után
a telefonon felejtesd el a régi hálózatot, ha még a régi jelszóval próbálkozik.
Öt perc tétlenség után a beállító portál elalszik, a D1 reset gombbal ébreszthető.
A D0 Wi-Fi-reset gomb **törli a mentett Wi-Fi-adatokat**. Csak működés közben nyomd meg.

**A gyári jelszó nyilvános.** Aki a beállító AP-hoz csatlakozik, átírhatja a
beállításokat. Éles használatra állíts be saját fix jelszót. Hozz létre egy
`ap_local.h` fájlt az `ap_config.h` mellett, és a példát írd át fordítás előtt.

```cpp
#define BAZSI_AP_PASSWORD "Ide-sajat-jelszo-kerul"
```

A jelszó 8–63 nyomtatható ASCII karakterből állhat. A Git kihagyja az
`ap_local.h` fájlt. Őrizd meg későbbi fordításokhoz is. A kieséskor választható
állapotoldal ugyanezt a jelszót használja, ott csak olvasni lehet.

## Tesztek

```bash
cd test && make test
```

## Licenc

MIT License – lásd a [LICENSE](LICENSE) fájlt.
