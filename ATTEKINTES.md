# Röviden: hogyan működik

Egy ESP32-C3 percenként megnézi, van-e internet. Ha egy ideje nincs, egy
relével 90 másodpercre áramtalanítja a routert: 2 perc után, ha a router sem
válaszol, 15 perc után, ha csak a szolgáltató felé szakadt meg. Ha ez nem
segít, egyre ritkábban próbálja újra.

## Bekötés

| Láb | Mire |
|---|---|
| `D10` | relé – **HIGH = a router áram nélkül**; 22 kΩ lehúzó a GND felé (ajánlott: a router tápja a relé alaphelyzetben zárt, NC érintkezőjén) |
| `D1` | reset gomb (deep sleepből is ébreszt) |
| `D0` | Wi-Fi reset gomb – bekapcsolás közben ne legyen nyomva (strapping láb) |
| `D4` / `D3` | státusz LED / Wi-Fi LED |

## Első beállítás

1. Bekapcsolás után, mentett Wi-Fi nélkül, az eszköz saját hozzáférési pontot
   indít: `ESP-ESP32-C3-XXXX`.
2. A fix alapjelszó **`Bazsi-Setup-32`**. USB és soros monitor nélkül is
   csatlakozhatsz. A nyilvános alapérték [fordítás előtt módosítható](README.md#beállítás-usb-és-soros-monitor-nélkül).
3. Csatlakozz, nyisd meg a `192.168.4.1` címet, add meg a Wi-Fi nevét és
   jelszavát (8–63 karakter; statikus IP-hez az IP-t és a gateway-t is).

## Normál működés

Percenként megnézi, van-e internet: ping az `1.1.1.1`-re, ha nem válaszol, a
`8.8.8.8`-ra, és ha az sem, egy HTTP teszt (öt üzemeltető közül a soron
következő). Bármelyik siker lezárja az internetkiesést. A DNS és a Wi-Fi külön számlálót használ.

## Ha nincs internet

Minden körben a router pingjét is megnézi:

| Helyzet | Router reset |
|---|---|
| a router **sem** válaszol (vagy nincs Wi-Fi) | **2 perc** után; **22:00–05:00 között 10 perc** (éjszakai firmware-frissítés) |
| a router válaszol, az internet nem (szolgáltatói hiba) | **15 perc** után |
| a reset nem segített | a következő **30 perc → 1 óra → 2 óra → 4 óra** múlva, onnan 4 óránként |

A **reset**: 90 mp áramtalanítás, legfeljebb 10 perc várakozás a router
bootolására (korábban véget ér, ha a hálózat visszajött), majd újracsatlakozás.
Alvás ezen az ágon nincs: az eszköz végig figyel.

Ha a router pingre sosem válaszol, a szolgáltatói kiesés is 2 perc után kap
resetet; reset-hurok ebből sem lesz, mert a lépcső ritkítja.

**A router DNS-e:** ha a ping megy, 5 percenként egy névfeloldás közvetlenül a
routernél. Ha a router DNS-e 10 percig hallgat, miközben egy külső DNS
(`1.1.1.1`) válaszol, reset. Ha a külső sem válaszol, nincs reset.

## Ha nincs Wi-Fi

- 3 csatlakozási próba, köztük 30 mp.
- Ha a router hitelesítési hibát jelez → beállító mód (AP), router reset nélkül.
  WPA2-nél egy megváltozott router-jelszó rendszerint kiesésnek látszik, és a
  lépcsőn halad; az új jelszót a wifireset gombbal vagy beállító módban adhatod meg.
- Mentés utáni első indulás: nincs türelmi idő (áramszünet után van, mert a
  router is bootol). Ha a próbák után sem sikerül csatlakozni: rossz jelszónál
  a mentett Wi-Fi adatok törlődnek, elérhetetlen hálózatnál megmaradnak; mindkét
  esetben beállító mód, router reset nélkül. Onnan ugyanúgy: 5 perc után alvás,
  a reset gomb ébreszti (ébredéskor újra próbál).
- Ha így sem jön vissza: **előbb az ESP indul újra** (a router érintetlen), és
  ha az sem segít, **router reset** (22:00–05:00 között legalább 10 perc
  kiesés után). Utána egyre ritkábban: 30 perc → 1 óra →
  2 óra → 4 óránként. Közben percenként próbálkozik, alvás nincs.
- 48 óra egyfolytában Wi-Fi nélkül → beállító mód. A resetek ugyanazon a lépcsőn
  lépnek, mint az internetnél; az ESP-újraindítás csak 30 perc megszakítás nélküli
  kapcsolat után jöhet újra.
- Áramszünet vagy feszültségesés után 10 perc türelmi idő (a router lassabban
  bootol), az ESP-újraindítás ott kimarad.

## Napló

- Normál üzemben: `http://<az eszköz IP-je>/` – csak olvasható állapotoldal
  (lépcsők, resetek, utolsó 20 esemény), csak a helyi hálózatról.
- Wi-Fi-kiesés alatt: ha a beállító oldalon bekapcsolod („Wi-Fi-kiesés alatt
  saját hálózat”, alapból ki), az ESP saját hálózatot indít, és ugyanez az oldal
  a `192.168.4.1` címen érhető el.
- Soros porton: `LOG` (vagy `/log`) – a teljes eseménynapló.
- Beállító módban: a `192.168.4.1/log` oldal.
- A legfontosabb bejegyzések: `TEST FAIL` + `HTTP ERROR` (a kiesés kezdete),
  `NET DIAG` (1 = a router sem válaszolt, 2 = szolgáltatói hiba,
  3 = a router DNS-e hallgatott),
  `ROUTER RESET` (hányadik ebben a kiesésben), `WIFI RESTART` (az ESP a Wi-Fi
  miatt indult újra).

## Tovább

| Dokumentum | Miről szól |
|---|---|
| [MUKODES.md](MUKODES.md) | a teljes leírás: minden időzítés és döntés, hardver, telepítés, biztonság, folyamatábrák |
| [test/README.md](test/README.md) | a tesztkészlet |
