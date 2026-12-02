# 📖 Glossary (English ↔ French)

[← Home](README.md) · [Cheatsheet](CHEATSHEET.md)

Every key term in this guide, with its **French** equivalent (handy if you study in French or read French documentation) and a one-sentence definition. The chapter number shows where it's explained.

| English | Français | Definition | Ch. |
|---------|----------|------------|-----|
| **Absolute path** | Chemin absolu | A path starting from the root `/`, e.g. `/home/alice/cv.pdf`. | 4 |
| **Allocation unit / cluster / block** | Unité d'allocation / bloc | The smallest chunk of disk space (usually 4 KB) a file can use. | 4 |
| **Argument** | Argument / paramètre | A value given to a command or script (`ls -l /etc`: `-l` and `/etc`). | 5, 8 |
| **Assembly language (ASM)** | Langage assembleur | Human-readable form of machine code, specific to one CPU family. | 2 |
| **Background job** | Tâche d'arrière-plan | A process started from the shell that runs without blocking it (`cmd &`). | 6 |
| **BIOS** | BIOS | Old firmware, the first program run at power-on; it starts the bootloader. | 1 |
| **Boot block** | Bloc d'amorçage | First block of a disk: partition positions and possibly the bootloader. | 4 |
| **Boot sequence** | Séquence d'amorçage / démarrage | Steps from power-on to a usable OS: firmware → bootloader → kernel → init. | 1 |
| **Bootloader** | Chargeur d'amorçage | Program that loads the kernel into RAM (e.g. GRUB). | 1 |
| **BSS** | BSS (Block Started by Symbol) | Memory segment holding uninitialised global variables. | 6 |
| **Child process** | Processus enfant | A process created by another process (its parent). | 6 |
| **CLI (Command-Line Interface)** | Interface en ligne de commande | A text interface where you type commands. | 1, 5 |
| **Compilation** | Compilation | Turning source code (C/C++) into machine code. | 2, 8 |
| **Concurrent access / race condition** | Accès concurrents | Bug where several threads use shared data at the same time. | 6 |
| **Critical section** | Section critique | Code that only one thread may run at a time. | 6 |
| **Current directory** | Répertoire courant | The directory you're in (`pwd`), written `.`. | 4 |
| **Daemon** | Démon / service | A background process providing a service (network, logs, web server…). | 7 |
| **Dependency** | Dépendance | A package another package needs in order to work. | 9 |
| **Device** | Périphérique | A piece of hardware (disk, keyboard, network card…). | 2 |
| **Device driver** | Pilote de périphérique | Kernel code that knows how to talk to a specific device. | 2 |
| **Directory / folder** | Répertoire / dossier | A special file mapping names to inode numbers. | 4 |
| **Dispatcher** | Répartiteur | Kernel part that gives CPU time to threads. | 2, 6 |
| **Distribution (distro)** | Distribution | A complete OS built on the Linux kernel (Ubuntu, Debian, Fedora…). | 1 |
| **Environment variable** | Variable d'environnement | A `KEY=value` pair passed from a parent process to its children. | 7 |
| **Executable / binary** | Exécutable / binaire | A file containing machine code that can be run. | 8 |
| **Exit code / return code** | Code de sortie / de retour | Number a program returns when it ends (0 = success). | 5, 8 |
| **File** | Fichier | Data + metadata stored on a storage device. | 4 |
| **File descriptor** | Descripteur de fichier | A number identifying an open stream: 0 stdin, 1 stdout, 2 stderr. | 5 |
| **Filesystem** | Système de fichiers | Superblock + inodes + data: how files are organised on a partition. | 4 |
| **Firmware** | Micrologiciel | Software stored in a chip on the hardware (BIOS, UEFI). | 1 |
| **Foreground job** | Tâche de premier plan | A process the shell waits for before you can type again. | 6 |
| **Fork** | Fork / duplication | A child process that is a copy of its parent. | 6 |
| **Format (filesystem type)** | Format | The type of a filesystem: ext4, NTFS, FAT32, APFS… | 4 |
| **GID (Group ID)** | Identifiant de groupe | Unique number of a group. | 3 |
| **Group** | Groupe | A set of users sharing permissions. | 3 |
| **GUI (Graphical User Interface)** | Interface graphique | Windows, icons, mouse. | 1 |
| **Hard link** | Lien physique | Another name pointing to the same inode. | 4 |
| **Hardware** | Matériel | The physical parts of a computer. | 1 |
| **Heap** | Tas | Dynamic memory allocated at runtime; must be freed manually. | 6 |
| **Home directory** | Répertoire personnel | A user's own directory (`/home/<user>`), written `~`. | 4 |
| **Inode (index node)** | Inode / nœud d'index | Structure storing a file's metadata and the list of its blocks. | 4 |
| **Interpreter** | Interpréteur | Program that runs a script line by line (bash, python, node). | 8 |
| **Interrupt** | Interruption | A signal from hardware to the kernel ("a key was pressed"). | 2 |
| **IPC (Inter-Process Communication)** | Communication inter-processus | Ways processes exchange data: signals, message queues, pipes, shared memory. | 2, 6 |
| **Job** | Tâche / job | A child process of the shell. | 6 |
| **Kernel** | Noyau | Core of the OS, between hardware and software. | 1, 2 |
| **Kernel module** | Module du noyau | Kernel code loaded at runtime (often a driver). | 2 |
| **Library** | Bibliothèque / librairie | Reusable compiled code (e.g. the C standard library). | 2 |
| **Linking** | Édition de liens | Combining object files and libraries into one executable. | 2, 8 |
| **Login / logout** | Connexion / déconnexion | Start / end of a session. | 3 |
| **Machine code** | Code machine | Raw bytes the CPU executes. | 2 |
| **Memory leak** | Fuite mémoire | Heap memory allocated but never freed. | 6 |
| **Message queue** | File d'attente de messages | IPC where the kernel queues messages between processes. | 6 |
| **Metadata** | Métadonnées | Data about data (size, owner, permissions, dates…). | 4 |
| **Microkernel** | Micro-noyau | Minimal kernel (IPC, virtual memory, scheduling); the rest runs outside it. | 2 |
| **Monolithic kernel** | Noyau monolithique | Kernel that also contains drivers, filesystems, etc. (Linux). | 2 |
| **Mount / unmount** | Monter / démonter | Attach / detach a filesystem to the directory tree. | 4 |
| **Mount point** | Point de montage | The directory where a filesystem is attached. | 4 |
| **Mutex** | Mutex / exclusion mutuelle | A lock allowing only one thread into a critical section. | 6 |
| **Non-volatile memory** | Mémoire non volatile / mémoire morte | Storage that keeps data without power (disk, ROM). | 1 |
| **Operating system (OS)** | Système d'exploitation (SE / OS) | Software layer between hardware and users/applications. | 1 |
| **Owner** | Propriétaire | The user a file belongs to. | 3 |
| **Package** | Paquet | Archive of files + metadata to install software. | 9 |
| **Package manager** | Gestionnaire de paquets | Tool that installs/removes/updates packages (apt, dnf…). | 9 |
| **Page / frame** | Page / cadre | Unit of memory (usually 4 KB) managed by the kernel. | 6 |
| **Parent directory** | Répertoire parent | The directory above the current one, written `..`. | 4 |
| **Partition** | Partition | A section of a disk holding one filesystem. | 4 |
| **Path** | Chemin | Location of a file in the tree. | 4 |
| **Permission / right** | Permission / droit | What a user can do with a file: read, write, execute. | 3 |
| **PID (Process ID)** | Identifiant de processus | Unique number of a process. | 6 |
| **Pipe** | Tube / pipe | Connects the stdout of one process to the stdin of another (`\|`). | 5, 6 |
| **POSIX** | POSIX | IEEE standard (1003) for Unix-like system interfaces and the shell. | 2 |
| **Priority / niceness** | Priorité | How much CPU time the scheduler gives a process (-20 … 19). | 6 |
| **Process** | Processus | A program running in memory. | 6 |
| **Program** | Programme | A set of instructions stored in a file. | 6 |
| **Prompt** | Invite de commande | The text before your cursor in the shell (`alice@pc:~$`). | 5 |
| **RAM** | Mémoire vive | Fast volatile memory. | 1, 6 |
| **Redirection** | Redirection | Sending a stream to/from a file (`>`, `2>`, `<`). | 5 |
| **Relative path** | Chemin relatif | A path starting from the current directory. | 4 |
| **Repository (repo)** | Dépôt | A source of installable packages. | 9 |
| **ROM** | Mémoire morte | Read-only, non-volatile memory holding firmware. | 1 |
| **Root (user)** | Root / superutilisateur | The administrator account, UID 0. | 3 |
| **Root directory** | Répertoire racine | The top of the tree, `/`. | 4 |
| **Round Robin** | Tourniquet | Scheduling where each process gets a CPU time slice in turn. | 6 |
| **Scheduler / scheduling** | Ordonnanceur / ordonnancement | The kernel part that shares CPU time between processes. | 2, 6 |
| **Script** | Script | A text file of commands run by an interpreter. | 8 |
| **Semaphore** | Sémaphore | A counter + queue controlling access to a critical section. | 6 |
| **Session** | Session | The time between login and logout. | 3 |
| **Shared memory (SHM)** | Mémoire partagée | Memory segment several processes can access. | 6 |
| **Shebang** | Shebang | First line `#!/path/to/interpreter` of a script. | 8 |
| **Shell** | Shell / interpréteur de commandes | The Unix command-line interpreter (sh, bash, zsh). | 5, 8 |
| **Signal** | Signal | A numeric message sent to a process (SIGTERM, SIGKILL…). | 6 |
| **Software** | Logiciel | Programs. | 1 |
| **Source code** | Code source | Human-written program text. | 2, 8 |
| **Stack** | Pile | Memory for function-local variables; freed automatically; limited (~8 MB). | 6 |
| **Stack overflow** | Dépassement de pile | Error when the stack limit is exceeded. | 6 |
| **Standard error (stderr)** | Sortie d'erreur standard | Stream 2: error messages. | 5 |
| **Standard input (stdin)** | Entrée standard | Stream 0: data in (keyboard by default). | 5 |
| **Standard output (stdout)** | Sortie standard | Stream 1: normal output (screen by default). | 5 |
| **Storage device** | Périphérique de stockage | Disk, SSD, USB stick… | 4 |
| **Superblock** | Superbloc | Block describing a filesystem (where the root inode is, sizes…). | 4 |
| **Superuser / administrator** | Super-utilisateur / administrateur | User with full rights (root). | 3 |
| **Swap** | Swap / espace d'échange | Disk area used as extra (slow) memory when RAM is full. | 6 |
| **Symbolic link (symlink)** | Lien symbolique | A file containing a path to another file. | 4 |
| **System call (syscall)** | Appel système | A request from a program to the kernel. | 2 |
| **Terminal** | Terminal | The window/program where you use the shell. | 5 |
| **Thread** | Thread / fil d'exécution | An execution flow inside a process, sharing its memory. | 6 |
| **UEFI** | UEFI | Modern firmware replacing BIOS. | 1 |
| **UID (User ID)** | Identifiant d'utilisateur | Unique number of a user. | 3 |
| **Unix-like** | Type Unix / UNIX-Like | An OS that behaves like Unix (Linux, macOS, BSD). | 1 |
| **User space / kernel space** | Espace utilisateur / espace noyau | Where normal programs run vs where the kernel runs. | 2 |
| **Utility (command)** | Utilitaire (commande) | A small program used from the shell (ls, cp, grep…). | 5 |
| **VFS (Virtual File System)** | Système de fichiers virtuel | Kernel layer giving one interface and one tree for all filesystems. | 4 |
| **Virtual memory** | Mémoire virtuelle | The private, contiguous address space the kernel gives each process. | 2, 6 |
| **Volatile memory** | Mémoire volatile / mémoire vive | Memory that loses data without power (RAM). | 1, 6 |

---

## Quick French → English for common course words

| Français | English |
|----------|---------|
| Système d'exploitation (SE) | Operating system (OS) |
| Noyau | Kernel |
| Pilote | Driver |
| Chargeur d'amorçage | Bootloader |
| Amorçage / démarrage | Boot |
| Mémoire vive / volatile | RAM / volatile memory |
| Mémoire morte / non volatile | ROM / non-volatile memory |
| Répertoire / dossier | Directory / folder |
| Fichier | File |
| Lien physique / symbolique | Hard link / symbolic link |
| Monter / démonter | Mount / unmount |
| Droits / permissions | Rights / permissions |
| Propriétaire | Owner |
| Utilisateur / groupe | User / group |
| Ordonnanceur | Scheduler |
| Pile / tas | Stack / heap |
| Tube | Pipe |
| Fil d'exécution | Thread |
| Processus enfant / parent | Child / parent process |
| Tâche (de premier plan / d'arrière-plan) | Job (foreground / background) |
| Entrée / sortie standard | Standard input / output |
| Paquet / dépôt | Package / repository |
| Gestionnaire de paquets | Package manager |
| Appel système | System call |
| Interpréteur de commandes | Shell / command interpreter |

---

[← Home](README.md) · [Cheatsheet](CHEATSHEET.md)
