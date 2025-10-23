#pragma once

#include <sys/types.h>
#include <sys/shm.h>
#include <ctime>
#include <cstdint>
#include <stdexcept>

// Structure to hold detailed information about a shared memory segment
struct ShmSegmentInfo {
    int shmid;                  // Shared memory ID
    key_t key;                  // Key used to create the segment
    size_t size;                // Segment size in bytes
    uid_t owner_uid;            // Owner UID
    gid_t owner_gid;            // Owner GID
    unsigned short permissions; // Permissions (octal)
    pid_t lpid;                 // PID of last shm operation
    unsigned long nattch;       // Number of current attaches
    time_t atime;               // Last attach time
    time_t dtime;               // Last detach time
    time_t ctime;               // Last change time
};

// On-segment header placed at the beginning of a segment created by this
// toolkit. Using a header allows quick validation of segment identity/version.
struct ShmHeader {
    uint32_t magic;     // Magic number to identify our segments
    uint32_t version;   // Header / layout version
    uid_t owner;        // Creator UID
    gid_t group;        // Creator GID
    time_t created;     // Creation time
};

class SharedMemory {
public:
    // Magic and current header version
    static constexpr uint32_t SHM_MAGIC = 0x53484D31; // "SHM1"
    static constexpr uint32_t SHM_HEADER_VERSION = 1;

    // --- Construction & Access ---
    // Create a new shared memory segment (IPC_CREAT | IPC_EXCL)
    // Returns shmid on success.
    static int create(key_t key, size_t size, int perm = 0600);

    // Get an existing shared memory segment by key
    static int get(key_t key);

    // Attach to shared memory segment. Returns pointer to mapped region.
    // If require_header==true, validates the in-segment header (magic/version).
    // Throws if validation fails or attach fails.
    static void* attach(int shmid, int flags = 0, bool require_header = false);

    // Detach from shared memory
    static void detach(void* addr);

    // Remove (IPC_RMID) the shared memory segment
    static void remove(int shmid);

    // Get basic info (IPC_STAT)
    static ShmSegmentInfo get_info(int shmid);

    // Helper: write ShmHeader into an attached segment (caller must have write access)
    static void write_header(void* addr);

    // Helper: validate ShmHeader at the start of an attached segment
    static void validate_header(void* addr);
};

/*
 * RAII wrapper for a shared memory attachment.
 *
 * Usage:
 *   ShmAttachment att(shmid, flags, require_header);
 *   void* ptr = att.get();
 * The destructor will detach automatically unless release() is called.
 */
class ShmAttachment {
public:
    // Construct and attach. Throws on failure.
    ShmAttachment(int shmid, int flags = 0, bool require_header = false);

    // Non-copyable
    ShmAttachment(const ShmAttachment&) = delete;
    ShmAttachment& operator=(const ShmAttachment&) = delete;

    // Movable
    ShmAttachment(ShmAttachment&& other) noexcept;
    ShmAttachment& operator=(ShmAttachment&& other) noexcept;

    // Access pointer
    void* get() const noexcept;

    // Release ownership (prevent automatic detach)
    void release() noexcept;

    // Destructor detaches if still owned
    ~ShmAttachment();

private:
    int _shmid;
    void* _addr;
    bool _owned;
};