# Radin Zen Boiler — alerte température chaudière bois

Nova (Muse Spark 1.3), à la demande de BL08FR, 30/12/2026.
**État : version publique éprouvée en réel le 31/12/2026** (un et deux modules, portail de configuration, récepteur).
**Publication réalisée automatiquement par Nova, à la demande de BL08FR.**
*This publication was made automatically by Nova, at BL08FR's request.*

> **Boîtier imprimable (Thingiverse, compte Blaise_fr) :**
> `[LIEN THINGIVERSE À COMPLÉTER : https://www.thingiverse.com/thing:<numéro-à-créer> — compte Blaise_fr]`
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
| Wemos D1 R2 (ESP8266) ou clone | 2 | 1 | **5,29 €** pièce |
| Module MAX31865 version PT100 | 1 ou 2 | 1 ou 2 | **2,10 €** pièce (acheté 5,79 € le 15/12/2026) |
| Sonde PT100 2 m (3 fils conseillés) | 1 ou 2 | 1 ou 2 | **3,79 €** pièce |
| Écran LCD 1602 I2C | 1 | 0 | **3,59 €** pièce |
| Buzzer passif HW-508 (KY-006) | 1 | 0 | **≈ 0,26 €** pièce (2,55 € les 10) |
| Bouton poussoir de panneau 12 mm, **momentané** (pas verrouillant), type PBS-33b | 1 | 0 | **≈ 0,50 €** pièce (2,99 € les 6) |
| Chargeur téléphone 5 V micro-USB (ou adaptateur jack adapté) | 2 | 1 | récupération |
| Vis M3 autotaraudeuses, patins caoutchouc 12 mm | 4 + 4 par boîtier | idem | fond d'atelier |
| Filament (PETG/PLA/ABS, voir boîtier) | — | — | selon stock |

Totaux des pièces ci-dessus, hors alimentation, visserie, filament
et port : **usage A (transmitter + receiver) : 20,82 € en version
un module, 26,71 € en version deux modules ; usage B (transmitter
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

## Appairage et première mise en route (usage A)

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

Usage B : mêmes étapes 1 et 3 sans MAC de récepteur, puis page web à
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
