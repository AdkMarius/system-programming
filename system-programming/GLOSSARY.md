# 📖 Glossary: system programming (English ↔ French)

[← Home](README.md)

Terms introduced in this module. For general OS/Linux terms (kernel, inode, process…), see the [Foundations glossary](../linux-systems-foundations/GLOSSARY.md).

| English | Français | Definition | Ch. |
|---------|----------|------------|-----|
| **AddressSanitizer (ASan)** | AddressSanitizer | GCC/Clang option `-fsanitize=address` that reports out-of-bounds accesses and use-after-free at run time. | 9 |
| **Adoption / subreaper** | Adoption | An orphan gets a new parent: PID 1, or a closer ancestor registered for it (`systemd --user`). | 13 |
| **Alias** | Alias | A shortcut name for a longer shell command. | 2 |
| **ALU** (Arithmetic & Logic Unit) | UAL (Unité Arithmétique et Logique) | CPU part that does calculations and logic operations. | 1 |
| **`argc` / `argv`** | Nombre / vecteur d'arguments | Number of command-line words and the array holding them; `argv[argc]` is `NULL`. | 8 |
| **Assembler** | Assembleur | Tool that turns assembly code into machine code (`.o`). | 4 |
| **Assembly language** | Langage assembleur | Human-readable CPU instructions (`movq`, `call`…). | 4 |
| **AT&T / Intel syntax** | Syntaxe AT&T / Intel | Two ways to write x86 assembly; AT&T puts the source first, Intel the destination. | 4 |
| **atime / mtime / ctime** | Date d'accès / de modification / de changement d'état | Last read / last content change / last **inode** change (not creation). | 10 |
| **Backtrace / call stack** | Pile d'appels | List of active function calls, from the current one down to `main`. | 5 |
| **Birth time (btime)** | Date de création | When the file was created; Linux gives it through `statx()`. | 10 |
| **Block device / character device** | Périphérique bloc / caractère | Device file accessed by blocks through the cache (`/dev/sda`) / as a byte stream (`/dev/tty`). | 10 |
| **Breakpoint** | Point d'arrêt | A place where the debugger pauses the program. | 5 |
| **Buffer** (editor) | Tampon | In-memory copy of a file being edited; written to disk on save. | 3 |
| **Built-in** (shell) | Commande interne | Command run by the shell itself, not a separate program (`cd`, `export`, `read`). | 7 |
| **Busy waiting / polling** | Attente active | CPU repeatedly checks a device until it's ready. | 1 |
| **Cache (L1/L2/L3)** | Cache (L1/L2/L3) | Small, very fast memory inside the CPU holding recently used data. | 1 |
| **Caller / callee** | Fonction appelante / appelée | The function making a call / the function being called. | 5 |
| **Command injection** | Injection de commandes | Attack where untrusted input passed to a shell (`system()`) runs extra commands. | 8 |
| **Command mode / Normal mode** | Mode commande | vi mode where keys are commands. | 3 |
| **Command substitution** | Sous-exécution / substitution de commande | `$(cmd)` or `` `cmd` ``, replaced by what `cmd` prints. | 7 |
| **Compiler** | Compilateur | Translates C into assembly / machine code. | 4 |
| **Context (execution)** | Contexte d'exécution | Registers and state of a running program, saved during an interrupt. | 1 |
| **Control unit** | Unité de contrôle | CPU part that fetches and decodes instructions. | 1 |
| **Copy-on-write** | Copie sur écriture | After `fork()`, memory pages are shared until one process writes to them. | 14 |
| **Core dump** | Fichier core / vidage mémoire | Snapshot of a crashed process's memory, for post-mortem debugging. | 5 |
| **Critical section** | Section critique | Code that only one process (or thread) at a time may execute. | 14 |
| **Cross-compiling** | Compilation croisée | Compiling for a different CPU/OS than the current machine. | 4 |
| **Daemon** | Démon | Background process with no terminal, waiting for requests. | 13 |
| **Dangling symlink** | Lien symbolique cassé / orphelin | Symbolic link whose target no longer exists. | 10 |
| **Debugger** | Débogueur | Tool to run a program step by step and inspect it (GDB). | 5 |
| **Debug symbols** | Symboles de débogage | Info added by `-g` linking machine code to source lines and variables. | 5 |
| **Directive** (assembler) | Directive | Instruction for the assembler, not the CPU (`.text`, `.globl`). | 4 |
| **Directive** (preprocessor) | Directive de compilation | A `#` line (`#include`, `#define`, `#ifdef`). | 4 |
| **Directory entry** | Entrée de répertoire | A `name → inode number` pair stored in a directory. | 10 |
| **DMA** (Direct Memory Access) | Accès direct à la mémoire | A controller copies data between a device and RAM without the CPU. | 1 |
| **Dynamic linking** | Édition de liens dynamique | Libraries are loaded at run time (`.so`). | 4 |
| **Dynamic loader** | Chargeur dynamique | `ld-linux.so`, loads shared libraries when a program starts. | 4 |
| **ELF** | ELF | Executable and Linkable Format, the binary format on Linux. | 4 |
| **Embedded system** | Système embarqué | Computer built into a device, with hardware constraints. | 1 |
| **Environment** (of a process) | Environnement | The `NAME=value` strings a process inherits from its parent; `environ` in C. | 8 |
| **`errno`** | errno | Variable set by a failing call to say why it failed (`ENOENT`, `EACCES`…). | 8 |
| **`exec` family** | Recouvrement (famille `exec`) | Replace the program of the current process; the PID stays the same. | 14 |
| **Exit status / exit code** | Code de retour / statut de sortie | Number (0–255) a process returns to its parent; 0 = success; `$?` in the shell. | 7 |
| **Export** (a variable) | Exporter | Mark a shell variable so child processes inherit it. | 7 |
| **File descriptor (fd)** | Descripteur de fichier | Small integer a process uses to refer to an open file (0, 1, 2 = stdin, stdout, stderr). | 11 |
| **Foreground / background** | Avant-plan / arrière-plan | The shell waits for the command / gives the prompt back at once (`&`). | 13 |
| **`fork()`** | Création de processus (`fork`) | Duplicate the calling process; returns 0 in the child, the child's PID in the parent. | 14 |
| **Frame pointer** (`rbp`) | Pointeur de cadre | Register pointing to the current function's stack frame. | 4 |
| **Frame (stack)** | Cadre de pile | Memory area of one function call: arguments, locals, return address. | 4, 5 |
| **Hard link** | Lien physique | Additional name (directory entry) for an existing inode. | 10 |
| **Header file** | Fichier d'en-tête | `.h` file with function prototypes, types and macros. | 4 |
| **Heap corruption** | Corruption du tas | Overwriting malloc's internal data, usually through an out-of-bounds write. | 5, 6 |
| **Here-document** | Here-document / document en ligne | `cat <<EOF … EOF`: inline multi-line input for a command. | 2 |
| **Hole (sparse file)** | Trou (fichier creux) | Region never written, read as zeros and not stored on disk. | 11 |
| **HPC** | Calcul haute performance | High-Performance Computing on massively parallel machines. | 1 |
| **IDE** | EDI / environnement de développement intégré | Editor + compiler + debugger in one GUI (forbidden in this lab). | — |
| **IFS** (Internal Field Separator) | Séparateur de champs internes | Characters the shell uses to split words (space, tab, newline). | 7 |
| **Inode** | Inode / nœud d'index | Structure holding a file's metadata and block addresses, but not its name. | 10 |
| **Insert mode** | Mode insertion | vi mode where keys type text. | 3 |
| **Instruction pointer / program counter** (`rip`) | Compteur ordinal / pointeur d'instruction | Register holding the address of the next instruction. | 4, 5 |
| **Interrupt / interrupt handler** | Interruption / routine d'interruption | Hardware signal to the CPU / the code that handles it. | 1 |
| **Job** | Tâche (job) | Command or pipeline managed by a shell, designated by `%n`. | 13 |
| **Link count** | Compteur de liens | Number of directory entries pointing to an inode (`st_nlink`). | 10 |
| **Linker** | Éditeur de liens | Merges object files and libraries into an executable. | 4 |
| **Little-endian (LSB)** | Petit-boutiste | Least significant byte stored first. | 4 |
| **Lock (advisory)** | Verrou (consultatif) | Reserves a file; only respected by processes that also ask for it. | 14 |
| **Magic number** | Nombre magique | Signature bytes at the start of a file identifying its format. | 2, 4 |
| **Major / minor number** | Numéro majeur / mineur | Driver / device instance identifying a device file. | 10 |
| **Memory hierarchy** | Hiérarchie mémoire | Registers → caches → RAM → SSD → HDD, from fast/small to slow/big. | 1 |
| **Memory leak** | Fuite mémoire | Allocated memory never freed. | 6 |
| **Meta-package** | Méta-paquet | A package that installs a coherent set of other packages (`build-essential`). | 4 |
| **Mount point** | Point de montage | Directory where a filesystem is attached to the tree. | 10 |
| **Mutual exclusion** | Exclusion mutuelle | Guarantee that two processes are never in the critical section together. | 14 |
| **Named pipe (FIFO)** | Tube nommé | Pipe with a name in the filesystem, usable by unrelated processes. | 13 |
| **Object file** | Fichier objet | `.o`, machine code not yet linked. | 4 |
| **Offset (file)** | Position courante / déplacement | Where the next `read`/`write` happens in an open file; moved by `lseek`. | 11 |
| **Open file table** | Table des fichiers ouverts | Kernel table of open files: access mode and offset of each `open()`. | 11 |
| **Orphan process** | Processus orphelin | Living process whose parent has ended. | 13 |
| **Page / page table** | Page / table des pages | Fixed-size block of memory / per-process map from virtual to physical pages. | 13 |
| **Parameter expansion** | Substitution de variable | `${var}`, `${var:-default}`, `${var#prefix}`…: the shell replaces it with a value. | 7 |
| **PE** | PE | Portable Executable, the Windows binary format (`.exe`, `.dll`). | 4 |
| **PID / PPID** | Identifiant du processus / de son père | Number of a process / of its parent. | 13 |
| **PIE** | PIE | Position-Independent Executable, loadable at a random address. | 4 |
| **`pipefail`** | pipefail | Shell option: a pipeline fails if any of its commands fails, not just the last. | 7 |
| **Pipeline** | Tube / enchaînement de commandes | Commands joined by `\|`, each one's stdout feeding the next one's stdin. | 7 |
| **PLT** | PLT | Procedure Linkage Table, the indirection used to call shared-library functions. | 4 |
| **Positional parameters** | Paramètres positionnels | A script's arguments: `$1`, `$2`…, counted by `$#`. | 7 |
| **Preemption** | Préemption | The kernel takes the CPU back from a running process. | 13 |
| **Preprocessor** | Préprocesseur | First compilation stage: handles `#` directives and removes comments. | 4 |
| **Prologue / epilogue** | Prologue / épilogue | Instructions creating / destroying a function's stack frame. | 4 |
| **Prompt** | Invite de commandes | Text shown by the shell while waiting for input (`$PS1`). | 2 |
| **Quantum (time slice)** | Quantum de temps | Maximum time on the CPU before another process may be chosen. | 13 |
| **Quoting** | Protection / neutralisation des métacaractères | `\`, `'…'`, `"…"`: stop the shell from interpreting special characters. | 7 |
| **Race condition** | Situation de compétition / accès concurrent | The result depends on the order in which processes run. | 14 |
| **Real-time (hard / soft)** | Temps réel (dur / mou) | Deadlines that must never / should not be missed. | 1 |
| **Real / effective UID** | UID réel / effectif | Who launched the process / whose rights it uses (differs for setuid programs). | 11 |
| **Register** (CPU) | Registre | Tiny, fastest storage inside the CPU (`rax`, `rsp`…). | 1, 4 |
| **Register** (vi) | Registre / tampon nommé | Named clipboard in vi (`"a`…`"z`). | 3 |
| **Regular expression** | Expression régulière | Pattern describing text (`^int`, `[A-Z]e`). | 3 |
| **Relocatable** | Relogeable | Object file whose final addresses aren't fixed yet. | 4 |
| **Return address** | Adresse de retour | Where execution resumes after a function returns. | 5 |
| **Scheduler** | Ordonnanceur | Kernel part that chooses which ready process runs. | 13 |
| **Segmentation fault** | Erreur de segmentation | Crash on access to invalid memory (SIGSEGV). | 5 |
| **Setuid / setgid / sticky bit** | Bit SUID / SGID / sticky (bit collant) | Special permission bits: run as the owner / group; restrict deletion in a shared directory. | 10 |
| **Shared library** | Bibliothèque partagée / dynamique | `.so` file loaded at run time and shared by programs. | 4 |
| **Shebang** | Shebang | `#!interpreter` on a script's first line: which program runs it. | 7 |
| **Short read / write** | Lecture / écriture partielle | `read`/`write` transferring fewer bytes than requested; must be handled with a loop. | 11 |
| **Signal / signal handler** | Signal / gestionnaire de signal | Asynchronous notification to a process / function run when it arrives. | 13, 14 |
| **Sourcing** (a script) | Sourcer / inclure | `. ./file`: run a script **in the current shell**, so its variables stay. | 7 |
| **Stack pointer** (`rsp`) | Pointeur de pile | Register pointing to the top of the stack. | 4 |
| **Static linking** | Édition de liens statique | Library code copied into the executable. | 4 |
| **Superblock** | Super-bloc | Block describing a filesystem: type, size, free blocks and inodes. | 10 |
| **Swap file** (vi) | Fichier d'échange | Hidden `.file.swp` used by Vim for crash recovery. | 3 |
| **Symbol** | Symbole | Name of a function or global variable in an object file. | 4 |
| **Symbolic link (symlink)** | Lien symbolique | File whose content is a path to another file. | 10 |
| **System call** | Appel système | Request from a program to the kernel (`open`, `read`…), as opposed to a library function. | 11 |
| **Target architecture** | Architecture cible | CPU/OS the compiler generates code for. | 4 |
| **TLB** | TLB (cache de traduction d'adresses) | CPU cache of recent virtual-to-physical translations. | 13 |
| **TOCTOU** | TOCTOU (vérification puis utilisation) | *Time of check to time of use*: race where a file changes between a check (`access`) and its use (`open`). | 11 |
| **`trap`** | Interception / détournement de signal | Shell built-in that sets the reaction to a signal. | 13 |
| **umask** | Masque de création | Bits removed from the mode of every new file or directory: `mode & ~umask`. | 10 |
| **Virtual memory** | Mémoire virtuelle | Each process has its own address space, translated to physical addresses. | 13 |
| **Von Neumann architecture** | Architecture de von Neumann | CPU + single memory for program and data + I/O. | 1 |
| **Wait status** | Statut de terminaison (codé) | Encoded integer from `system()`/`waitpid()`; decode with `WIFEXITED`, `WEXITSTATUS`. | 8 |
| **Watchpoint** | Point de surveillance | Debugger stops when a variable changes. | 5 |
| **Wildcard / glob** | Caractère joker / générique | `*`, `?`, `[ ]` expanded by the shell into file names. | 2 |
| **Zombie process** | Processus zombie | Ended process whose parent hasn't yet read its status. | 13 |

---

[← Home](README.md)
