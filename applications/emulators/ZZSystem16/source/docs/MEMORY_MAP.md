# ZZSystem16 — plan mémoire (firmware XX19d-RIX, XACP v1.8)

Adresses ARM. Côté 68k : `fb = board + 0x10000`, `ARM = 0x00200000 + (adresse 68k − fb)`.
Source unique des constantes : `arm/zzc_shared.h` (inclus par le blob, le launcher et la GUI).
Magic `ZS16`, version du contrat `0x00160000` : un launcher ZZCPS-2 refuse le blob ZZSystem16 et inversement.

## Fenêtres visibles par Zorro (inchangées depuis ZZCPS-2 1.0)

| Zone | ARM | Offset fb | Taille | MMU Core1 | Rôle |
|---|---|---|---|---|---|
| Blob Core1 | `0x04500000` | `0x04300000` | max `0x1F0000` (environ 0,9 Mo) | WB/WA | code + données initialisées |
| Slots partagés | `0x04700000` | `0x04500000` | 302 slots (1 208 octets), limite `0xFE0` | NC | boîte aux lettres, diagnostics |
| Staging ROM | `0x04B00000` | `0x04900000` | 64 Kio | NC | une fenêtre réutilisée pour chaque bloc |
| Anneau PCM | `0x05700000` | `0x05500000` | 512 Kio | NC | S16 LE mono 22 050 Hz, lu par AHI |
| Buffers Picasso96 | publiés par le launcher | — | 3 × 640×480×4 | WB/WA à la demande | cibles de conversion |

## Arène privée Core1 (XACP v1.7, conservée par v1.8)

`0x30000000`–`0x3F800000` (248 Mio), garde de 4 Mio puis réserve matérielle, non mappées.

| Zone | ARM | Taille | Rôle |
|---|---|---|---|
| BSS + pile privée | `0x30000000` | 16 Mio | BSS environ 1 Mio (table MMU, image INDEX16 320×224 avec gardes, palette 0x2000 entrées, Cyclone, tables CZ80), pile 256 Kio |
| Tas newlib | `0x31000000` | 16 Mio | `_sbrk` (malloc des puces son FB Alpha) |
| (libre) | `0x32000000` | 16 Mio | non utilisé |
| Fichier entrant | `0x33000000` | 8 Mio | le fichier ROM en cours de réception, identifié à la fin |
| Store ROM | `0x34000000` | 32 Mio | les fichiers du set tels quels, chacun à son `base` du catalogue |
| Mémoire du driver | `0x36000000` | 128 Mio | `BurnMalloc` : ROM 68000 et Z80, tuiles et sprites décodés, tilemaps, RAM du système 16 |
| (libre) | `0x3E000000` | 24 Mio | non utilisé |
| Garde + réserve | `0x3F800000` | 8 Mio | **non mappées** : toute lecture/écriture avorte |

Golden Axe : store 2,6 Mio ; mémoire du driver mesurée par le test hôte environ 18 Mio
(Altered Beast environ 15 Mio), dont l'essentiel en tilemaps de FB Alpha.

## Chargement

Le launcher envoie chaque fichier par blocs de 64 Kio ; Core1 le reconnaît à sa taille et son
CRC32 et le range dans le store sans le décoder. Au START, le driver FB Alpha (`System16Init`)
charge ses ROM par `BurnLoadRom(dest, n, gap)` : `arm/zzs_burnlib.cpp` cherche l'entrée du
catalogue dont `fba_index` vaut `n` et la copie depuis le store avec l'écart demandé.
