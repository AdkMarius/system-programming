# 3. The vi / Vim editor

[← Previous: Linux commands essentials](02-linux-commands-essentials.md) · [Home](README.md) · [Next: From C source to executable →](04-compilation-pipeline.md)

## TL;DR

- **vi** (pronounced "vee-eye") is on **every** Unix/Linux system, even when there's no GUI or you're connected through SSH. On Linux, `vi` is actually **Vim** (*Vi IMproved*).
- It has **modes**. You start in **Normal (command) mode**, where keys are commands. Press **`i`** to type text and **`Esc`** to go back.
- **Save and quit:** `Esc` then `:wq` (or `ZZ`). **Quit without saving:** `Esc` then `:q!`.
- Commands combine: **[count] + action + motion**. `3dd` deletes 3 lines, `dw` deletes a word, `y$` copies to the end of the line.
- Practise with **`vimtutor`**, a 30-minute interactive tutorial already installed with Vim.

---

## 3.1 Why learn vi?

- It's the **only editor guaranteed** to be on every Unix/Linux machine.
- It works in a **pure text terminal**: through SSH, in a broken system without a GUI, in a Docker container.
- **No mouse needed**: everything is done from the keyboard, which is very fast once learned.
- Admins use it to edit **config files** and write **scripts**. Programmers use it for its powerful editing commands.
- In this course **IDEs are not allowed**: you edit with vi/Vim, Emacs or gedit, and compile and debug by hand.

> 🆘 **Stuck in vi?** Press `Esc` twice, then type `:q!` and Enter. You're out (changes discarded).

---

## 3.2 Starting vi

```bash
vi file.c               # open (or create) file.c
vi -R file.c            # read-only
vi +25 file.c           # open with the cursor on line 25 (handy after a compiler error)
vi +/main file.c        # open on the first line containing "main"
vi -r                   # list recovery (swap) files after a crash
vi -r file.c            # recover file.c after a crash
vimtutor                # interactive tutorial ⭐
```

- If the file exists, it's loaded into a **buffer** (a copy in memory) and the cursor sits at the start.
- If it doesn't exist, you see an empty page where each empty line shows **`~`**.
- **Nothing is written to disk until you save** (`:w`). Saving overwrites the old file with the buffer.

> ⚠️ **Swap files:** while you edit `file.c`, Vim keeps a hidden `.file.c.swp`. If you see "*Found a swap file*", either the file is **open somewhere else**, or Vim **crashed** earlier. Close the other copy, or recover with `vi -r file.c`, then delete the `.swp` file.

---

## 3.3 The modes

```mermaid
stateDiagram-v2
    [*] --> Normal: vi file
    Normal --> Insert: i a o I A O
    Insert --> Normal: Esc
    Normal --> CommandLine: colon
    CommandLine --> Normal: Enter / Esc
    Normal --> Visual: v V Ctrl+v
    Visual --> Normal: Esc
    Normal --> Replace: R
    Replace --> Normal: Esc
    CommandLine --> [*]: wq / q!
```

| Mode | What keys do | Bottom of the screen shows |
|------|--------------|----------------------------|
| **Normal** (command) | Each key is a **command** (`x` deletes, `dd` cuts a line…) | Nothing |
| **Insert** | Keys **type text** | `-- INSERT --` |
| **Command-line** ("ex" commands) | Type a command after `:` (`:w`, `:q`, `:s/…`) | `:` and your command |
| **Visual** (Vim) | Select text, then act on it | `-- VISUAL --` |
| **Replace** | Typing **overwrites** characters | `-- REPLACE --` |

**Golden rule:** when in doubt, press **`Esc`**. It always brings you back to Normal mode (if you're already there, Vim just beeps).

> vi is **case-sensitive**: `o` and `O`, `p` and `P`, `u` and `U` are different commands. Watch out for Caps Lock!

### First session

```
$ vi welcome.txt
~                            ← empty file, Normal mode
"welcome.txt" [New]
i                            ← press i → -- INSERT --
Hello vi!                    ← type text
<Esc>                        ← back to Normal mode
:w                           ← save → "welcome.txt" 1L, 10B written
ZZ                           ← save & quit (capital Z twice)
```

---

## 3.4 Moving the cursor (Normal mode)

| Key | Moves |
|-----|-------|
| `h` `j` `k` `l` (or arrows) | ← ↓ ↑ → |
| `w` / `b` / `e` | Next word start / previous word start / end of word |
| `W` `B` `E` | Same, ignoring punctuation (word = separated by spaces) |
| `0` / `^` / `$` | Start of line / first non-blank / end of line |
| `+` / `-` (or `Enter`) | Start of next / previous line |
| `H` / `M` / `L` | Top / middle / bottom of the **screen** |
| `gg` / `G` | First / last line of the **file** |
| `:42` or `42G` | Go to line 42 ⭐ (after a compiler error) |
| `Ctrl+F` / `Ctrl+B` (or PgDn/PgUp) | Page forward / back |
| `Ctrl+D` / `Ctrl+U` | Half page down / up |
| `%` | Jump to the **matching** `( )`, `{ }`, `[ ]` ⭐ (find a missing brace) |
| `Ctrl+G` | Show file name, current line, total lines, % |

> 💡 A **count** repeats a motion: `5j` = down 5 lines, `3w` = forward 3 words.

---

## 3.5 Entering Insert mode

| Key | Inserts… |
|-----|----------|
| `i` | **Before** the cursor |
| `a` | **After** the cursor (*append*) |
| `I` | At the **start** of the line |
| `A` | At the **end** of the line |
| `o` | On a **new line below** (*open*) |
| `O` | On a **new line above** |
| `Esc` | Leave Insert mode |

---

## 3.6 Deleting (= cutting)

Everything deleted goes into a **register** (clipboard), so you can paste it with `p`.

| Command | Deletes |
|---------|---------|
| `x` / `5x` | Character under the cursor / 5 characters |
| `X` | Character **before** the cursor |
| `dd` / `3dd` | Current line / 3 lines |
| `dw` / `3dw` | To the start of the next word / 3 words |
| `db` | To the start of the previous word |
| `d$` or `D` | From the cursor to the **end of the line** |
| `d0` | From the cursor to the **start of the line** |
| `dG` | From the current line to the **end of the file** |
| `dgg` | From the current line to the **start of the file** |
| `d/text` + Enter | Up to the next occurrence of "text" |
| `s` / `3s` | Delete 1 / 3 characters **and** enter Insert mode |

### The grammar of vi

Most commands follow **`[count] operator motion`**:

| Operator | | Motion | | Result |
|----------|---|--------|---|--------|
| `d` delete | + | `w` word | = | `dw` delete a word |
| `c` change | + | `$` end of line | = | `c$` replace to end of line |
| `y` yank (copy) | + | `}` paragraph | = | `y}` copy a paragraph |
| `>` indent | + | `G` end of file | = | `>G` indent to the end |

Doubling the operator acts on the **whole line**: `dd`, `cc`, `yy`, `>>`.

---

## 3.7 Replacing / changing

| Command | Effect |
|---------|--------|
| `r` + char | Replace **one** character |
| `R` | Replace mode: overwrite until `Esc` |
| `cw` + text + `Esc` | **Change word** from the cursor |
| `cc` | Change the whole line |
| `c$` / `C` | Change to the end of the line |
| `c0` | Change to the start of the line |
| `cf` + char | Change up to (and including) that character on the line |
| `~` | Toggle upper/lower case of the character |
| `J` | **Join** the next line to this one |

---

## 3.8 Copy & paste

| Command | Effect |
|---------|--------|
| `yy` / `3yy` | Copy (*yank*) the line / 3 lines |
| `yw` / `y$` | Copy a word / to the end of the line |
| `p` | Paste **after** the cursor (or below, for lines) |
| `P` | Paste **before** the cursor (or above) |
| `:15,17m23` | **Move** lines 15–17 after line 23 |
| `:10,18co25` | **Copy** lines 10–18 after line 25 |

**Named registers:** 26 lettered registers (`a`–`z`) let you keep several clips:

| Command | Effect |
|---------|--------|
| `"ayy` | Copy the line into register `a` |
| `"bdd` | Cut the line into register `b` |
| `"ap` / `"bP` | Paste register `a` after / register `b` before |
| `:reg` | Show all registers (Vim) |

**Visual mode (Vim)**, the easy way to select:

| Key | Selects |
|-----|---------|
| `v` | Characters |
| `V` | Whole lines |
| `Ctrl+v` | A rectangular block (columns) |

Then press `y` (copy), `d` (cut), `>` (indent) or `~` (toggle case).

---

## 3.9 Undo / redo

| Command | Effect |
|---------|--------|
| `u` | Undo the last change (repeat for more in Vim) |
| `Ctrl+R` | Redo (Vim) |
| `U` | Undo all changes on the current line |
| `.` | **Repeat** the last change ⭐ |

---

## 3.10 Search

| Command | Effect |
|---------|--------|
| `/text` + Enter | Search **forward** |
| `?text` + Enter | Search **backward** |
| `n` / `N` | Next / previous match (same / opposite direction) |
| `*` / `#` | Search the word under the cursor forward / backward |

Searches use **regular expressions**:

| Pattern | Finds |
|---------|-------|
| `/[dD]e` | `de` or `De` |
| `/[A-Z]e` | An uppercase letter followed by `e` |
| `/[^a-z]` | Any character that is **not** a lowercase letter |
| `/.oto` | Any character + `oto` (`moto`, `photo`…) |
| `/o*to` | Zero or more `o` + `to` |
| `/^int` | `int` at the **start** of a line |
| `/;$` | `;` at the **end** of a line |
| `/a\*` | A literal `a*` (`\` cancels the special meaning) |

---

## 3.11 Search & replace

```
:[range]s/old/new/[flags]
```

| Command | Replaces |
|---------|----------|
| `:s/foo/bar/` | First `foo` on the **current line** |
| `:s/foo/bar/g` | All `foo` on the current line (`g` = global) |
| `:%s/foo/bar/g` | All `foo` in the **whole file** (`%` = every line) ⭐ |
| `:%s/foo/bar/gc` | Same, **asking for confirmation** each time (`c`) |
| `:10,20s/foo/bar/g` | Lines 10 to 20 |
| `:.,$s/foo/bar/g` | From the current line (`.`) to the end (`$`) |
| `:%s/\s\+$//` | Remove trailing spaces |

---

## 3.12 Files, saving, quitting ("ex" commands)

| Command | Effect |
|---------|--------|
| `:w` | **Save** |
| `:w newname.c` | Save as… |
| `:w!` | Force save (e.g. read-only file you own) |
| `:10,20w part.c` | Write lines 10–20 to `part.c` |
| `:10,20w >> part.c` | Append lines 10–20 to `part.c` |
| `:q` | **Quit** (refuses if there are unsaved changes) |
| `:q!` | Quit and **discard** changes |
| `:wq` or `:x` or `ZZ` | **Save and quit** |
| `:r other.c` | Insert the content of `other.c` below the cursor |
| `:r !date` | Insert the **output of a command** |
| `:!gcc -Wall % -o prog` | Run a shell command (`%` = current file name) ⭐ |
| `:%!sort` | Replace the whole file with its sorted version |
| `:sh` | Open a shell; `exit` returns to vi |
| `:f` | Show the file name and number of lines |

> 💡 Compile without leaving Vim: `:w` then `:!gcc -Wall -g % -o prog && ./prog`.

**Several files:**

| Command | Effect |
|---------|--------|
| `vi f1 f2 f3` | Open three files |
| `:n` / `:N` | Next / previous file |
| `:args` | List open files (current one in `[ ]`) |
| `:rew` | Back to the first file |
| `:e other.c` | Open another file |
| `:sp file` / `:vsp file` | Split the window horizontally / vertically (Vim); `Ctrl+w w` switches |

Copy (`yy`) and paste (`p`) work **across** files.

---

## 3.13 Settings (`:set`) and `.vimrc`

| Command | Effect |
|---------|--------|
| `:set nu` / `:set nonu` | Show / hide **line numbers** ⭐ |
| `:set ai` | **Auto-indent** like the previous line |
| `:set ts=4` | Tab = 4 columns (`tabstop`) |
| `:set sw=4` | Indent step = 4 (`shiftwidth`), used by `>>` |
| `:set ic` | Ignore case when searching |
| `:set list` | Show invisible characters (tabs `^I`, line ends `$`) |
| `:set showmode` | Display the current mode |
| `:set showmatch` | Flash the matching bracket when typing `)` `}` |
| `:syntax on` | Syntax colouring (Vim) |
| `:set all` | Show every setting |

Options set with `:set` last **only for this session**. To make them permanent, put them in **`~/.vimrc`** (Vim), or `~/.exrc` (classic vi):

```vim
" ~/.vimrc  — a good starter config for C programming
set number          " line numbers
set autoindent      " keep indentation
set tabstop=4       " tab width
set shiftwidth=4    " indent width
set expandtab       " insert spaces instead of tabs (remove for Makefiles!)
set showmatch       " highlight matching brackets
set showmode        " show the mode
set hlsearch        " highlight search results
set incsearch       " search while typing
set ruler           " show line/column
syntax on           " colours
filetype plugin indent on
autocmd FileType make setlocal noexpandtab   " Makefiles NEED real tabs
```

**Abbreviations:** `:ab esiea École Supérieure d'Informatique…` replaces `esiea` with the full text as you type.

---

## 3.14 Related editors

| Editor | Type | Typical use |
|--------|------|-------------|
| `ed` | Line editor (no visual display) | Ancestor of vi; scripts |
| `ex` | Line editor | Its commands are vi's `:` commands |
| **`sed`** | **Stream** editor: reads stdin, writes stdout | Edit files in scripts: `sed -i 's/foo/bar/g' file` |
| **`vim`** | vi improved: multi-level undo, visual mode, colours, splits, `:help` | Everyday use |
| `nano` | Simple, shortcuts shown on screen | Beginners, quick edits |
| `emacs` | Powerful, extensible | Alternative to Vim |
| `gedit` / `gvim` | Graphical | Desktop |

---

## 3.15 One-page cheat sheet

```
 MODES     i a o I A O → Insert      Esc → Normal      : → command line    v V → visual
 MOVE      h j k l   w b e   0 ^ $   gg G   :n   %   Ctrl+F/B
 EDIT      x  dd  dw  D  cw  cc  r  R  J  ~
 COPY      yy  yw  p  P    "ayy "ap
 UNDO      u   Ctrl+R   .
 SEARCH    /txt  ?txt  n  N  *
 REPLACE   :%s/old/new/gc
 FILE      :w  :q  :wq  :x  ZZ  :q!  :e f  :r f  :!cmd
 SETTINGS  :set nu   :set ai   :set ts=4   :syntax on
```

---

## Common mistakes

- ❌ Typing text in Normal mode: every letter runs a command. Press `Esc`, then `u` to undo the damage.
- ❌ Caps Lock on: `J`, `U`, `ZZ`… do something else than expected.
- ❌ `:q` refuses to quit: you have unsaved changes. Use `:wq` or `:q!`.
- ❌ "Found a swap file": the file is open elsewhere, or Vim crashed. Recover or delete the `.swp`.
- ❌ `expandtab` in a Makefile: recipes must start with a **real tab**.

---

## Try it yourself

1. Open `welcome.c`, show line numbers, jump to line 5 and duplicate that line.
2. Rename every `printf` to `puts` in the file, with confirmation.
3. Delete from the cursor to the end of the file, then undo.
4. Put the cursor on a `{` and find its matching `}`.
5. Compile the file from inside Vim.

<details>
<summary>Answers</summary>

1. `vi welcome.c` → `:set nu` → `:5` → `yy` → `p`
2. `:%s/printf/puts/gc` (answer `y`/`n` for each)
3. `dG` then `u`
4. `%`
5. `:w` then `:!gcc -Wall -g % -o welcome && ./welcome`

</details>

---

[← Previous: Linux commands essentials](02-linux-commands-essentials.md) · [Home](README.md) · [Next: From C source to executable →](04-compilation-pipeline.md)
