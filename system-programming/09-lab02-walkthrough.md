# 9. Lab 2 walkthrough: general functions

[← Previous: A program's environment in C](08-program-environment-in-c.md) · [Home](README.md) · [Next: Files, inodes and links →](10-files-inodes-links.md)

Every question of Lab 2, answered and explained. Commands and outputs were run on Ubuntu (dash as `/bin/sh`, bash 5.3, GCC 15, GDB 17).

**Lab idea:** put each **shell** notion side by side with its **C** equivalent: parameters, environment variables, launching commands, exit statuses and errors. References are **POSIX.1-2024**.

| Part | Topic | Background chapter | Files to hand in |
|------|-------|--------------------|------------------|
| 1–2 | Objectives, reminders: read the shell-script handout | [Chapter 7](07-shell-scripting.md) | |
| 3 | Back to Lab 1: debug a classmate's program | [Chapter 5](05-debugging-gdb.md) | `part-3_NAME.c` |
| 4 | Accessing the environment: parameters and variables | [Ch. 7 §7.3–7.5](07-shell-scripting.md#73-variables), [Ch. 8 §8.1–8.2](08-program-environment-in-c.md#81-arguments-argc-and-argv) | `part-4_NAME.sh` |
| 5 | Launching a shell command from C | [Ch. 8 §8.3–8.4](08-program-environment-in-c.md#83-running-a-shell-command-system) | `part-5_NAME.c` |
| 6 | Error handling in shell and C, GDB | [Ch. 7 §7.9](07-shell-scripting.md#79-error-handling-exit-status-stderr-set--e-pipefail), [Ch. 8 §8.5](08-program-environment-in-c.md#85-errors-return-values-errno-strerror-perror) | `part-6_NAME.c` |

All the solutions are in [`code/lab02/`](code/lab02/):

| Lab file | Solution here |
|----------|---------------|
| `part-3_NAME.c` | [`sentence2words_fixed.c`](code/lab02/sentence2words_fixed.c) |
| `part-4_NAME.sh` | [`filetype.sh`](code/lab02/filetype.sh) |
| `part-5_NAME.c` | [`system_status.c`](code/lab02/system_status.c) |
| `part-6_NAME.c` | [`env_lookup.c`](code/lab02/env_lookup.c) |
| Examples from the sheet | [`args.c`](code/lab02/args.c), [`getenv_demo.c`](code/lab02/getenv_demo.c), [`print_environ.c`](code/lab02/print_environ.c), [`errno_demo.c`](code/lab02/errno_demo.c), [`nb_users.sh`](code/lab02/nb_users.sh), [`popen_count.c`](code/lab02/popen_count.c) |

---

## Part 3: Back to Lab 1, debugging a classmate's program

A classmate handed in a `sentence2words` that **doesn't even compile**. Find and explain every error.

### Level 1: it doesn't compile

```bash
$ gcc -Wall -Wextra -g -o fail sentence2words-failed.c
sentence2words-failed.c:35:19: error: implicit declaration of function 'malloc'
sentence2words-failed.c:47:9: error: expected expression before 'if'
sentence2words-failed.c:52:10: error: expected ';' before '}' token
sentence2words-failed.c:55:5: error: conflicting types for 'affichetableau'; have 'int()'
sentence2words-failed.c:57:5: error: expected identifier or '(' before 'return'
...
```

| # | Line | Error | Fix |
|---|------|-------|-----|
| 1 | 46 | `while (…)` followed by **`(`** instead of **`{`** | `{`. Every following error (47, 52, 55, 57) is a **cascade** of this one: the parser is lost, so it reads `affichetableau(…)` as a new declaration. **Fix the first error first**, then recompile. |
| 2 | 35 | `malloc` used without **`#include <stdlib.h>`** | Add the include. Without a prototype, C assumes `malloc` returns `int`, which truncates 64-bit pointers. Modern GCC makes this an error. |

### Level 2: warnings that are real bugs

| # | Line | Warning | Problem |
|---|------|---------|---------|
| 3 | 10 | `format '%s' expects 'char *', but argument has type 'int'` | `sentence[i][j]` is **one `char`**. `%s` reads it as an **address** → crash. Use `%c` for a char, or better `%s` with `sentence[i]` for the whole word. |
| 4 | 24 | `comparison of integer expressions of different signedness` | `int i` vs `size_t strlen()`. Harmless here, but use `size_t i`. Calling `strlen` at **every** turn of the loop is also wasteful. |

### Level 3: logic errors (it compiles, it's still wrong)

| # | Error | Effect |
|---|-------|--------|
| 5 | **`scanf("%s", …)` stops at the first space** | `"batman est trop fort"` → only `"batman"` is read. Use `fgets(sentence, sizeof sentence, stdin)`. |
| 6 | **Words are counted by counting spaces** | 4 words have 3 spaces → `word` = 3. One word → `word = 0` → `malloc(0)`. Count the **last** word too (`word++` after the loop), or better count the **starts** of words. |
| 7 | **`max` never includes the last word** | `max` is only updated **on a space**. If the last word is the longest, its block is too small. |
| 8 | **No room for `'\0'`** | Each word gets `max` bytes, but a word of `max` letters needs `max + 1`. |
| 9 | **`while (sentence[i++] != '\0')` then uses `sentence[i]`** | `i` was already incremented: the loop **tests one character and copies the next**. The **first letter is lost**. |
| 10 | **`fgets` keeps the `'\n'`** | It ends up inside the last word. Strip it: `sentence[strcspn(sentence, "\n")] = '\0';` |
| 11 | **`affichetableau` prints `max` characters of every word** | It goes past the `'\0'` of short words and prints **uninitialised** bytes. Print each word with `%s`. |
| 12 | **Several spaces in a row** | They create empty words and break the count. |
| 13 | **Nothing is `free`d** | Memory leak: free each word, **then** the array ([Lab 1 §6](06-lab01-walkthrough.md)). |

### 🔍 Review of the handed-in fix (`part-3_ADJAKOTAN.c`)

The submitted version fixes **1, 2, 3, 5 and 6** (with `fgets`, `%c` and `word++` after the loop), and the explanation is correct for those. It now compiles, but **7 to 13 are still there**, and it crashes on simple input. AddressSanitizer shows it immediately:

```bash
$ gcc -g -fsanitize=address,undefined -o p3 part-3_ADJAKOTAN.c
$ echo "hi batman" | ./p3
==20903==ERROR: AddressSanitizer: heap-buffer-overflow
WRITE of size 1 at 0x6f78b21e0052 thread T0
    #0 in main part-3_ADJAKOTAN.c:48                  ← words[j][k++]=sentence[i];
0x6f78b21e0052 is located 0 bytes after 2-byte region
allocated by thread T0 here:
    #1 in main part-3_ADJAKOTAN.c:39                  ← malloc(sizeof(char)*max)
```

`max` = 2 (from "hi", the only word followed by a space). "batman" is then written into a 2-byte block. Without ASan the program doesn't crash, but the output shows the other bugs:

```bash
$ echo "batman est trop fort" | ./p3 | od -c       # od -c shows invisible bytes
a \n t \n m \n a \n n \n \0 \n         ← "b" lost (bug 9), then a '\0' printed (bug 11)
e \n s \n t \n \0 \n \0 \n \0 \n       ← 3 garbage bytes after "est"
t \n r \n o \n p \n \0 \n \0 \n
f \n o \n r \n t \n \n \n \0 \n        ← the '\n' from fgets is inside "fort" (bug 10)
```

> 💡 **Lesson:** "it compiles and prints something" isn't "it works". Test with **several inputs** (one word, longest word last, double spaces, empty line), and run under **`-fsanitize=address`** or **Valgrind**.

### The corrected program

[`sentence2words_fixed.c`](code/lab02/sentence2words_fixed.c) works in two passes. The key parts:

```c
if (fgets(sentence, sizeof sentence, stdin) == NULL) { ... }   /* bug 5: read the whole line */
sentence[strcspn(sentence, "\n")] = '\0';                      /* bug 10: drop the '\n' */

/* Pass 1: count word STARTS: a non-space at the beginning or after a space (bugs 6, 12) */
for (size_t i = 0; sentence[i] != '\0'; i++)
    if (sentence[i] != ' ' && (i == 0 || sentence[i - 1] == ' '))
        nbWords++;

/* Pass 2: give each word exactly len + 1 bytes (bugs 7, 8, 9) */
for (int w = 0; w < nbWords; w++) {
    while (sentence[i] == ' ') i++;                /* skip spaces */
    size_t len = strcspn(&sentence[i], " ");       /* length up to the next space */
    words[w] = malloc(len + 1);                    /* + 1 for '\0', checked for NULL */
    memcpy(words[w], &sentence[i], len);
    words[w][len] = '\0';
    i += len;
}

printf("word %d: \"%s\"\n", i + 1, words[i]);       /* bug 11: %s stops at '\0' */
freeWords(words, nbWords);                          /* bug 13 */
```

```bash
$ make check             # rebuilds it with AddressSanitizer and tries tricky input
printf '  batman   is  really strong  \n' | ./s2w_asan
Enter your sentence: word 1: "batman"
word 2: "is"
word 3: "really"
word 4: "strong"
printf '\n' | ./s2w_asan
Enter your sentence: No words.
```

ASan reports nothing, with leading, trailing and repeated spaces, and with an empty line.

---

## Part 4: Accessing the environment

A program's **environment** = the **parameters** it receives + the **variables** of the shell that launched it (the **exported** ones, inherited by every descendant).

### Part 4: Parameters

**In shell.** Write a script that tests its argument: directory → "XXX : is a directory", regular file → "XXX : is a file", otherwise an error message.

```sh
#!/bin/sh
# filetype.sh
if [ $# -ne 1 ]; then
    echo "Usage: $0 PATH" >&2
    exit 2
fi

if [ -d "$1" ]; then
    echo "$1 : is a directory"
elif [ -f "$1" ]; then
    echo "$1 : is a file"
else
    echo "$1 : does not exist or is another type (device, socket...)" >&2
    exit 1
fi
```

```bash
$ ./filetype.sh /etc
/etc : is a directory
$ ./filetype.sh /etc/passwd
/etc/passwd : is a file
$ ./filetype.sh /dev/null; echo $?
/dev/null : does not exist or is another type (device, socket...)
1
$ ./filetype.sh; echo $?
Usage: ./filetype.sh PATH
2
$ ./filetype.sh "my dir"
my dir : is a directory
```

#### 🔍 Review of the handed-in script (`part-4_ADJAKOTAN.sh`)

The logic (0 arguments / too many / `-d` / `-f` / else) is right. Three things to improve:

1. **`$1` isn't quoted.** It breaks on a name with a space:
   ```bash
   $ ./part-4_ADJAKOTAN.sh "my dir"
   ./part-4_ADJAKOTAN.sh: 8: test: my: unexpected operator
   ./part-4_ADJAKOTAN.sh: 10: [: my: unexpected operator
   Le fichier n'existe pas ou est d'un autre type
   ```
   `test -d my dir` receives 3 words. Write `"$1"`. ([Ch. 7 §7.6](07-shell-scripting.md#76-quoting-neutralising-special-characters))
2. **Errors go to stdout with status 0.** Send them to stderr (`>&2`) and `exit` with a non-zero code, so a calling script can test `$?`.
3. Details: the typo "repectoire"; the output format asked for is `"XXX : est un répertoire"`; and mixing `test` and `[ ]` in one script is legal but less readable.

**In C.** `main` receives the parameters ([Ch. 8 §8.1](08-program-environment-in-c.md#81-arguments-argc-and-argv)). Running the sheet's example with 3 parameters ([`args.c`](code/lab02/args.c) also lists them):

```bash
$ ./args one "two words" 3
My name is ./args and I was sent 3 parameters
argv[0] = "./args"
argv[1] = "one"
argv[2] = "two words"
argv[3] = "3"
argv[4] = (nil) (always NULL)
```

### Part 4: Environment variables

**In shell.**

| Question | Answer |
|----------|--------|
| Commands that list the environment variables | **`printenv`** or **`env`** (exported variables only). `set` lists **all** shell variables, exported or not, plus functions. |
| Create `ECOLE` = `esiea` and display it | `ECOLE="esiea"` then `echo $ECOLE` |
| A script that displays it | `ecole.sh` containing `#!/bin/sh` and `echo "ECOLE = $ECOLE"` |
| What makes it known to the script? | **`export ECOLE`**. A script runs in a **child process**, which only inherits **exported** variables. |

```bash
$ ECOLE="esiea"
$ echo $ECOLE
esiea
$ ./ecole.sh
ECOLE =                    ← not exported: the child doesn't see it
$ export ECOLE
$ ./ecole.sh
ECOLE = esiea
$ ECOLE=other ./ecole.sh   # one-shot export, for this command only
ECOLE = other
```

To keep it in every new terminal, add `export ECOLE=esiea` to `~/.bashrc` ([Foundations ch. 7](../linux-systems-foundations/07-environment-variables.md)).

**In C.** `getenv()` reads one variable ([Ch. 8 §8.2](08-program-environment-in-c.md#82-environment-variables)). Running the sheet's `PATH` example ([`getenv_demo.c`](code/lab02/getenv_demo.c) also tests `ECOLE` and `NULL`):

```bash
$ ./getenv_demo
PATH = /usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/snap/bin
ECOLE is not set
$ export ECOLE=esiea; ./getenv_demo
PATH = /usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/snap/bin
ECOLE = esiea
```

`extern char **environ` exposes the whole list ([`print_environ.c`](code/lab02/print_environ.c)):

```bash
$ ./print_environ | head -3
0 :	SHELL=/bin/bash
1 :	SESSION_MANAGER=local/...
2 :	QT_ACCESSIBILITY=1
```

---

## Part 5: Launching a shell command

**In shell.** Number of environment variables:

```bash
$ printenv | wc -l
53                 ← your number depends on your session (53 in the report, 98 on the test machine)
```

> ⚠️ `wc -l` counts **lines**, not variables. A value containing a newline (bash exported functions `BASH_FUNC_…`, some IDE terminals) is counted several times. For an exact count, count `environ` in C (part 6), or use `env -0 | tr -cd '\0' | wc -c` (counts the NUL separators).

**In C.** The sheet's example: `int status = system("date");`

**What does `status` represent?** It's the **termination status** of the shell that `system()` started to run the command. It isn't the command's output, and it isn't directly the exit code. It's a **wait status** to decode with the `<sys/wait.h>` macros:

- `-1`: the child process couldn't be created;
- `WIFEXITED(status)` → `WEXITSTATUS(status)` = the **exit code** of the command (0 = success, **127** = command not found);
- `WIFSIGNALED(status)` → `WTERMSIG(status)` = the signal that killed it.

On Linux, exit code `n` gives `status = n × 256`. So for `date`, which succeeds, `status = 0`.

> 🔍 The report answers *"the result of executing the command `date`"*. That's too vague: "result" suggests the printed date. Say **"the termination status (wait status) of the shell; its exit code is `WEXITSTATUS(status)`"**.

**Program: number of variables + status.** The handed-in `part-5` is correct and minimal:

```c
int status = system("printenv | wc -l");
printf("status = %d\n", status);
```

[`system_status.c`](code/lab02/system_status.c) goes further: it checks `-1`, calls `fflush` before the child writes, and **decodes** the status. You can also pass it any command to see the encoding:

```bash
$ ./system_status
Running: printenv | wc -l
98
raw status = 0 (0x0000)
shell exited normally, exit code = 0

$ ./system_status "exit 3"
raw status = 768 (0x0300)
shell exited normally, exit code = 3

$ ./system_status nosuchcmd
sh: 1: nosuchcmd: not found
raw status = 32512 (0x7f00)
shell exited normally, exit code = 127 (127: command not found)
```

The sheet warns that it's often better to **recode the feature in C** than to call `system()` (extra shell, parsing, substitutions, process creation, little control, **injection** risk with untrusted input). Counting variables is a good example: part 6 does it with a simple loop over `environ`. See [Ch. 8 §8.3](08-program-environment-in-c.md#why-avoid-system-in-real-programs).

---

## Part 6: Error handling

### In shell

The sheet's script, [`nb_users.sh`](code/lab02/nb_users.sh). It deliberately reads `/etc/password` instead of `/etc/passwd`. I added one `echo` to show the pipeline's status:

```bash
NB_USERS=$(cat /etc/password | wc -l)
echo "pipeline exit status: $?"
if [ "$NB_USERS" -gt 0 ]; then ...
```

| Run | Output |
|-----|--------|
| **Without** redirection: `./nb_users.sh` | `cat: /etc/password: No such file or directory`<br>`pipeline exit status: 0`<br>`an error must have occurred` |
| **With** redirection: `./nb_users.sh 2>/dev/null` | `pipeline exit status: 0`<br>`an error must have occurred` |
| With `2>>errors.log` | Same as above; the `cat:` line is appended to `errors.log` |

> 🔍 In the report, both result boxes are titled *"Résultat d'exécution **sans** redirection"*. The second one is **with** redirection (`2>/dev/null`). The content is right, only the title is wrong.

**Execution trace:** `bash -x ./nb_users.sh` (or `set -x` inside the script):

```
++ cat /etc/password
++ wc -l
cat: /etc/password: No such file or directory
+ NB_USERS=0
+ echo 'pipeline exit status: 0'
pipeline exit status: 0
+ '[' 0 -gt 0 ']'
+ echo 'an error must have occurred'
an error must have occurred
```

**What happens when `cat` fails in the pipeline?** `cat` prints its error on **stderr** and writes **nothing** on stdout, then exits with status 1. `wc -l` reads an **empty** input, prints `0`, and succeeds. The script **continues**: it doesn't stop on errors.

**What is the pipeline's exit status?** By default, the status of the **last** command (`wc`), so **0**. The failure of `cat` is invisible.

**With and without `pipefail`:**

```bash
$ bash -o pipefail ./nb_users.sh
cat: /etc/password: No such file or directory
pipeline exit status: 1
an error must have occurred
```

The **display is the same**: `wc` still prints `0`, so the `if` still goes to the `else`. Only the **status** changes, from 0 to **1** (the status of the rightmost command that failed). That's what allows a check: `NB=$(cat … | wc -l) || { echo "cannot read" >&2; exit 1; }`. The report's answers to these questions are correct.

### In C

Testing the sheet's two examples, both in [`errno_demo.c`](code/lab02/errno_demo.c):

```bash
$ ./errno_demo
Error number : 2 (ENOENT)
Description  : No such file or directory            ← printf + strerror(errno)
/etc/password: No such file or directory            ← perror(path)
$ ./errno_demo /etc/shadow
Error number : 13 (EACCES)
Description  : Permission denied
/etc/shadow: Permission denied
```

`fopen` returns `NULL` and sets `errno`. `strerror(errno)` turns the number into text; `perror()` prints your text + `": "` + that message on **stderr**. Good practice: **test the return value of every call**.

### Program: count the variables and look one up with `environ`

Requirements: display the number of variables; take a variable name as parameter; search `environ`; display its value or a message if it doesn't exist.

```c
/* env_lookup.c (extract) */
extern char **environ;

int nb = 0;
while (environ[nb] != NULL)          /* count: walk to the NULL terminator */
    nb++;
printf("Number of environment variables: %d\n", nb);

if (argc != 2) {
    fprintf(stderr, "Usage: %s VARIABLE_NAME\n", argv[0]);
    return 2;
}

const char *name = argv[1];
size_t len = strlen(name);
for (int i = 0; environ[i] != NULL; i++) {
    if (strncmp(environ[i], name, len) == 0 && environ[i][len] == '=') {   /* "NAME=" exactly */
        printf("%s = %s (entry #%d)\n", name, environ[i] + len + 1, i);
        return 0;
    }
}
printf("Variable '%s' does not exist.\n", name);
return 1;
```

```bash
$ env -i HOME=/home/me LANG=C ./env_lookup HOME
Number of environment variables: 2
HOME = /home/me (entry #0)
$ env -i HOMEBREW=x ./env_lookup HOME; echo $?
Number of environment variables: 1
Variable 'HOME' does not exist.          ← "HOMEBREW" starts with "HOME" but isn't "HOME="
1
```

The `environ[i][len] == '='` test matters: without it, `HOME` would match `HOMEBREW=x`.

#### 🔍 Review of the handed-in program (`part-6_ADJAKOTAN.c`)

The search part is good (it has the `[len] == '='` check). The **count** is the problem: it gets `nb` from **`popen("printenv | wc -l")`**, then loops `for (i = 0; i < nb; i++)` over `environ`. That assumes the shell's line count equals the number of entries in `environ`. It usually does, but not always:

```bash
$ env -i ./part-6 HOME                          # empty environment
Segmentation fault (core dumped)
$ env X="$(printf 'a\nb\nc')" ./part-6 NOPE     # one variable whose value has 2 newlines
Segmentation fault (core dumped)
```

- With `env -i`, `environ` has **0** entries. But `popen` runs `/bin/sh`, and **dash adds `PWD`** to its own environment, so `printenv` prints 1 line. The loop reads `environ[0]`, which is `NULL`, and `strncmp(NULL, …)` crashes.
- A value containing newlines is **1 variable** but **3 lines**, so `nb` is 2 too high: same out-of-bounds read.

**Fix:** count by walking `environ` to its `NULL`, and loop on `environ[i] != NULL`, never on a number that came from somewhere else. It's also simpler: no extra shell, no `popen`. Minor points: `return -1` becomes exit status **255** (use 1 or 2), and the `argc` check is better placed **before** any work.

### GDB: step through and show the 10th variable

```bash
$ gcc -Wall -Wextra -g -o env_lookup env_lookup.c
$ gdb -q --args ./env_lookup ECOLE
(gdb) list 30,35
30	    size_t len = strlen(name);
31
32	    for (int i = 0; environ[i] != NULL; i++) {
33	        if (strncmp(environ[i], name, len) == 0 && environ[i][len] == '=') {
34	            printf("%s = %s (entry #%d)\n", name, environ[i] + len + 1, i);
35	            return 0;
(gdb) break 33
Breakpoint 1 at 0x125b: file env_lookup.c, line 33.
(gdb) run
Number of environment variables: 12
Breakpoint 1, main (argc=2, argv=0x7fffffffec48) at env_lookup.c:33
(gdb) display i
1: i = 0
(gdb) display environ[i]
2: environ[i] = 0x7fffffffeeba "SHELL=/bin/bash"
(gdb) continue                      ← each continue = one more turn of the loop
1: i = 1
2: environ[i] = 0x7fffffffeeca "HISTSIZE=1000"
(gdb) continue 8                    ← "ignore this breakpoint 7 more times": jump to i = 9
1: i = 9
2: environ[i] = 0x7fffffffef73 "SHLVL=0"           ← the 10th variable (index 9)
(gdb) print environ[9]              ← or directly, without looping
$1 = 0x7fffffffef73 "SHLVL=0"
(gdb) print *environ@12             ← the first 12 entries at once
$2 = {0x7fffffffeeba "SHELL=/bin/bash", 0x7fffffffeeca "HISTSIZE=1000", 0x7fffffffeed8 "EDITOR=vim", ...}
```

- `display expr` re-prints `expr` **at every stop**: the right tool to "follow" `environ[i]` while stepping.
- The **10th** variable is **`environ[9]`**: indexes start at 0.
- `*environ@12` = "12 consecutive elements starting at `*environ`" ([Ch. 5](05-debugging-gdb.md)).

> 💡 GDB runs the program with **its own** copy of the environment, and adds `LINES` and `COLUMNS`. The count in GDB can therefore differ from the one in the terminal. `show environment` lists it; `unset environment LINES` removes a variable.

---

## What to remember from Lab 2

- 🧾 A program's environment = **`argv`** (the words the shell built) + **`environ`** (the **exported** variables, copied) + its **exit status** (`return` → `$?`).
- 📤 `export` → visible in **children**, never in the parent. `VAR=x cmd` = for one command.
- 🔎 `getenv()` for one variable (check **`NULL`**); `environ` to walk them all, until **`NULL`**.
- 🐚 `system()` = `/bin/sh -c`, returns a **wait status** → `WIFEXITED` / `WEXITSTATUS` (127 = not found). Prefer real C over a shell call.
- 🚦 A pipeline's status = the **last** command's, unless **`set -o pipefail`**. Errors go to **stderr** (`2>`, `>&2`).
- 🧯 Failure = `-1`/`NULL` + **`errno`** → `perror()` / `strerror()`. **Test every return value.**
- 🧪 "Compiles and prints something" ≠ "works": test edge cases, use **`-fsanitize=address`** and GDB.

---

[← Previous: A program's environment in C](08-program-environment-in-c.md) · [Home](README.md) · [Next: Files, inodes and links →](10-files-inodes-links.md)
