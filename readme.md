# Persistent In-Memory File System

A minimal persistent in-memory file system written in C++17, split into two binaries communicating over a Unix domain socket (`/tmp/fs_socket`).

- **`fsserver`** owns the in-memory directory tree, file/folder metadata, concurrency locks, and binary persistence.
- **`fsclient`** is a lightweight shell that reads user input, forwards commands to the server, and prints responses with no file system logic of its own.

The file system lives in RAM during runtime, automatically saves its state to `fsData.bin` when the server shuts down (`SIGINT` / `SIGTERM`), and restores it on the next startup.

## Architecture

![System Architecture](./design.png)

### How It Works
- **Client-Server Protocol:** Plain-text request/response over `AF_UNIX` stream sockets. Commands with no output return a `SILENT` flag. Before each prompt, the client queries `pwd` to display the current working directory.
- **Concurrency:** The server spawns a detached thread per connected client, each maintaining its own working directory pointer. A global mutex (`fsLock`) protects the shared `FSNode` tree from race conditions.
- **Safe Deletion:** The server tracks active client working directories. If one client runs `rm -rf` on a directory that another client is currently inside, the affected client is safely relocated to the parent directory instead of crashing on a dangling pointer.
- **Persistence:** On `Ctrl+C` (`SIGINT`) or `SIGTERM`, the server catches the signal, serializes the directory tree to `fsData.bin` using low-level file descriptors, and cleans up the socket file. On restart, it reconstructs the tree from `fsData.bin` if present.

## Supported Commands

| Command | Description |
| :--- | :--- |
| `pwd` | Prints the current working directory by traversing `FSNode` parent pointers to `/`. |
| `ls [path]` | Lists child entries in the current or specified directory. |
| `ls -l [path]` | Lists entries with permissions, size, and creation timestamp. |
| `cd [path]` | Changes the current client's working directory (supports absolute `/` and relative `..` paths). |
| `mkdir <dir...>` | Creates one or more directories, validating against duplicates. |
| `touch <file...>` | Creates empty file nodes (no-op if the file already exists). |
| `rm <file...>` | Removes files and frees node memory. Blocks directory deletion without `-r`/`-rf`. |
| `rm -rf <dir...>` | Recursively deletes directories and safely relocates any clients inside them. |
| `exit` | Disconnects the client shell. |

## Files

- `fs_node.h` — `FSNode` struct and recursive destructor for the in-memory tree.
- `fsserver.cpp` — Unix socket server, per-client threads, command logic, and binary save/load.
- `fsclient.cpp` — Interactive shell client.
- `Makefile` — Compiles `fsserver` and `fsclient`.

## Low-Level System Calls Used

- **IPC / Sockets:** `socket`, `bind`, `listen`, `accept`, `connect`, `read`, `write`, `close`, `unlink`
- **File I/O (Persistence):** `open` (`O_WRONLY | O_CREAT | O_TRUNC`, `O_RDONLY`), `read`, `write`, `close`
- **Signals:** `signal` (`SIGINT`, `SIGTERM`)

## Build & Run

Requires Linux (or WSL) with `g++` (C++17) and `make`.

```bash
# Build both binaries
make

# Terminal 1: Start the server
./fsserver

# Terminal 2 (and more): Connect client shells
./fsclient

# Clean up binaries and saved fsData.bin
make clean
```
