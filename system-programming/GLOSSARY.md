# 📖 Glossary: system programming (English ↔ French)

[← Home](README.md)

Terms introduced in this module. For general OS/Linux terms (kernel, inode, process…), see the [Foundations glossary](../linux-systems-foundations/GLOSSARY.md).

| English | Français | Definition | Ch. |
|---------|----------|------------|-----|
| **AddressSanitizer (ASan)** | AddressSanitizer | GCC/Clang option `-fsanitize=address` that reports out-of-bounds accesses and use-after-free at run time. | 9 |
| **Alias** | Alias | A shortcut name for a longer shell command. | 2 |
| **ALU** (Arithmetic & Logic Unit) | UAL (Unité Arithmétique et Logique) | CPU part that does calculations and logic operations. | 1 |
| **`argc` / `argv`** | Nombre / vecteur d'arguments | Number of command-line words and the array holding them; `argv[argc]` is `NULL`. | 8 |
| **Assembler** | Assembleur | Tool that turns assembly code into machine code (`.o`). | 4 |
| **Assembly language** | Langage assembleur | Human-readable CPU instructions (`movq`, `call`…). | 4 |
| **AT&T / Intel syntax** | Syntaxe AT&T / Intel | Two ways to write x86 assembly; AT&T puts the source first, Intel the destination. | 4 |
| **Backtrace / call stack** | Pile d'appels | List of active function calls, from the current one down to `main`. | 5 |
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
| **Core dump** | Fichier core / vidage mémoire | Snapshot of a crashed process's memory, for post-mortem debugging. | 5 |
| **Cross-compiling** | Compilation croisée | Compiling for a different CPU/OS than the current machine. | 4 |
| **Debugger** | Débogueur | Tool to run a program step by step and inspect it (GDB). | 5 |
| **Debug symbols** | Symboles de débogage | Info added by `-g` linking machine code to source lines and variables. | 5 |
| **Directive** (assembler) | Directive | Instruction for the assembler, not the CPU (`.text`, `.globl`). | 4 |
| **Directive** (preprocessor) | Directive de compilation | A `#` line (`#include`, `#define`, `#ifdef`). | 4 |
| **DMA** (Direct Memory Access) | Accès direct à la mémoire | A controller copies data between a device and RAM without the CPU. | 1 |
| **Dynamic linking** | Édition de liens dynamique | Libraries are loaded at run time (`.so`). | 4 |
| **Dynamic loader** | Chargeur dynamique | `ld-linux.so`, loads shared libraries when a program starts. | 4 |
| **ELF** | ELF | Executable and Linkable Format, the binary format on Linux. | 4 |
| **Embedded system** | Système embarqué | Computer built into a device, with hardware constraints. | 1 |
| **Environment** (of a process) | Environnement | The `NAME=value` strings a process inherits from its parent; `environ` in C. | 8 |
| **`errno`** | errno | Variable set by a failing call to say why it failed (`ENOENT`, `EACCES`…). | 8 |
| **Exit status / exit code** | Code de retour / statut de sortie | Number (0–255) a process returns to its parent; 0 = success; `$?` in the shell. | 7 |
| **Export** (a variable) | Exporter | Mark a shell variable so child processes inherit it. | 7 |
| **Frame pointer** (`rbp`) | Pointeur de cadre | Register pointing to the current function's stack frame. | 4 |
| **Frame (stack)** | Cadre de pile | Memory area of one function call: arguments, locals, return address. | 4, 5 |
| **Header file** | Fichier d'en-tête | `.h` file with function prototypes, types and macros. | 4 |
| **Heap corruption** | Corruption du tas | Overwriting malloc's internal data, usually through an out-of-bounds write. | 5, 6 |
| **Here-document** | Here-document / document en ligne | `cat <<EOF … EOF`: inline multi-line input for a command. | 2 |
| **HPC** | Calcul haute performance | High-Performance Computing on massively parallel machines. | 1 |
| **IDE** | EDI / environnement de développement intégré | Editor + compiler + debugger in one GUI (forbidden in this lab). | — |
| **IFS** (Internal Field Separator) | Séparateur de champs internes | Characters the shell uses to split words (space, tab, newline). | 7 |
| **Insert mode** | Mode insertion | vi mode where keys type text. | 3 |
| **Instruction pointer / program counter** (`rip`) | Compteur ordinal / pointeur d'instruction | Register holding the address of the next instruction. | 4, 5 |
| **Interrupt / interrupt handler** | Interruption / routine d'interruption | Hardware signal to the CPU / the code that handles it. | 1 |
| **Linker** | Éditeur de liens | Merges object files and libraries into an executable. | 4 |
| **Little-endian (LSB)** | Petit-boutiste | Least significant byte stored first. | 4 |
| **Magic number** | Nombre magique | Signature bytes at the start of a file identifying its format. | 2, 4 |
| **Memory hierarchy** | Hiérarchie mémoire | Registers → caches → RAM → SSD → HDD, from fast/small to slow/big. | 1 |
| **Memory leak** | Fuite mémoire | Allocated memory never freed. | 6 |
| **Meta-package** | Méta-paquet | A package that installs a coherent set of other packages (`build-essential`). | 4 |
| **Object file** | Fichier objet | `.o`, machine code not yet linked. | 4 |
| **Parameter expansion** | Substitution de variable | `${var}`, `${var:-default}`, `${var#prefix}`…: the shell replaces it with a value. | 7 |
| **PE** | PE | Portable Executable, the Windows binary format (`.exe`, `.dll`). | 4 |
| **PIE** | PIE | Position-Independent Executable, loadable at a random address. | 4 |
| **`pipefail`** | pipefail | Shell option: a pipeline fails if any of its commands fails, not just the last. | 7 |
| **Pipeline** | Tube / enchaînement de commandes | Commands joined by `\|`, each one's stdout feeding the next one's stdin. | 7 |
| **PLT** | PLT | Procedure Linkage Table, the indirection used to call shared-library functions. | 4 |
| **Positional parameters** | Paramètres positionnels | A script's arguments: `$1`, `$2`…, counted by `$#`. | 7 |
| **Preprocessor** | Préprocesseur | First compilation stage: handles `#` directives and removes comments. | 4 |
| **Prologue / epilogue** | Prologue / épilogue | Instructions creating / destroying a function's stack frame. | 4 |
| **Prompt** | Invite de commandes | Text shown by the shell while waiting for input (`$PS1`). | 2 |
| **Quoting** | Protection / neutralisation des métacaractères | `\`, `'…'`, `"…"`: stop the shell from interpreting special characters. | 7 |
| **Real-time (hard / soft)** | Temps réel (dur / mou) | Deadlines that must never / should not be missed. | 1 |
| **Register** (CPU) | Registre | Tiny, fastest storage inside the CPU (`rax`, `rsp`…). | 1, 4 |
| **Register** (vi) | Registre / tampon nommé | Named clipboard in vi (`"a`…`"z`). | 3 |
| **Regular expression** | Expression régulière | Pattern describing text (`^int`, `[A-Z]e`). | 3 |
| **Relocatable** | Relogeable | Object file whose final addresses aren't fixed yet. | 4 |
| **Return address** | Adresse de retour | Where execution resumes after a function returns. | 5 |
| **Segmentation fault** | Erreur de segmentation | Crash on access to invalid memory (SIGSEGV). | 5 |
| **Shared library** | Bibliothèque partagée / dynamique | `.so` file loaded at run time and shared by programs. | 4 |
| **Shebang** | Shebang | `#!interpreter` on a script's first line: which program runs it. | 7 |
| **Sourcing** (a script) | Sourcer / inclure | `. ./file`: run a script **in the current shell**, so its variables stay. | 7 |
| **Stack pointer** (`rsp`) | Pointeur de pile | Register pointing to the top of the stack. | 4 |
| **Static linking** | Édition de liens statique | Library code copied into the executable. | 4 |
| **Swap file** (vi) | Fichier d'échange | Hidden `.file.swp` used by Vim for crash recovery. | 3 |
| **Symbol** | Symbole | Name of a function or global variable in an object file. | 4 |
| **Target architecture** | Architecture cible | CPU/OS the compiler generates code for. | 4 |
| **Von Neumann architecture** | Architecture de von Neumann | CPU + single memory for program and data + I/O. | 1 |
| **Wait status** | Statut de terminaison (codé) | Encoded integer from `system()`/`waitpid()`; decode with `WIFEXITED`, `WEXITSTATUS`. | 8 |
| **Watchpoint** | Point de surveillance | Debugger stops when a variable changes. | 5 |
| **Wildcard / glob** | Caractère joker / générique | `*`, `?`, `[ ]` expanded by the shell into file names. | 2 |

---

[← Home](README.md)
