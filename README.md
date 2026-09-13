# Customised-Virtual-File-System-CVFS

A C++ simulation of core Linux file-system internals — Inode Table, File Table, and UAREA (user file descriptor table) — implemented via a custom interactive shell that mimics real Unix system calls.

---

## Table of Contents
- [What This Project Does](#what-this-project-does)
- [Why This Project Exists](#why-this-project-exists)
- [Architecture](#architecture)
- [Prerequisites](#prerequisites)
- [Installation & Setup](#installation--setup)
- [Usage](#usage)
- [How It Works](#how-it-works)
- [Design Decision: Linked List vs. Array](#design-decision-linked-list-vs-array-for-the-inode-table)
- [Known Limitations](#known-limitations)
- [What I Learned](#what-i-learned)
- [License](#license)

---

## What This Project Does

This project simulates, in memory, how a Unix-like operating system manages files internally:
- A **linked-list-based Inode Table** tracks each file's metadata (name, size, permissions, link count)
- A **File Table** tracks each open file's read/write position
- A **UAREA (User Area)** maps small integer file descriptors to open file table entries — exactly how real file descriptors (0, 1, 2, 3...) work in Unix

It exposes a custom shell where you interact with these structures using commands that mirror real system calls: `creat`, `unlink`, `read`, `write`, `lseek`, `stat`, `ls`.

---

## Why This Project Exists

Most application-level programming treats files as a black box — open it, read it, close it. This project builds the layer *underneath* that abstraction, to understand:
- Why file metadata (inode), open-file state (file table), and process-level file descriptors (UAREA) are three separate structures, not one
- How file descriptors are really just array indices into a table, not magic values
- How `lseek` repositioning actually works underneath a "seek" operation
- Real dynamic memory management in C++ — allocating and freeing inodes and buffers correctly, verified with Valgrind

---

## Architecture

### High-level structure

```
                     ┌─────────────────────────┐
                     │        SuperBlock        │
                     │  totalInodes, freeInodes │
                     └─────────────────────────┘

┌──────────────────────────── UAREA (per process) ────────────────────────────┐
│                                                                             │
│   UFDT[0] ──────► FileTable ──────► Inode #1  (demo.txt, RW, 45 bytes)      │
│                    readOffset=5                                             │
│                    writeOffset=16                                           │
│                                                                             │
│   UFDT[1] ──────► FileTable ──────► Inode #2  (notes.txt, R, 12 bytes)      │
│                    readOffset=0                                             │
│                                                                             │
│   UFDT[2]  =  NULL   (free slot)                                            │
│   UFDT[3]  =  NULL   (free slot)                                            │
│   ...                                                                       │
│   UFDT[19] =  NULL   (free slot)                                            │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘

Inode Table (DILB — linked list, built once at startup)

  head ──► [Inode #1] ──► [Inode #2] ──► [Inode #3] ──► [Inode #4] ──► [Inode #5] ──► NULL
             in use          in use         free           free           free
```


### Why three separate layers, not one

| Layer | Scope | Why it's separate |
|---|---|---|
| **Inode** | One per unique file | Holds the file's actual data and metadata — independent of who has it open |
| **FileTable** | One per *open instance* of a file | Holds read/write offsets — lets two opens of the same file track position independently |
| **UAREA / UFDT** | One per process | Maps small integer file descriptors (what your code actually uses: `0`, `1`, `2`...) to a FileTable entry |

This mirrors real Unix kernel design: it's what allows two different processes (or two opens by the same process) to read the same file from different positions simultaneously, and it's the reason `read`/`write` need a file descriptor, not just a filename.

### Command execution flow (example: `read 0 5`)

```
User types: read 0 5
        │
        ▼
main() parses command + args
        │
        ▼
read_file(fd=0, buffer, size=5)
        │
        ▼
Look up UFDT[0]  →  FileTable  →  ptrInode
        │
        ▼
Check permission (READ bit set?)
        │
        ▼
Check enough data exists (actualFileSize - readOffset >= size)
        │
        ▼
Copy `size` bytes from Inode->buffer[readOffset] into caller's buffer
        │
        ▼
Advance FileTable->readOffset by `size`
        │
        ▼
Return number of bytes read
```


---

## Prerequisites

- A C++ compiler (`g++` on Linux, or MSVC/MinGW on Windows — the code uses only standard C++, no platform-specific APIs)
- (Optional) `gdb` for debugging, `valgrind` for memory-leak checking

---

## Installation & Setup

```bash
git clone https://github.com/<your-username>/Customised-Virtual-File-System-CVFS.git
cd Customised-Virtual-File-System-CVFS
g++ -o cvfs cvfs.cpp
./cvfs
```

---

## Usage

| Command | Description |
|---|---|
| `creat <name> <perm>` | Create a file. `perm`: 1=Read, 2=Write, 3=Read+Write |
| `unlink <name>` | Delete a file |
| `stat <name>` | Show a file's metadata |
| `ls` | List all files |
| `write <fd>` | Write data to an open file (prompts for input) |
| `read <fd> <size>` | Read `size` bytes from a file |
| `lseek <fd> <offset> <whence>` | Reposition the offset. `whence`: 0=START, 1=CURRENT, 2=END |
| `help` | Show command list |
| `exit` | Clean up all allocated memory and quit |

### Example session

creat demo.txt 3
write 0
Hello CVFS World
lseek 0 0 0
read 0 5
stat demo.txt
ls
unlink demo.txt
exit


---

## How It Works

- **`CreateDILB()`** — builds the initial linked list of empty inodes at startup (the "Disk Inode List Block")
- **`CreateFile()`** — finds a free inode and a free UFDT slot, links them via a new FileTable entry, and allocates the file's data buffer
- **`write_file()` / `read_file()`** — operate on the buffer at the current write/read offset, independently, then advance that offset
- **`lseek_file()`** — repositions the offset based on `START` (absolute), `CURRENT` (relative to current position), or `END` (relative to file end) — mirroring real `lseek()` semantics
- **`UnlinkFile()`** — frees the buffer and file table entry, resets the inode to unused, and increments the free-inode count
- **`CleanupAll()`** — walks the entire inode list and UFDT table at shutdown, freeing every allocation to leave no memory leaks

---

## Design Decision: Linked List vs. Array for the Inode Table

The inode table is implemented as a **linked list** rather than a fixed array. This was a deliberate choice: an array gives O(1) lookup by index, but a linked list forces genuine pointer-based traversal and individual node allocation/deallocation — closer to how real kernel memory management works, and better practice for the actual skill this project is meant to build.

---

## Known Limitations

- Fixed-size buffers (`MAXFILESIZE = 100`, `MAXOPENEDFILES = 20`, `MAXINODE = 5`) — a real filesystem would size these dynamically.
- No actual disk I/O — everything lives in memory for the duration of the program; nothing persists after `exit`.
- No hard-link support beyond the `linkCount` field being tracked (not fully exercised by any command).
- Single-process simulation — no concurrency or multiple simultaneous "processes" sharing the filesystem.

---

## What I Learned

- Why real operating systems separate inode, file-table, and process-level file descriptor concerns into three distinct structures rather than one
- How to debug memory issues (buffer overflows, leaks) using GDB and Valgrind rather than guessing
- The precise semantics of `lseek`'s three whence modes, and why offset tracking must be independent per open-file-instance, not per-inode

---

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

