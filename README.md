# KFS_1 — Grub, boot and screen

> Premier projet de la série **Kernel From Scratch** (42).
> Objectif : écrire un petit noyau **i386 (32 bits)**, démarré par **GRUB**, qui affiche **"42"** à l'écran.
> On part de zéro : pas de libc, pas d'OS en dessous, pas de code existant.

---

## Sommaire

1. [Le but du projet](#1-le-but-du-projet)
2. [Checklist du projet](#2-checklist-du-projet)
3. [Les notions à comprendre avant de commencer](#3-les-notions-à-comprendre-avant-de-commencer)
4. [La chaîne de démarrage, étape par étape](#4-la-chaîne-de-démarrage-étape-par-étape)
5. [Les fichiers du projet](#5-les-fichiers-du-projet)
6. [Compiler, lancer, déboguer](#6-compiler-lancer-déboguer)
7. [Le tutoriel à suivre et les ressources](#7-le-tutoriel-à-suivre-et-les-ressources)
8. [Plan de travail](#8-plan-de-travail)
9. [Questions probables en évaluation](#9-questions-probables-en-évaluation)
10. [Pièges classiques](#10-pièges-classiques)

---

## 1. Le but du projet

Un programme « normal » (ton `ls`, ton `minishell`…) tourne **au-dessus d'un OS** :
le noyau Linux le charge en mémoire, lui donne une pile, lui fournit `printf`
(via la libc) et des appels système (`write`, `malloc`…).

Ici, **c'est toi l'OS**. Quand ton code démarre, il n'y a que :

- le **CPU** (un x86 en mode protégé 32 bits, préparé par GRUB) ;
- la **mémoire** ;
- le **matériel** (écran, clavier…), auquel tu parles directement.

KFS_1 est l'introduction de la série. Il pose les fondations sur lesquelles
viendront les autres projets :

| Projet | Thème |
|--------|-------|
| **KFS_1** | Boot GRUB, base ASM, écran (**ce projet**) |
| KFS_2 | GDT et pile |
| KFS_3 | Mémoire (paging, allocateur) |
| KFS_4 | Interruptions (IDT, clavier par IRQ) |
| KFS_5+ | Processus, syscalls, filesystem, modules… |

Chaque projet **s'appuie sur le précédent**. Un code propre et bien découpé
maintenant, c'est beaucoup de temps gagné plus tard.

---

## 2. Checklist du projet

> Pour cocher une case, remplace `[ ]` par `[x]` dans le fichier.
> Raccourci VS Code : installe l'extension **Markdown All in One**, place le curseur
> sur la ligne et fais `Alt+C`.

### Avant de coder
- [ ] Lire le sujet en entier (`en.subject.pdf`)
- [ ] Lire ce README, surtout les sections 3 et 4
- [ ] Lire OSDev Bare Bones en entier, sans coder
- [ ] Vérifier les outils : `gcc -m32`, `nasm`, `ld`, `grub-mkrescue`, `xorriso`, `qemu-system-i386`
- [ ] Créer le dépôt git et un `.gitignore` (`build/`, PDF du sujet)

### Boot en assembleur — `src/boot/boot.asm`
- [ ] En-tête Multiboot dans une section `.multiboot` : `0x1BADB002`, flags, `checksum = -(magic + flags)`, `align 4`
- [ ] Pile de 16 Ko réservée dans `.bss` (`align 16`, label `stack_top` en haut)
- [ ] `_start` fait `mov esp, stack_top`
- [ ] `_start` fait `call kernel_main`
- [ ] Si `kernel_main` retourne : `cli` puis boucle sur `hlt`
- [ ] `nasm -f elf32` passe sans erreur

### Linker script — `linker.ld`
- [ ] `ENTRY(_start)`
- [ ] `. = 1M;`
- [ ] `.multiboot` en premier, puis `.text`, `.rodata`, `.data`, `.bss` (alignées sur 4K)
- [ ] Link avec `ld -m elf_i386 -T linker.ld`
- [ ] `grub-file --is-x86-multiboot build/kfs.bin` renvoie 0

### Compilation
- [ ] Flags : `-m32 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs`
- [ ] Zéro warning avec `-Wall -Wextra -Werror`
- [ ] `file build/kfs.bin` affiche ELF 32-bit, Intel 80386, statically linked

### Mini lib noyau
- [ ] Types de base (`<stdint.h>`, `<stddef.h>` ou ton `types.h`)
- [ ] `strlen`, `strcmp`
- [ ] `memset`, `memcpy` (GCC peut les appeler tout seul)

### Interface écran — `src/drivers/vga.c`
- [ ] Pointeur `volatile uint16_t *` sur `0xB8000`
- [ ] Construire une case : `c | (couleur << 8)`, avec `couleur = fg | (bg << 4)`
- [ ] Effacer l'écran (80 × 25 espaces)
- [ ] `putchar` : avance, gère `\n` et la fin de ligne (index `y * 80 + x`)
- [ ] `write` : affiche une chaîne
- [ ] Seul `vga.c` touche à `0xB8000`
- [ ] `kernel_main` efface l'écran et affiche **"42"**

### Makefile et image
- [ ] Règles `all`, `clean`, `fclean`, `re` (+ `iso`, `run`)
- [ ] `nasm` pour l'ASM, `gcc` pour le C, objets dans `build/`
- [ ] `grub.cfg` : `set timeout=0` + `menuentry` avec `multiboot /boot/kfs.bin`
- [ ] `make iso` → `grub-mkrescue -o kfs.iso iso`
- [ ] `make run` → `qemu-system-i386 -cdrom kfs.iso` affiche 42
- [ ] `make` fonctionne depuis un clone neuf du dépôt

### Vérifications avant le rendu
- [ ] Moins de 10 Mo (`du -sh kfs.iso`, `du -sh .` sans `.git`)
- [ ] Boot testé via GRUB (`-cdrom`), pas seulement `-kernel`
- [ ] Image virtuelle rendue (vérifier avec ton campus si elle va dans le dépôt)
- [ ] Rien d'inutile dans le dépôt (`build/`, objets, PDF)

### Bonus (évalués seulement si l'obligatoire est **parfait**)
- [ ] Couleurs (`vga_set_color(fg, bg)`)
- [ ] Scroll (après la ligne 25 : tout remonter, vider la dernière ligne)
- [ ] `inb` / `outb` en assembleur inline (`include/io.h`)
- [ ] Curseur matériel (ports `0x3D4` / `0x3D5`, registres `0x0E` / `0x0F`)
- [ ] `printk` (`%s %d %x %c %%`, avec `<stdarg.h>`)
- [ ] Clavier en polling (bit 0 du port `0x64`, scancode sur `0x60`)
- [ ] Scancodes → ASCII (set 1, Shift, relâchement = bit 7)
- [ ] Plusieurs écrans + raccourci clavier pour basculer

### Prêt pour la défense (savoir l'expliquer sans notes)
- [ ] L'en-tête Multiboot et son checksum
- [ ] Pourquoi créer sa pile, pourquoi `esp` en haut
- [ ] Chaque flag de compilation
- [ ] Le linker script, pourquoi 1 Mo
- [ ] `.text` / `.rodata` / `.data` / `.bss`
- [ ] Le buffer VGA, la couleur, `volatile`
- [ ] La chaîne de construction, du `.asm` à l'ISO
- [ ] Le démarrage : BIOS → GRUB → `_start` → `kernel_main` → "42"

---

## 3. Les notions à comprendre avant de commencer

### 3.1 Un environnement « freestanding »
En C classique, tu es en environnement **hosted** : la libc et le système existent.
Ici tu es en **freestanding** : seuls quelques en-têtes sans code sont disponibles
(`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`). Tout le reste, **tu l'écris** :
`strlen`, `memset`, l'affichage…

Il n'y a pas de `main()` appelé par la libc : c'est ton code ASM qui appelle ta
fonction (par exemple `kernel_main`).

### 3.2 Le processeur x86 : mode réel et mode protégé
- Au démarrage, un x86 est en **mode réel** (16 bits, 1 Mo adressable, hérité de 1981).
- **GRUB** passe le CPU en **mode protégé 32 bits** avant de te donner la main.
  Tu disposes alors de 4 Go adressables, de registres 32 bits (`eax`, `esp`…)
  et du « flat model », où les adresses sont directement physiques.
- C'est tout l'intérêt de GRUB : il fait le sale boulot du boot à ta place.
- En mode protégé, il n'y a **plus d'interruptions BIOS** (`int 0x10`, etc.).
  Pour afficher quelque chose, tu écris donc directement dans la mémoire vidéo.

### 3.3 Multiboot
C'est un **standard** qui définit comment un bootloader (GRUB) et un noyau se parlent.
Ton noyau doit contenir, dans ses **8 premiers Ko** et aligné sur 4 octets,
un en-tête de trois valeurs de 32 bits :

| Champ | Valeur | Rôle |
|-------|--------|------|
| `magic` | `0x1BADB002` | « je suis un noyau multiboot » |
| `flags` | ex. `ALIGN \| MEMINFO` = `0x3` | ce que tu demandes à GRUB |
| `checksum` | `-(magic + flags)` | la somme des trois doit valoir **0** |

Quand GRUB saute sur ton code :
- `eax` contient `0x2BADB002`, preuve que tu as bien été lancé par un bootloader multiboot ;
- `ebx` contient l'adresse d'une structure d'informations (mémoire disponible, etc.).
  Tu ne t'en serviras vraiment qu'en KFS_3.

Pour vérifier ton binaire : `grub-file --is-x86-multiboot kfs.bin`. Le code de retour est 0 si c'est valide.

### 3.4 La pile
Le C a **besoin d'une pile** pour les adresses de retour, les variables locales et
les arguments. Quand GRUB te donne la main, `esp` ne pointe sur **rien de fiable**.

Le code ASM doit donc :
1. réserver une zone dans `.bss` (ex. 16 Ko) ;
2. mettre `esp` au **sommet** de cette zone, car sur x86 la pile **descend**
   vers les adresses basses ;
3. appeler `kernel_main`.

L'ABI System V i386 attend une pile **alignée sur 16 octets** au moment d'un `call`,
d'où l'`align 16` sur la zone.

### 3.5 Les sections d'un binaire ELF
| Section | Contenu |
|---------|---------|
| `.multiboot` | l'en-tête Multiboot (section personnalisée, à placer **en premier**) |
| `.text` | le code exécutable |
| `.rodata` | les constantes (ex. `"42"`) |
| `.data` | les variables globales initialisées |
| `.bss` | les variables globales à zéro, dont **ta pile** (ne prend pas de place dans le fichier) |

### 3.6 Le linker script
`ld` assemble tes `.o` en un seul binaire. Le **linker script** lui dit :
- **le point d'entrée** : `ENTRY(_start)` ;
- **à quelle adresse charger le noyau** : `. = 1M;` (soit `0x100000`) ;
- **dans quel ordre** ranger les sections, et avec quel alignement (souvent 4K).

Pourquoi **1 Mo** ? En dessous se trouvent des zones réservées : la table des
vecteurs d'interruption du BIOS, les données du BIOS, la mémoire vidéo (`0xA0000`
à `0xBFFFF`), la ROM du BIOS… Au-dessus de 1 Mo, la mémoire est libre.

Pourquoi pas le script de l'hôte ? Il est fait pour des **programmes Linux** :
adresse de chargement en espace utilisateur, liaison dynamique, libc, `crt0`…
Rien de tout ça n'existe ici.

### 3.7 Les flags de compilation
| Flag | Pourquoi |
|------|----------|
| `-m32` | générer du code **i386** (ta machine est en 64 bits) |
| `-ffreestanding` | pas d'hypothèse sur une libc ; `main` n'est pas spécial |
| `-fno-builtin` | ne pas remplacer `strlen`, `memcpy`… par des versions internes de GCC |
| `-fno-stack-protector` | sinon GCC appelle `__stack_chk_fail`, qui n'existe pas chez toi |
| `-nostdlib` | ne linker ni la libc ni les fichiers de démarrage (`crt0`…) |
| `-nodefaultlibs` | ne linker aucune bibliothèque par défaut |
| `-fno-exceptions`, `-fno-rtti` | seulement en C++ (le sujet donne l'exemple en C++) |

Côté `ld` : `-m elf_i386 -T linker.ld`, et `nasm -f elf32` pour l'ASM.

Ajoute aussi `-Wall -Wextra -Werror` : en kernel, un warning cache souvent un vrai bug.

> **Note sur le cross-compiler :** OSDev recommande un `i686-elf-gcc` (un
> cross-compiler) pour être sûr qu'aucun réglage de l'hôte ne fuit. Pour KFS_1,
> `gcc -m32` avec les flags ci-dessus fonctionne. Sache juste que le tuto parle
> de `i686-elf-gcc` et adapte les commandes.

### 3.8 L'écran : le mode texte VGA
En mode texte, l'écran est **un tableau en mémoire** à l'adresse physique **`0xB8000`** :
- 80 colonnes × 25 lignes = 2000 cases ;
- chaque case fait **2 octets** (un `uint16_t`) : `[ couleur | caractère ]`.

```
  bit 15..12   bit 11..8    bit 7..0
 [  fond    ][  texte   ][  code ASCII ]
```

- La case (x, y) est à l'index `y * 80 + x`.
- Les couleurs sur 4 bits valent 0 = noir, 1 = bleu, 2 = vert, 4 = rouge,
  7 = gris clair, 15 = blanc…
- Exemple : `'4'` blanc sur noir vaut `0x0F34`. En mémoire, comme le x86 est
  **little-endian**, on trouve d'abord `0x34` puis `0x0F`.
- Déclare le pointeur avec `volatile` : `volatile uint16_t *vga = (uint16_t *)0xB8000;`.
  Ça empêche le compilateur d'optimiser (supprimer ou réordonner) des écritures
  qu'il croit inutiles.

### 3.9 Les ports d'E/S (utiles pour les bonus)
Certains périphériques ne sont pas en mémoire mais sur des **ports** (un espace
d'adresses séparé), qu'on lit avec les instructions `in` et `out`. En C, on passe
par de l'assembleur inline :

```c
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
```

- **Curseur VGA** : ports `0x3D4` (index du registre) et `0x3D5` (donnée) ; registres `0x0E` et `0x0F` pour la position.
- **Clavier PS/2** : port `0x64` (état : y a-t-il une touche ?) et `0x60` (le **scancode** reçu).
  En KFS_1, on fait du *polling* (on lit en boucle). Les interruptions arrivent en KFS_4.
- Un scancode **n'est pas** un caractère ASCII : il faut une table de conversion
  (scancode set 1 → ASCII) et gérer Shift, le relâchement des touches (bit 7 à 1), etc.

---

## 4. La chaîne de démarrage, étape par étape

```
┌─────────┐   ┌────────────────────┐   ┌──────────────────────┐   ┌──────────────┐
│  BIOS   │──▶│ GRUB               │──▶│ boot.asm  (_start)   │──▶│ kernel_main()│
│         │   │ - lit grub.cfg     │   │ - met en place esp   │   │ - efface     │
│ trouve  │   │ - trouve l'en-tête │   │ - call kernel_main   │   │   l'écran    │
│ le      │   │   multiboot        │   │ - cli ; hlt (boucle) │   │ - écrit "42" │
│ disque  │   │ - charge à 1 Mo    │   │                      │   │   à 0xB8000  │
│         │   │ - mode protégé 32b │   │                      │   │              │
└─────────┘   └────────────────────┘   └──────────────────────┘   └──────────────┘
```

1. QEMU démarre ; le **BIOS** trouve l'ISO et lance **GRUB**.
2. GRUB lit `boot/grub/grub.cfg`, qui contient `multiboot /boot/kfs.bin`.
3. GRUB **cherche l'en-tête Multiboot**, charge le binaire à l'adresse prévue
   par le linker (1 Mo), passe en mode protégé et saute sur `_start`.
4. `_start` (en ASM) **met en place la pile** et appelle `kernel_main`.
5. `kernel_main` (en C) efface l'écran et **écrit "42"** dans le buffer VGA.
6. Si `kernel_main` retourne, l'ASM bloque le CPU (`cli` puis `hlt` en boucle) :
   il n'y a **nulle part où retourner**.

---

## 5. Les fichiers du projet

Une organisation possible :

```
kfs/
├── Makefile
├── linker.ld                  # ton linker script
├── iso/boot/grub/grub.cfg     # config GRUB (menu, timeout, ligne multiboot)
├── include/
│   ├── types.h                # types de base (ou réutilise <stdint.h>, <stddef.h>)
│   ├── string.h               # strlen, strcmp, memset, memcpy...
│   ├── vga.h                  # interface écran
│   └── io.h                   # inb / outb (pour les bonus)
└── src/
    ├── boot/boot.asm          # en-tête multiboot + _start + pile
    ├── kernel/kernel.c        # kernel_main
    ├── drivers/vga.c          # SEUL fichier qui touche à 0xB8000
    └── lib/string.c
```

**Principe :** une seule couche touche au matériel (`vga.c`), le reste passe par
son API (`vga_clear`, `vga_putchar`, `vga_write`, `vga_set_color`…). Le jour où tu
ajouteras `printk`, le scroll ou plusieurs écrans, rien d'autre ne changera.

Un `grub.cfg` minimal :
```
set timeout=0
set default=0
menuentry "kfs" {
    multiboot /boot/kfs.bin
}
```

---

## 6. Compiler, lancer, déboguer

Les outils (déjà installés sur ce poste) : `gcc` (avec `-m32`), `nasm`, `ld`,
`grub-mkrescue` (+ `xorriso`, `mtools`, modules `grub-pc-bin`), `qemu-system-i386`.

```bash
# la chaîne que ton Makefile doit automatiser
nasm -f elf32 src/boot/boot.asm -o build/boot.o
gcc  -m32 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nodefaultlibs \
     -Wall -Wextra -Werror -Iinclude -c src/kernel/kernel.c -o build/kernel.o
ld   -m elf_i386 -T linker.ld -o build/kfs.bin build/boot.o build/kernel.o ...

grub-file --is-x86-multiboot build/kfs.bin && echo "multiboot OK"

cp build/kfs.bin iso/boot/kfs.bin
grub-mkrescue -o kfs.iso iso

# lancer
qemu-system-i386 -cdrom kfs.iso
qemu-system-i386 -kernel build/kfs.bin   # raccourci : démarre sans GRUB (pratique en dev)
```

Règles conseillées pour le Makefile : `all`, `iso`, `run`, `clean`, `fclean`, `re`.

**Pour déboguer avec GDB :**
```bash
qemu-system-i386 -cdrom kfs.iso -s -S     # -s : serveur gdb sur :1234, -S : CPU en pause
gdb build/kfs.bin -ex "target remote :1234" -ex "break kernel_main" -ex "continue"
```
Compile avec `-g` pour avoir les symboles. Dans QEMU, `Ctrl+Alt+2` ouvre le
moniteur (`info registers`, `x/10x 0xB8000`…).

**Taille :** vérifie avec `du -sh kfs.iso`. Une ISO GRUB minimale fait autour
de 5 Mo, donc on reste sous les 10 Mo. Utilise `grub-mkrescue --compress=xz`
si besoin.

---

## 7. Le tutoriel à suivre et les ressources

### Le tuto principal
**OSDev Wiki — Bare Bones** : <https://wiki.osdev.org/Bare_Bones>

Il couvre presque tout l'obligatoire : l'en-tête multiboot, `boot.s`, `kernel.c`
avec le terminal VGA, `linker.ld` et l'ISO GRUB.
À adapter :
- le tuto utilise **GAS** (`boot.s`, syntaxe AT&T) ; il existe une variante NASM sur la même page ou sur OSDev ;
- il utilise `i686-elf-gcc` ; remplace-le par `gcc -m32` + les flags du sujet, et `ld -m elf_i386` ;
- **découpe le code** (le tuto met tout dans un fichier) et écris ton Makefile.

### Pour comprendre en profondeur
| Sujet | Lien |
|-------|------|
| Spécification Multiboot (la référence) | <https://www.gnu.org/software/grub/manual/multiboot/multiboot.html> |
| Linker scripts (doc officielle de `ld`) | <https://sourceware.org/binutils/docs/ld/Scripts.html> |
| Écrire à l'écran en mode texte | <https://wiki.osdev.org/Printing_To_Screen> |
| Mode texte VGA | <https://wiki.osdev.org/Text_UI> |
| Curseur (bonus) | <https://wiki.osdev.org/Text_Mode_Cursor> |
| Clavier PS/2 (bonus) | <https://wiki.osdev.org/PS/2_Keyboard> |
| Scancodes | <https://wiki.osdev.org/PS/2_Keyboard#Scan_Code_Set_1> |
| Assembleur inline GCC | <https://wiki.osdev.org/Inline_Assembly> |
| Mémoire basse (pourquoi 1 Mo) | <https://wiki.osdev.org/Memory_Map_(x86)> |
| Débogage avec QEMU/GDB | <https://wiki.osdev.org/Kernel_Debugging> |

### Pour plus tard (KFS_2 et au-delà)
- *James Molloy's Kernel Tutorial* : bien pour GDT/IDT/paging, mais lis d'abord
  <https://wiki.osdev.org/James_Molloy%27s_Tutorial_Known_Bugs>.
- *The Little OS Book* (<https://littleosbook.github.io/>) : explications claires,
  en x86 32 bits avec GRUB, très proche de KFS_1 et KFS_2.

---

## 8. Plan de travail

1. **Lire** ce README et la page Bare Bones en entier, sans coder.
2. `boot.asm` : en-tête multiboot, pile, `_start` → `call kernel_main` → `cli`/`hlt`.
3. `linker.ld` : `ENTRY(_start)`, `. = 1M`, sections dans l'ordre.
4. Un `kernel_main` minimal qui écrit `'4'` et `'2'` directement à `0xB8000`.
5. Le **Makefile** : `kfs.bin`, puis `grub-file`, puis `kfs.iso`, puis `run`.
6. **Premier boot dans QEMU** et "42" à l'écran : la partie obligatoire fonctionne.
7. Refactoring : `string.c`, driver `vga.c` avec une API propre (`putchar`, `write`, retour à la ligne).
8. Vérifier la taille (< 10 Mo), le `make re` propre, l'absence de warnings.
9. Bonus, dans l'ordre : couleurs → scroll → curseur → `printk` → clavier (polling) → écrans multiples.

---

## 9. Questions probables en évaluation

Tu dois pouvoir répondre sans hésiter :

- Que fait GRUB, et qu'est-ce que l'en-tête Multiboot ? Que valent magic, flags et checksum, et pourquoi ?
- Pourquoi l'en-tête doit-il être dans les 8 premiers Ko ?
- Pourquoi doit-on créer sa propre pile ? Pourquoi `esp` pointe-t-il en haut de la zone ?
- Que se passe-t-il si `kernel_main` retourne ?
- À quoi sert chaque flag de compilation ? Que se passerait-il sans `-nostdlib` ou sans `-fno-stack-protector` ?
- Que fait ton linker script ? Pourquoi 1 Mo ? Pourquoi pas le script de l'hôte ?
- Comment s'affiche un caractère ? Que contient `0xB8000` ? Comment est codée la couleur ?
- Pourquoi `volatile` sur le pointeur VGA ?
- Quelle est la différence entre `.bss`, `.data` et `.rodata` ?
- Comment ton Makefile produit-il l'ISO ? Combien pèse-t-elle ?
- (Bonus) Comment marche le curseur ? Qu'est-ce qu'un scancode ? Comment fais-tu le scroll ?

---

## 10. Pièges classiques

- **Écran noir, rien ne se passe** : vérifie l'en-tête avec `grub-file --is-x86-multiboot`,
  puis que `.multiboot` est bien en premier dans le linker script.
- **Triple fault / reboot en boucle** : pile non initialisée, mauvaise adresse de
  chargement, ou code 64 bits (oubli de `-m32`, de `-f elf32` ou de `-m elf_i386`).
- **`undefined reference to __stack_chk_fail`** : il manque `-fno-stack-protector`.
- **`undefined reference to memset/memcpy`** : GCC peut générer des appels à ces
  fonctions tout seul (par exemple pour initialiser une struct). Tu dois les implémenter.
- **`grub-mkrescue` échoue** : il manque `xorriso`, `mtools` ou `grub-pc-bin`.
- **ISO trop grosse** : `--compress=xz`, et pas de fichiers inutiles dans `iso/`.
- **Rien ne s'affiche à l'écran alors que le code tourne** : pointeur VGA sans
  `volatile`, ou mauvais ordre caractère/couleur (`(couleur << 8) | caractère`).
- **Ne commite pas** `kfs.iso`, `build/` ni le PDF du sujet (`.gitignore`), sauf
  si tu dois rendre l'image. Le sujet demande « une image virtuelle basique » :
  vérifie avec ton campus si elle doit être dans le dépôt.
