# ZZCPS-1 — plan mémoire (firmware XX19d-RIX, XACP v1.8)

Adresses ARM. Côté 68k : `fb = board + 0x10000`, `ARM = 0x00200000 + (adresse 68k − fb)`.
Source unique des constantes : `arm/zzc_shared.h` (inclus par le blob, le launcher et la GUI).

## Fenêtres visibles par Zorro (inchangées depuis ZZStrider 1.0)

| Zone | ARM | Offset fb | Taille | MMU Core1 | Rôle |
|---|---|---|---|---|---|
| Blob Core1 | `0x04500000` | `0x04300000` | max `0x1F0000` (A0 : 579 232 octets) | WB/WA | code + données initialisées |
| Slots partagés | `0x04700000` | `0x04500000` | 288 slots (1 152 octets), limite `0xFE0` | NC | boîte aux lettres, diagnostics |
| Staging ROM | `0x04B00000` | `0x04900000` | 64 Kio | NC | une fenêtre réutilisée pour chaque bloc |
| Anneau PCM | `0x05700000` | `0x05500000` | 512 Kio | NC | S16 LE mono ou stereo 22 050 Hz, lu par AHI |
| Buffers Picasso96 | publiés par le launcher | — | 3 × 640×480×4 | WB/WA à la demande | cibles de conversion |

## Arène privée Core1 (XACP v1.7, conservée par v1.8)

`sdk/xacp_memory_map_v1_7.h` : `XACP_ARM_LARGE_CORE1_BASE 0x30000000`, `..._END 0x3F800000`
(248 Mio), garde de 4 Mio `0x3F800000–0x3FC00000`, réserve matérielle `0x3FC00000–0x40000000`.
« The arena is not directly accessible through the Amiga Zorro window » ; « must not allocate in
the guard or reserved region ». Tout ce qui est privé a quitté la fenêtre `0x22000000–0x23000000`
de ZZStrider (plus aucun voisinage avec le pool ZZMIDI à `0x23000000`).

| Zone | ARM | Taille | Rôle | Dimensionnement |
|---|---|---|---|---|
| BSS + pile privée | `0x30000000` | 16 Mio | BSS 0,9 Mio (dont table MMU 16 Kio), pile 256 Kio | A0 : `_bss_end` 0x300DD340, pile jusqu'à 0x3011E000 |
| Tas newlib | `0x31000000` | 16 Mio | `_sbrk` | |
| Mémoire CPS-1 | `0x32000000` | 16 Mio | `BurnMalloc` (RAM 68000, RAM vidéo, tables) | Strider : 0,3 Mio |
| Fichier entrant | `0x33000000` | 8 Mio | le fichier ROM en cours de réception, identifié à la fin | plus gros fichier CPS-1 officiel : 2 Mio |
| Store ROM décodé | `0x34000000` | 32 Mio | voir ci-dessous | total catalogue max : 12,1 Mio (slammast) |
| (libre) | `0x36000000` | jusqu'à `0x3F800000` | non utilisé en A0 (image EEPROM, extensions) | |
| Garde + réserve | `0x3F800000` | 8 Mio | **non mappées** : descripteurs FAULT, toute lecture/écriture avorte | |

Store ROM (`0x34000000`), dimensionné sur l'audit des drivers FB Alpha 2012 (sets officiels,
bootlegs exclus ; tailles décodées = tailles brutes, le décodage des tuiles n'agrandit rien) :

| Région | Adresse | Réserve | Plus gros besoin du catalogue |
|---|---|---|---|
| Tuiles (+ étoiles 8 Kio) | `0x34000000` | 16 Mio | megaman 8 Mio, sfzch 8 Mio |
| Programme 68000 | `0x35000000` | 4 Mio | sfzch 2 Mio |
| Z80 | `0x35400000` | 1 Mio | QSound (A5) : fichier 128 Kio à +0, vue données Kabuki +0x20000, vue opcodes +0x28000, vue 68000 (0xF00000) +0x30000 |
| Échantillons MSM6295 | `0x35500000` | 1 Mio | 256 Kio |
| Échantillons QSound | `0x35600000` | 8 Mio (A5) | slammast 4 Mio |

## MMU (zzc_mmu.c)

* `0x045–0x046` blob WB/WA ; `0x047` partagé NC ; `0x04B` staging NC ; `0x057` PCM NC.
* `0x300–0x3F7` arène WB/WA (248 sections de 1 Mio).
* `0x3F8–0x3FF` garde et réserve : entrées FAULT (descripteur 0).
* `0xF80–0xFFF` périphériques Device ; le reste Strongly-Ordered (comme ZZStrider).
* Buffers P96 passés WB/WA à la demande, descripteur nettoyé jusqu'au PL310 avant le vidage du
  TLB (correctif A2b de ZZStrider, conservé).
* Au démarrage la MMU est coupée : `zero_bss()` et la pile travaillent déjà à `0x30000000` en accès
  non cachés, valides en DDR. La table MMU est elle-même dans la BSS de l'arène.

Contrôles : `INIT` sonde en écriture/relecture les deux bouts de chaque zone (10 adresses) et
publie l'attribut effectif (ATS1CPR/PAR) de chaque zone et de la garde (slots 275–281) ; le
rapport de sortie les affiche et compte les zones en WB/WA (attribut interne 5).

## Protocole de chargement

`INIT` → `GAME_ID` + `GAME_FP` puis `ROM_BEGIN` (choix du jeu, contrôle de l'empreinte du
catalogue, remise à zéro du store, DIP par défaut du jeu) → pour chaque fichier candidat
`FILE_BEGIN {taille, indice suggéré}`, des `FILE_CHUNK {offset, longueur}` de 64 Kio max,
`FILE_END` (Core1 calcule le CRC32 et remplit toutes les entrées vides de même taille et même
CRC ; un fichier qui ne correspond à rien est signalé, pas fatal) → `ROM_COMMIT` (toutes les
entrées remplies, vecteurs de reset plausibles) → `START`.
