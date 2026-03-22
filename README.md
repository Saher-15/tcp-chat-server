# TCP Chat Server

A multi-client real-time chat server written in C using TCP sockets and POSIX threads.

## Features

- Multiple clients connect simultaneously (up to 10)
- Real-time message broadcasting to all connected clients
- Each client has a username
- Join/leave announcements
- Each client handled in its own thread
- Thread-safe with mutex locks

## Tech Stack

- C (C99)
- POSIX Threads (pthreads)
- TCP Sockets (BSD sockets API)
- Linux/macOS

## Build

```bash
make
```

This compiles both `server` and `client` binaries.

## Run

**Start the server:**
```bash
./server
```

**Connect clients** (in separate terminals):
```bash
./client 127.0.0.1
```

Each client will be prompted for a username. Then type messages and press Enter to send.

## Architecture

```
Client 1 ──┐
Client 2 ──┤── TCP ──► Server (main thread accepts)
Client 3 ──┘              │
                    ┌─────┴──────┐
               Thread 1     Thread 2  ...
               (Client 1)  (Client 2)
                    └─────┬──────┘
                     Broadcast to all
```

- Main thread listens for new connections
- Each client gets its own thread
- Mutex protects the shared client list
- Messages broadcast to all clients except sender

## What I Learned

- TCP socket programming in C
- Multi-threading with pthreads
- Mutex synchronization for shared state
- Non-blocking I/O with threads
