# 🐚 POSIX Shell — Built from Scratch in C++

A fully functional POSIX-compliant shell implemented in **~600 lines of C++**, built as part of the [CodeCrafters "Build Your Own Shell"](https://app.codecrafters.io/courses/shell/overview) challenge.

> This is **not** a wrapper around an existing shell — every feature below was hand-implemented from the ground up.

---

## ✨ Features at a Glance

| Category | What's Implemented |
|---|---|
| **REPL Loop** | Interactive read-eval-print loop with GNU Readline integration |
| **Builtin Commands** | `echo`, `cd`, `pwd`, `exit`, `type`, `history` |
| **External Programs** | `fork` / `execvp` / `waitpid` — run any program on `$PATH` |
| **Quoting & Escaping** | Single quotes, double quotes, backslash escaping (with correct nesting) |
| **I/O Redirection** | `>`, `>>`, `1>`, `1>>`, `2>`, `2>>` — stdout & stderr, truncate & append |
| **Pipes** | Multi-stage pipelines (`cmd1 \| cmd2 \| cmd3 \| ...`) with proper fd wiring |
| **Tab Completion** | Custom Readline completer — autocompletes builtins + all `$PATH` executables |
| **Command History** | Persistent history via `$HISTFILE`, with `-r` (read), `-w` (write), `-a` (append) flags |

---

## 🔧 Builtin Commands

| Command | Description |
|---|---|
| `echo <args>` | Print arguments to stdout (handles quoted strings correctly) |
| `cd <dir>` | Change working directory; supports `~` for `$HOME` |
| `pwd` | Print the current working directory |
| `type <cmd>` | Identify whether a command is a shell builtin or an external executable (with path) |
| `exit` | Exit the shell cleanly, flushing history to `$HISTFILE` |
| `history [N]` | Display command history; optionally show last *N* entries |
| `history -r <file>` | Read and import history from a file |
| `history -w <file>` | Write current history to a file (overwrite) |
| `history -a <file>` | Append new history entries to a file |

---

## 🔀 I/O Redirection & Pipes

### Redirection
Supports redirecting **stdout** and **stderr** independently, with both truncate and append modes:

```bash
ls > out.txt          # stdout → file (truncate)
ls >> out.txt         # stdout → file (append)
gcc foo.c 2> err.log  # stderr → file (truncate)
gcc foo.c 2>> err.log # stderr → file (append)
```

### Pipes
Full multi-stage pipeline support — commands are forked in parallel with pipe file descriptors wired between them:

```bash
cat file.txt | grep "hello" | wc -l
echo "world" | tr a-z A-Z
```

Both builtins and external programs can participate in pipelines.

---

## 🔍 Tab Completion

Custom `rl_attempted_completion_function` that autocompletes:
- **Builtin commands** (`echo`, `exit`, …)
- **Executables on `$PATH`** — scans all directories, deduplicates, and returns sorted matches

---

## 🧠 Argument Parsing

Hand-written tokenizer that correctly handles:
- **Single-quoted strings** — preserves literal content, no escape processing
- **Double-quoted strings** — processes `\"` and `\\` escapes inside
- **Backslash escaping** — outside quotes, backslash escapes the next character
- **Mixed quoting** — e.g. `echo "hello"' world'` works as expected

---

## 🏗️ Architecture Overview

```
main.cpp
├── REPL loop            — readline prompt, history management, fd save/restore
├── splitargs()          — tokenizer with quote & escape handling
├── Redirection parser   — detects >, >>, 1>, 1>>, 2>, 2>> tokens
├── Pipe handler         — splits on |, creates N-1 pipes, forks N children
├── Builtin dispatcher   — echo, cd, pwd, type, exit, history
├── launch()             — fork/exec with optional stdout/stderr redirection
├── Tab completion       — readline integration, PATH scanning
└── History persistence  — load from / save to $HISTFILE on startup/exit
```

---

## 🚀 Build & Run

```bash
# Prerequisites: cmake, a C++17 compiler, libreadline-dev
mkdir -p build && cd build
cmake .. && make
cd .. && ./your_program.sh
```

---

## 📂 Project Structure

```
.
├── src/
│   └── main.cpp            # Entire shell implementation
├── CMakeLists.txt           # Build configuration
├── your_program.sh          # Convenience script to build & run
├── codecrafters.yml         # CodeCrafters challenge config
└── README.md
```

---

## 📝 Key Implementation Details

- **Process management** — Uses `fork()` + `execvp()` for external commands with proper `waitpid()` cleanup
- **File descriptor hygiene** — Saves/restores stdout & stderr around builtin redirections; children close all inherited pipe fds
- **No external dependencies** beyond POSIX APIs and GNU Readline
- **Single-file design** — Entire shell fits in one `main.cpp` for simplicity and readability

---

*Built by [Shikhar Ranjan](https://github.com/shikharranjan) as a systems programming exercise.*
