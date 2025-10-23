#pragma once

#include <vector>
#include <sys/types.h>
#include <ctime>

// Information about a specific binary semaphore within a semaphore set
struct BinarySemaphoreInfo {
    int semid;                  // Semaphore set ID
    unsigned short semnum;      // Semaphore index in the set
    key_t key;                  // Key used to create the set
    uid_t owner_uid;            // Owner's UID
    gid_t owner_gid;            // Owner's GID
    unsigned short permissions; // Permissions (octal)
    int value;                  // Current value of the semaphore (0 or 1)
    int last_pid;               // PID of last process that performed semop on this semaphore
    int ncnt;                   // Number of processes waiting for value to increase
    int zcnt;                   // Number of processes waiting for value to become zero
    time_t last_op_time;        // Time of last semop()
    time_t last_change_time;    // Time of last change (semctl)
};

class BinarySemaphore {
public:
    // --- Construction & Access ---
    // Create a new semaphore set (IPC_CREAT | IPC_EXCL). Returns semid.
    static int create_set(key_t key, int nsems, int perm = 0600);
    // Get an existing semaphore set by key. Returns semid.
    static int get_set(key_t key);

    // --- Initialization helpers ---
    // Initialize a semaphore to "available" (1)
    static void init_available(int semid, unsigned short semnum);
    // Initialize a semaphore to "in-use" (0)
    static void init_inuse(int semid, unsigned short semnum);

    // --- Operations (binary semantics) ---
    // Reserve: decrement (block until value > 0)
    static void reserve(int semid, unsigned short semnum, short flg = 0);
    // Try reserve: non-blocking (IPC_NOWAIT) - throws on EAGAIN
    static void try_reserve(int semid, unsigned short semnum);

    // Release: increment (make available)
    static void release(int semid, unsigned short semnum, short flg = 0);
    // Try release: non-blocking variant
    static void try_release(int semid, unsigned short semnum);

    // --- Low-level helpers ---
    static void op(int semid, unsigned short semnum, short op, short flg = 0);
    static void ops(int semid, const std::vector<struct sembuf>& sops);

    // --- Info & admin ---
    static void remove_set(int semid);
    static BinarySemaphoreInfo get_info(int semid, unsigned short semnum);
};