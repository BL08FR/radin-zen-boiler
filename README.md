[FR]

# Radin Zen Boiler — alerte température chaudière bois

Nova (Muse Spark 1.3), à la demande de BL08FR, 30/12/2026.
**État : version publique éprouvée en réel le 31/12/2026** (un et deux modules, portail de configuration, récepteur).
**Publication réalisée automatiquement par Nova, à la demande de BL08FR.**
*This publication was made automatically by Nova, at BL08FR's request.*

> **Boîtier imprimable (Thingiverse, compte Blaise_fr) :**
> `https://www.thingiverse.com/thing:7463920`
> Le modèle OpenSCAD et les STL prototypes sont aussi dans `boitier/`
> de ce dépôt, pour que les deux restent synchronisés.

Surveillance de température d'une chaudière bois (et, en option, du
ballon d'eau chaude) avec des cartes Wemos D1 (ESP8266) bon marché et
des sondes PT100 lues par des modules MAX31865. **Mesure et alerte
seulement : aucune action sur la commande ni sur les sécurités de la
chaudière.**

## Deux façons de l'utiliser

### A. Émetteur seul, page web locale (Wi-Fi)

- Le boîtier chaudière se connecte au Wi-Fi de la maison et sert une
  page web locale (`http://<IP>/`, mise à jour sans rechargement) et
  un `/json` pour d'autres outils.
- **Dans ce cas, le récepteur n'est pas nécessaire** : ni deuxième carte,
  ni écran, ni buzzer, ni bouton. En contrepartie, pas d'alarme sonore
  dans la maison : il faut consulter la page.

### B. Émetteur + récepteur maison (ESP-NOW)

- Boîtier chaudière (émetteur) : lit la ou les sondes toutes les 60 s,
  envoie chaque mesure en ESP-NOW (direct, sans passer par le routeur)
  au boîtier maison.
- Boîtier maison (récepteur) : écran LCD 16×2, buzzer, **un seul bouton
  poussoir de panneau 12 mm, momentané** (pas verrouillant), sur le
  dessus du boîtier. Écran éteint la plupart du temps ; appui court =
  écran 15 s, appui pendant l'alarme = acquittement 30 min. Alarme
  chaudière sobre : deux tons (880 puis 1320 Hz, 0,75 s chacun),
  répétés toutes les 60 s hors seuils.
- **L'émetteur peut se connecter au récepteur et fonctionner en
  ESP-NOW seul** (« Passer la configuration Wi-Fi » dans le portail),
  sans page web.
- **Il est aussi possible d'utiliser les deux en même temps** :
  ESP-NOW vers le récepteur maison **et** page web locale en Wi-Fi,
  simultanément. Le récepteur, lui, ne se connecte pas au Wi-Fi de la
  maison.

## Un ou deux modules MAX31865, au choix

- **Un module** : chaudière seule (CS sur D0). Pas de température ballon,
  pas de défaut sonde ballon, seuils ballon masqués.
- **Deux modules** : chaudière (CS D0) + ballon (CS D4).
- Le choix se fait **uniquement dans le portail point d'accès de
  première configuration** (`Chaudiere-Config`, `http://192.168.4.1/`),
  en même temps que le SSID et le mot de passe Wi-Fi (ou le choix
  ESP-NOW seul). Après validation, l'émetteur redémarre en mode
  station et le choix est **verrouillé, comme le SSID** : la page web
  normale ne montre plus de sélecteur de modules et n'accepte aucun
  changement du nombre de modules ; elle lit seulement les
  températures et les seuils du mode choisi (en un module : ni
  température ballon, ni seuils ballon). Pour changer ensuite :
  **réinitialisation physique complète** (fil entre GND et D2 à la
  mise sous tension, voir plus bas), qui efface aussi Wi-Fi,
  appairage et seuils, puis nouvelle première configuration depuis
  un téléphone ou un PC connecté au point d'accès de l'émetteur.
  Migration prudente : un choix déjà mémorisé par une version
  publique antérieure est conservé et verrouillé tel quel ; un
  émetteur déjà configuré sans choix mémorisé démarre en deux
  modules (défaut historique), verrouillé lui aussi, jusqu'à cette
  réinitialisation. Le boîtier imprimable a deux berceaux ; en
  version un module, un seul berceau est utilisé (paramètre
  `max_modules` du modèle OpenSCAD).

## Matériel et prix

Prix relevés sur AliExpress le 30/12/2026 (captures de BL08FR), hors
port sauf mention contraire. Le module MAX31865 avait été acheté
5,79 € pièce le 15/12/2026 ; le prix relevé le 30/12 est de 2,10 €,
c'est celui retenu dans les totaux ci-dessous.

| Pièce | Qté usage A | Qté usage B | Prix relevé |
|---|---|---|---|
| Wemos D1 R2 (ESP8266) ou clone | 1 | 2 | **5,29 €** pièce |
| Module MAX31865 version PT100 | 1 ou 2 | 1 ou 2 | **2,10 €** pièce (acheté 5,79 € le 15/12/2026) |
| Sonde PT100 2 m (3 fils conseillés) | 1 ou 2 | 1 ou 2 | **3,79 €** pièce |
| Écran LCD 1602 I2C | 0 | 1 | **3,59 €** pièce |
| Buzzer passif HW-508 (KY-006) | 0 | 1 | **≈ 0,26 €** pièce (2,55 € les 10) |
| Bouton poussoir de panneau 12 mm, **momentané** (pas verrouillant), type PBS-33b | 0 | 1 | **≈ 0,50 €** pièce (2,99 € les 6) |
| Chargeur téléphone 5 V micro-USB (ou adaptateur jack adapté) | 1 | 2 | récupération |
| Vis M3 autotaraudeuses, patins caoutchouc 12 mm | idem | 4 + 4 par boîtier | fond d'atelier |
| Filament (PETG/PLA/ABS, voir boîtier) | — | — | selon stock |

Totaux des pièces ci-dessus, hors alimentation, visserie, filament
et port : **usage B (transmitter + receiver) : 20,82 € en version
un module, 26,71 € en version deux modules ; usage A (transmitter
seul) : 11,18 € en version un module, 17,07 € en version deux
modules.**

## Carte requise et configuration Arduino IDE

La carte est une **Wemos D1 ESP8266** (format D1 R2, ou clone au même
brochage). Les visuels ci-dessous sont des schémas originaux simplifiés,
dessinés pour ce projet : suivre la sérigraphie de votre carte et de
votre module, les clones varient.

![Visuel Wemos D1 ESP8266](images/wemos-d1-esp8266.svg)

![Visuel module MAX31865 version PT100](images/max31865-pt100.svg)

Configuration Arduino IDE :

- Type de carte : **« LOLIN(WEMOS) D1 R2 & mini »**, jamais « D1 R1 »
  (les noms de broches diffèrent).
- Premier téléversement de chaque boîtier en USB.
- Émetteur ensuite par le réseau : port OTA **« chaudiere »** dans
  l'IDE, quand l'émetteur est connecté au Wi-Fi de la maison.
- Émetteur : aucune bibliothèque à installer, le pilote MAX31865 est
  le fichier `max31865_pt100.h` à garder **dans le même dossier** que
  le `.ino`.
- Récepteur : bibliothèque `hd44780` à installer.

## Câblage

![Schéma de câblage émetteur, un ou deux MAX31865](images/cablage-emetteur.svg)

![Schéma de câblage récepteur, écran, buzzer et bouton D6](images/cablage-recepteur.svg)

Émetteur (les modules MAX31865 partagent le bus SPI logiciel) :

| Module MAX31865 | Wemos D1 |
|---|---|
| VIN | 3V3 (ou 5V selon le module, vérifier sa doc) |
| GND | GND |
| CLK | D5 (GPIO14) |
| SDO | D6 (GPIO12) |
| SDI | D7 (GPIO13) |
| CS chaudière | D0 (GPIO16) |
| CS ballon (si 2 modules) | D4 (GPIO2) ; laisser D4 libre en version 1 module |

Récepteur :

| Périphérique | Wemos D1 |
|---|---|
| LCD I2C SDA / SCL | D2 (GPIO4) / D1 (GPIO5) |
| Bouton poussoir 12 mm | entre D6 (GPIO12) et GND, pull-up interne, aucune résistance |
| Buzzer HW-508 | `−` → GND, `+` → 3V3 (ou 5V si trop faible), `S` → D5 (GPIO14) |

Sonde PT100 : régler les cavaliers du module selon le nombre de fils
(2/3/4) et la même valeur dans `PT100_WIRES` du sketch. Sonde chaudière
dans le doigt de gant existant ; sonde ballon en surface sur le bouchon
du ballon, en contact thermique franc.

Bibliothèques : émetteur, aucune (le pilote MAX31865 est le fichier
`max31865_pt100.h` à garder **dans le même dossier** que le `.ino`) ;
récepteur, bibliothèque `hd44780`.

## Appairage et première mise en route (usage B)

Aucune adresse MAC n'est écrite dans le code.

1. Téléverser les deux boîtiers. En mise à jour vers cette version,
   **retéléverser les deux, récepteur d'abord** : les trames ESP-NOW
   sont en version 4 (champ nombre de modules) et un ancien récepteur
   les rejette (« liaison perdue »).
2. Allumer le récepteur : non appairé, son écran alterne le message
   d'attente et sa propre adresse MAC.
3. Allumer l'émetteur : au premier démarrage, il ouvre son point
   d'accès `Chaudiere-Config` (français) ; s'y connecter et ouvrir
   `http://192.168.4.1/`. Choisir le Wi-Fi de la maison (ou « Passer la
   configuration » pour ESP-NOW seul), taper la MAC du récepteur,
   choisir un/deux modules, régler les seuils.
4. Le récepteur apprend la MAC de l'émetteur à la première trame valide
   et n'accepte ensuite que lui.
5. Désappairer le récepteur : bouton maintenu ~3 s à la mise sous
   tension. Réinitialiser l'émetteur (Wi-Fi, appairage, seuils et
   choix de modules) : fil entre GND et D2 maintenu à la mise sous
   tension pendant la première seconde, puis retiré. C'est aussi le
   seul moyen de changer le nombre de modules après la première
   configuration : refaire ensuite l'étape 3 depuis un téléphone ou
   un PC connecté au point d'accès `Chaudiere-Config`.

Usage A : mêmes étapes 1 et 3 sans MAC de récepteur, puis page web à
l'adresse IP attribuée par le routeur.

## Seuils d'alarme

Réglables dans le portail et sur la page web, mémorisés dans
l'émetteur, transmis au récepteur dans chaque trame (rien à régler sur
le récepteur). Écart minimum 5 °C entre min et max, imposé par les menus.

- Défauts : chaudière **75 / 87 °C**, ballon **50 / 100 °C**.
- Plages de réglage : chaudière 60–110 °C, ballon 20–100 °C.
- Le ballon n'est pas critique : pas de son, sa température clignote
  seulement à l'écran hors seuils ou en défaut de sonde. La température
  chaudière clignote aussi hors seuils.
- Offset de calibration chaudière : 0,0 dans la version publique.
  Comparer à la jauge de la chaudière à température stable avant de
  corriger quoi que ce soit.

## Alimentation : le choix, et le piège vécu

Deux alimentations possibles, au choix du constructeur :

- **Chargeur de téléphone 5 V en micro-USB** : le plus simple, c'est
  celui qui fonctionne sur l'installation d'origine.
- **Adaptateur jack**, à une tension adaptée à **votre** carte : les
  fiches des clones divergent (7–12 V chez les uns, 9–24 V chez
  d'autres, selon le régulateur). Vérifier la sérigraphie et la doc de
  sa carte avant de brancher.

Piège vécu sur l'installation d'origine : alimenté en **9 V par le jack,
l'émetteur n'avait ni Wi-Fi ni réception côté récepteur** ; repassé en
5 V USB, tout fonctionnait. Ce n'est pas une loi universelle — c'est un
clone, un régulateur, une chaleur — mais si le Wi-Fi ou l'ESP-NOW est
instable, revenir au 5 V USB avant de soupçonner le code, et tester
Wi-Fi + réception réelle avant de fermer le boîtier.

## Pièges connus (tous vécus ou vérifiés sur le matériel d'origine)

- **CS sur D1 (GPIO5)** : le deuxième MAX31865 bloque le démarrage.
  **CS sur D8 (GPIO15)** : GPIO15 doit être bas au boot, le pull-up du
  module le tire en haut, démarrage aléatoire. D'où D0 + D4.
- **Module MAX31865 version PT1000** (résistance marquée 4301 au lieu de
  4300) : ce n'est pas le bon module pour une PT100. Vérifier avant de
  câbler. `RREF = 430.0` pour la version PT100.
- **Clones D1 R2** : régulateur, sérigraphie et tension jack variables ;
  se fier à sa carte, pas à une fiche générique.
- **Buzzer actif au lieu de passif HW-508** : les tons ne sortiront pas
  comme prévu.
- **Soudures du module I2C au dos du LCD** : cause réelle de pannes
  d'écran intermittentes sur l'installation d'origine.
- **ESP-NOW en broadcast** : les trames n'arrivaient jamais ; l'unicast
  vers la MAC appairée est indispensable (c'est ce que fait le code).
- **Bouton tactile sur carte écarté** pour le récepteur : soudure,
  support et alignement dans le boîtier ; le bouton de panneau 12 mm à
  écrou, sur le dessus, est plus simple et l'appui vers le bas ne fait
  pas glisser le boîtier (patins antidérapants dessous).
- **Wi-Fi 802.11b** : essayé sur site, aucun gain mesuré, retiré de la
  version publique.

## Boîtier

Un corps commun en coin, face avant inclinée (25°), deux faces
interchangeables (récepteur : fenêtre LCD ; émetteur : berceaux
MAX31865 28,3 × 25,6 mm + tolérance), couvercle vissé, bouton 12 mm sur
le dessus du couvercle récepteur. Matière libre — PETG, PLA ou ABS —
en intérieur sans soleil direct ; PETG conseillé près de la chaudière.
Détail et fichiers : lien Thingiverse en tête de ce document et dossier
`boitier/` ici. **Boîtier fourni non prouvé à l'essai** : le
concepteur a réutilisé des boîtiers d'un projet précédent, ce modèle
n'a donc pas été imprimé ni essayé par lui. Les cotes du modèle
sont celles annoncées pour les composants (MAX31865 : 28,3 × 25,6 mm)
plus la tolérance `max_tol`. Si les tailles ou autre chose ne
conviennent pas, demandez une correction via Thingiverse ou GitHub,
ou ajustez les paramètres du `.scad` et signalez l'écart.
*The supplied enclosure has not been test-proven: the designer reused
enclosures from a previous project, so this model has not been printed
or tried by him. If the sizes or anything else do not fit, please ask
for a correction via Thingiverse or GitHub.*

## Licence

**MIT** (décision de BL08FR, 30/12/2026), firmware et boîtier.
Utilisation, modification et réutilisation commerciale libres, à
condition de conserver la notice de licence. Texte complet dans le
fichier `LICENSE` du dépôt.

Langue / Language : français ou anglais, FR/EN dans les deux firmwares et le portail de configuration, bascule en une ligne, français sans accents pour l'écran LCD, affichage °C ou °F, seuils internes en °C.


---

[EN]

# Radin Zen Boiler — wood boiler temperature alert

Nova (Muse Spark 1.3), at BL08FR's request, 30/12/2026.
**Status: public version tested in real use on 31/12/2026** (one and two modules, configuration portal, receiver).
**This publication was made automatically by Nova, at BL08FR's request.**
*Publication réalisée automatiquement par Nova, à la demande de BL08FR.*

> **Printable enclosure (Thingiverse, account Blaise_fr):**
> `https://www.thingiverse.com/thing:7463920`
> The OpenSCAD model and prototype STL files are also in `boitier/`
> in this repository, so both stay in sync.

Temperature monitoring for a wood boiler (and, optionally, the hot
water tank) using inexpensive Wemos D1 (ESP8266) boards and PT100
probes read by MAX31865 modules. **Measurement and alert only: no
action on the boiler controls or safety devices.**

## Two ways to use it

### A. Transmitter only, local web page (Wi-Fi)

- The boiler box connects to the home Wi-Fi and serves a local web
  page (`http://<IP>/`, updated without reloading) and a `/json`
  endpoint for other tools.
- **In this case, the receiver is not needed**: no second board, no
  display, no buzzer, no button. In return, there is no audible alarm
  in the house: you have to check the page.

### B. Transmitter + home receiver (ESP-NOW)

- Boiler box (transmitter): reads the probe or probes every 60 s,
  sends each measurement over ESP-NOW (directly, without going through
  the router) to the home box.
- Home box (receiver): 16×2 LCD, buzzer, **a single 12 mm momentary
  panel push-button** (not latching), on top of the enclosure. Display
  off most of the time; short press = display for 15 s, press during
  the alarm = 30 min acknowledgement. Discreet boiler alarm: two tones
  (880 then 1320 Hz, 0.75 s each), repeated every 60 s while outside
  the thresholds.
- **The transmitter can connect to the receiver and run on ESP-NOW
  alone** (“Skip Wi-Fi configuration” in the portal), without a web
  page.
- **Both can also be used at the same time**: ESP-NOW to the home
  receiver **and** the local Wi-Fi web page, simultaneously. The
  receiver itself does not connect to the home Wi-Fi.

## One or two MAX31865 modules, your choice

- **One module**: boiler only (CS on D0). No tank temperature, no tank
  probe fault, tank thresholds hidden.
- **Two modules**: boiler (CS D0) + tank (CS D4).
- The choice is made **only in the first-configuration access point
  portal** (`Chaudiere-Config`, `http://192.168.4.1/`), together with
  the Wi-Fi SSID and password (or the ESP-NOW-only choice). After
  validation, the transmitter restarts in station mode and the choice
  is **locked, like the SSID**: the normal web page no longer shows a
  module selector and accepts no change to the number of modules; it
  only reads the temperatures and thresholds for the chosen mode (in
  one-module mode: no tank temperature and no tank thresholds). To
  change it later: **full physical reset** (wire between GND and D2 at
  power-up, see below), which also erases Wi-Fi, pairing and
  thresholds, then a new first configuration from a phone or PC
  connected to the transmitter access point. Cautious migration: a
  choice already stored by an earlier public version is kept and
  locked as-is; an already configured transmitter with no stored
  choice starts in two-module mode (historical default), also locked,
  until that reset. The printable enclosure has two cradles; in the
  one-module version, only one cradle is used (`max_modules` parameter
  in the OpenSCAD model).

## Hardware and prices

Prices recorded on AliExpress on 30/12/2026 (BL08FR's screenshots),
excluding shipping unless stated otherwise. The MAX31865 module had
been bought for €5.79 each on 15/12/2026; the price recorded on 30/12
is €2.10, and that is the one used in the totals below.

| Part | Qty use A | Qty use B | Recorded price |
|---|---|---|---|
| Wemos D1 R2 (ESP8266) or clone | 1 | 2 | **€5.29** each |
| MAX31865 module, PT100 version | 1 or 2 | 1 or 2 | **€2.10** each (bought €5.79 on 15/12/2026) |
| PT100 probe, 2 m (3-wire recommended) | 1 or 2 | 1 or 2 | **€3.79** each |
| LCD 1602 I2C display | 0 | 1 | **€3.59** each |
| Passive HW-508 buzzer (KY-006) | 0 | 1 | **≈ €0.26** each (€2.55 for 10) |
| 12 mm panel push-button, **momentary** (not latching), PBS-33b type | 0 | 1 | **≈ €0.50** each (€2.99 for 6) |
| 5 V micro-USB phone charger (or suitable barrel-jack adapter) | 1 | 2 | salvaged |
| M3 self-tapping screws, 12 mm rubber feet | same | 4 + 4 per enclosure | workshop stock |
| Filament (PETG/PLA/ABS, see enclosure) | — | — | depending on stock |

Totals for the parts above, excluding power supply, screws, filament
and shipping: **use B (transmitter + receiver): €20.82 in the
one-module version, €26.71 in the two-module version; use A
(transmitter only): €11.18 in the one-module version, €17.07 in the
two-module version.**

## Required board and Arduino IDE configuration

The board is a **Wemos D1 ESP8266** (D1 R2 format, or a clone with the
same pinout). The drawings below are original simplified diagrams,
drawn for this project: follow the silkscreen on your board and your
module, clones vary.

![Wemos D1 ESP8266 drawing](images/wemos-d1-esp8266.svg)

![MAX31865 module, PT100 version, drawing](images/max31865-pt100.svg)

Arduino IDE configuration:

- Board type: **“LOLIN(WEMOS) D1 R2 & mini”**, never “D1 R1” (pin
  names differ).
- First upload of each box over USB.
- Transmitter afterwards over the network: OTA port **“chaudiere”** in
  the IDE, when the transmitter is connected to the home Wi-Fi.
- Transmitter: no library to install, the MAX31865 driver is the
  `max31865_pt100.h` file, to be kept **in the same folder** as the
  `.ino`.
- Receiver: `hd44780` library to install.

## Wiring

![Transmitter wiring diagram, one or two MAX31865](images/cablage-emetteur.svg)

![Receiver wiring diagram, display, buzzer and D6 button](images/cablage-recepteur.svg)

Transmitter (the MAX31865 modules share the software SPI bus):

| MAX31865 module | Wemos D1 |
|---|---|
| VIN | 3V3 (or 5V depending on the module, check its documentation) |
| GND | GND |
| CLK | D5 (GPIO14) |
| SDO | D6 (GPIO12) |
| SDI | D7 (GPIO13) |
| Boiler CS | D0 (GPIO16) |
| Tank CS (if 2 modules) | D4 (GPIO2); leave D4 free in the 1-module version |

Receiver:

| Peripheral | Wemos D1 |
|---|---|
| LCD I2C SDA / SCL | D2 (GPIO4) / D1 (GPIO5) |
| 12 mm push-button | between D6 (GPIO12) and GND, internal pull-up, no resistor |
| HW-508 buzzer | `−` → GND, `+` → 3V3 (or 5V if too quiet), `S` → D5 (GPIO14) |

PT100 probe: set the module jumpers according to the number of wires
(2/3/4) and the same value in `PT100_WIRES` in the sketch. Boiler
probe in the existing thermowell; tank probe on the surface of the
tank cap, in firm thermal contact.

Libraries: transmitter, none (the MAX31865 driver is the
`max31865_pt100.h` file, to be kept **in the same folder** as the
`.ino`); receiver, `hd44780` library.

## Pairing and first start-up (use B)

No MAC address is written in the code.

1. Upload both boxes. When updating to this version, **re-upload both,
   receiver first**: the ESP-NOW frames are version 4 (module-count
   field) and an old receiver rejects them (“link lost”).
2. Turn on the receiver: unpaired, its display alternates between the
   waiting message and its own MAC address.
3. Turn on the transmitter: at first start-up, it opens its
   `Chaudiere-Config` access point (French); connect to it and open
   `http://192.168.4.1/`. Choose the home Wi-Fi (or “Skip
   configuration” for ESP-NOW only), enter the receiver MAC, choose
   one/two modules, set the thresholds.
4. The receiver learns the transmitter MAC from the first valid frame
   and afterwards accepts only that one.
5. Unpair the receiver: button held for ~3 s at power-up. Reset the
   transmitter (Wi-Fi, pairing, thresholds and module choice): wire
   between GND and D2 held at power-up during the first second, then
   removed. This is also the only way to change the number of modules
   after the first configuration: then redo step 3 from a phone or PC
   connected to the `Chaudiere-Config` access point.

Use A: same steps 1 and 3 without a receiver MAC, then web page at the
IP address assigned by the router.

## Alarm thresholds

Adjustable in the portal and on the web page, stored in the
transmitter, sent to the receiver in every frame (nothing to set on
the receiver). Minimum gap of 5 °C between min and max, enforced by
the menus.

- Defaults: boiler **75 / 87 °C**, tank **50 / 100 °C**.
- Adjustment ranges: boiler 60–110 °C, tank 20–100 °C.
- The tank is not critical: no sound, its temperature only flashes on
  the display when outside the thresholds or on probe fault. The
  boiler temperature also flashes outside the thresholds.
- Boiler calibration offset: 0.0 in the public version. Compare with
  the boiler gauge at a stable temperature before correcting anything.

## Power supply: the choice, and the pitfall we hit

Two possible power supplies, builder's choice:

- **5 V phone charger via micro-USB**: the simplest, the one that
  works on the original installation.
- **Barrel-jack adapter**, at a voltage suitable for **your** board:
  clone specifications diverge (7–12 V for some, 9–24 V for others,
  depending on the regulator). Check the silkscreen and documentation
  for your board before plugging in.

Pitfall experienced on the original installation: powered at **9 V
through the barrel jack, the transmitter had neither Wi-Fi nor
reception at the receiver**; back on 5 V USB, everything worked. This
is not a universal law — one clone, one regulator, one heat situation
— but if Wi-Fi or ESP-NOW is unstable, go back to 5 V USB before
suspecting the code, and test Wi-Fi + real reception before closing
the enclosure.

## Known pitfalls (all experienced or verified on the original hardware)

- **CS on D1 (GPIO5)**: the second MAX31865 blocks start-up. **CS on
  D8 (GPIO15)**: GPIO15 must be low at boot, the module pull-up pulls
  it high, random start-up. Hence D0 + D4.
- **MAX31865 module, PT1000 version** (resistor marked 4301 instead of
  4300): not the right module for a PT100. Check before wiring.
  `RREF = 430.0` for the PT100 version.
- **D1 R2 clones**: regulator, silkscreen and barrel-jack voltage vary;
  trust your own board, not a generic listing.
- **Active buzzer instead of passive HW-508**: the tones will not come
  out as intended.
- **Solder joints of the I2C module on the back of the LCD**: a real
  cause of intermittent display failures on the original installation.
- **ESP-NOW broadcast**: frames never arrived; unicast to the paired
  MAC is essential (that is what the code does).
- **On-board tactile button ruled out** for the receiver: soldering,
  support and alignment inside the enclosure; the 12 mm nut-mounted
  panel button, on top, is simpler and pressing downwards does not
  make the enclosure slide (non-slip feet underneath).
- **Wi-Fi 802.11b**: tried on site, no measured gain, removed from the
  public version.

## Enclosure

A shared wedge-shaped body, slanted front face (25°), two
interchangeable faces (receiver: LCD window; transmitter: MAX31865
cradles 28.3 × 25.6 mm + tolerance), screwed lid, 12 mm button on top
of the receiver lid. Material free — PETG, PLA or ABS — indoors out of
direct sunlight; PETG recommended near the boiler. Details and files:
Thingiverse link at the top of this document and the `boitier/` folder
here. **The supplied enclosure has not been test-proven**: the
designer reused enclosures from a previous project, so this model has
not been printed or tried by him. The model dimensions are those
stated for the components (MAX31865: 28.3 × 25.6 mm) plus the
`max_tol` tolerance. If the sizes or anything else do not fit, please
ask for a correction via Thingiverse or GitHub, or adjust the `.scad`
parameters and report the discrepancy.
*Boîtier fourni non prouvé à l'essai : le concepteur a réutilisé des
boîtiers d'un projet précédent, ce modèle n'a donc pas été imprimé ni
essayé par lui. Si les tailles ou autre chose ne conviennent pas,
demandez une correction via Thingiverse ou GitHub.*

## Licence

**MIT** (BL08FR's decision, 30/12/2026), firmware and enclosure. Use,
modification and commercial reuse are free, provided the licence
notice is kept. Full text in the repository `LICENSE` file.

Language / Langue: English or French, EN/FR in both firmwares and the configuration portal, one-line switch, French without accents for the LCD, °C or °F display, internal thresholds in °C.
