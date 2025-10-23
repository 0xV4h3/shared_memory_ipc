# Shared Memory IPC System

This project provides a robust, safe, and modern C++ toolkit for working with System V shared memory segments and binary semaphores on Linux.  
It includes reusable classes (`SharedMemory`, `BinarySemaphore`) and a full set of CLI utilities for creating, attaching, writing, reading, removing, and inspecting shared memory segments, with race-free synchronization using semaphores.

---

## Features

- **Modern C++:** All low-level IPC logic is wrapped in classes with RAII, exceptions, and standard containers.
- **Command-line tools:** Each action (create, attach, write, read, remove, info, init, header inspection) is a separate utility.
- **Safe synchronization:** Uses binary semaphores for race-free producer/consumer IPC.
- **Strict argument validation:** All utilities validate user input (type, range, permissions).
- **Informative error handling:** Clear error messages and exit codes.
- **Interactive fallback:** Utilities prompt for missing arguments if needed.
- **Configurable permissions:** You can set segment permissions on creation.
- **Monitoring:** View detailed info about segments and semaphores.
- **Race-free initialization:** Use `--wait-init|-w` to ensure safe, race-free usage.

---

## File Structure

```
src/
  binary_semaphore/
    binary_semaphore.hpp        # C++ class interface for binary semaphores
    binary_semaphore.cpp        # Implementation of BinarySemaphore class
    semaphore_rm.cpp            # CLI utility: remove binary semaphore set

  shared_memory/
    shared_memory.hpp           # C++ class interface for System V shared memory
    shared_memory.cpp           # Implementation of SharedMemory class
    shm_create.cpp              # CLI utility: create a shared memory segment
    shm_writer.cpp              # CLI utility: write to shared memory (producer)
    shm_reader.cpp              # CLI utility: read from shared memory (consumer)
    shm_rm.cpp                  # CLI utility: remove shared memory segment
    shm_info.cpp                # CLI utility: show info about a segment
    shm_init.cpp                # CLI utility: initialize related semaphores
    shm_wait_init.cpp           # CLI utility: wait for semaphore set initialization
    shm_attach.cpp              # CLI utility: attach to a segment and show info
    shm_header_info.cpp         # CLI utility: inspect on-segment header

.gitignore                # Ignore build artifacts and IDE files
CMakeLists.txt            # Build system configuration
CONTRIBUTING.md           # Contributing to project
README.md                 # Project documentation
LICENSE                   # MIT License
```

---

## How to Build (Recommended: CMake)

1. **Clone the repository**
   ```bash
   git clone https://github.com/0xV4h3/shared_memory_ipc.git
   cd shared_memory_ipc
   ```

2. **Install CMake and build tools**
   ```bash
   sudo apt update
   sudo apt install cmake build-essential
   ```

3. **Build the project**
   ```bash
   mkdir build
   cd build
   cmake ..
   make
   ```

---

## CLI Utilities Usage

**Create a shared memory segment:**
```bash
./shm_create <key> <size> [permissions]
```
- `<key>`: Integer key for the segment (unique per segment).
- `<size>`: Size in bytes.
- `[permissions]`: Optional; octal permissions (default: 0600).

**Write to shared memory (producer):**
```bash
./shm_writer <shm_key> <sem_key> [--wait-init|-w] [--nowait|-n]
```
- `<shm_key>`: Shared memory key.
- `<sem_key>`: Binary semaphore key (must be unique per segment).
- `--wait-init|-w`: Wait for semaphore set initialization (default: yes).
- `--nowait|-n`: Non-blocking operation (fail if semaphore busy).

**Read from shared memory (consumer):**
```bash
./shm_reader <shm_key> <sem_key> [--wait-init|-w] [--nowait|-n]
```
- Same arguments/flags as writer.

**Remove shared memory segment:**
```bash
./shm_rm <shmid> [<shmid> ...]
```
- `<shmid>`: Segment ID(s) to remove.

**Show segment info:**
```bash
./shm_info <shmid> [--wait-init|-w]
```
- `<shmid>`: Segment ID.
- `--wait-init|-w`: Wait for related semaphore set initialization.

**Initialize the related semaphore set (mark as initialized):**
```bash
./shm_init <semid>
```
- `<semid>`: Semaphore set ID.

**Wait for semaphore set initialization:**
```bash
./shm_wait_init <semid> [semnum] [max_tries]
```
- `<semid>`: Semaphore set ID.
- `[semnum]`: Semaphore number (default: 0).
- `[max_tries]`: Max attempts to wait (default: 10).

**Attach to segment and show info:**
```bash
./shm_attach <shmid>
```

**Show header info:**
```bash
./shm_header_info <shmid>
```

**Remove binary semaphore set:**
```bash
./semaphore_rm <semid> [<semid> ...]
```
- `<semid>`: Semaphore set ID(s) to remove.

---

## Typical Usage Example

1. **Create and initialize a segment:**
   - Run writer first (recommended):
     ```bash
     ./shm_writer 1234 5678
     ```
   - Writer creates the segment, writes header, and initializes semaphores.

2. **Start reader:**
   ```bash
   ./shm_reader 1234 5678
   ```
   - Reader waits for writer to signal via semaphores, reads and outputs data.

3. **Remove segment and semaphores:**
   ```bash
   ./shm_rm <shmid>
   ./semaphore_rm <semid>
   ```

---

## Monitoring and Debugging

- `ipcs -m` — List all System V shared memory segments.
- `ipcs -s` — List all System V semaphore sets.
- `cat /proc/sysvipc/shm` — Raw details on all segments (Linux only).
- `cat /proc/sysvipc/sem` — Raw details on all semaphores.
- Use the provided CLI utilities for info and inspection (`shm_info`, `shm_header_info`, `shm_attach`).

---

## Safety and Best Practices

- **One segment — one semaphore set:** Always use a unique semaphore set for each shared memory segment.
- **Always clean up:** Remove segments and semaphores when done.
- **Handle signals:** Writer/reader should detach from segment on SIGINT/SIGTERM.
- **Block by default:** All operations are blocking unless `--nowait` is specified.
- **Validate headers:** All attach operations validate the on-segment header.

---

## Environment

- **Operating System:** Linux
- **IPC Mechanism:** System V shared memory (`sys/shm.h`) and semaphores (`sys/sem.h`)
- **Compiler:** Any C++17-compatible compiler (tested with g++)
- **Build System:** CMake (recommended)
- **Dependencies:** Standard Linux development tools

---

## Project Purpose

This project is aimed at developers, students, and engineers who require a safe, convenient, and modern way to work with System V shared memory and semaphores in C++ for inter-process communication and synchronization in Linux.  
The `SharedMemory` and `BinarySemaphore` classes are reusable for other projects, and the CLI utilities are suitable for both hands-on and automated scenarios.

---