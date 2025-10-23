#include "shared_memory.hpp"

#include <sys/shm.h>
#include <sys/ipc.h>
#include <stdexcept>
#include <cstring>
#include <string>
#include <errno.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>

// Create a new shared memory segment (exclusive)
int SharedMemory::create(key_t key, size_t size, int perm) {
    int shmid = shmget(key, size, IPC_CREAT | IPC_EXCL | perm);
    if (shmid == -1) {
        throw std::runtime_error("Failed to create shared memory: " + std::string(strerror(errno)));
    }
    return shmid;
}

// Get existing shared memory by key
int SharedMemory::get(key_t key) {
    int shmid = shmget(key, 0, 0);
    if (shmid == -1) {
        throw std::runtime_error("Failed to get shared memory segment: " + std::string(strerror(errno)));
    }
    return shmid;
}

// Attach to shared memory; optionally validate header
void* SharedMemory::attach(int shmid, int flags, bool require_header) {
    void* addr = shmat(shmid, NULL, flags);
    if (addr == (void*)-1) {
        throw std::runtime_error("Failed to attach shared memory: " + std::string(strerror(errno)));
    }

    if (require_header) {
        try {
            validate_header(addr);
        } catch (...) {
            // Detach before rethrowing to avoid resource leak
            shmdt(addr);
            throw;
        }
    }
    return addr;
}

// Detach shared memory
void SharedMemory::detach(void* addr) {
    if (shmdt(addr) == -1) {
        throw std::runtime_error("Failed to detach shared memory: " + std::string(strerror(errno)));
    }
}

// Remove shared memory
void SharedMemory::remove(int shmid) {
    if (shmctl(shmid, IPC_RMID, 0) == -1) {
        throw std::runtime_error("Failed to remove shared memory: " + std::string(strerror(errno)));
    }
}

// Get shared memory info (IPC_STAT)
ShmSegmentInfo SharedMemory::get_info(int shmid) {
    struct shmid_ds ds;
    if (shmctl(shmid, IPC_STAT, &ds) == -1) {
        throw std::runtime_error("Failed to get shared memory info: " + std::string(strerror(errno)));
    }
    ShmSegmentInfo info;
    info.shmid = shmid;
#if defined(__linux__)
    info.key = ds.shm_perm.__key;
#else
    info.key = ds.shm_perm.key;
#endif
    info.size = ds.shm_segsz;
    info.owner_uid = ds.shm_perm.uid;
    info.owner_gid = ds.shm_perm.gid;
    info.permissions = ds.shm_perm.mode & 0777;
    info.lpid = ds.shm_lpid;
    info.nattch = ds.shm_nattch;
    info.atime = ds.shm_atime;
    info.dtime = ds.shm_dtime;
    info.ctime = ds.shm_ctime;
    return info;
}

// Write ShmHeader at beginning of attached segment
void SharedMemory::write_header(void* addr) {
    if (!addr) throw std::runtime_error("Invalid address to write header");
    ShmHeader hdr;
    hdr.magic = SHM_MAGIC;
    hdr.version = SHM_HEADER_VERSION;
    hdr.owner = getuid();
    hdr.group = getgid();
    hdr.created = time(nullptr);
    std::memcpy(addr, &hdr, sizeof(ShmHeader));
    // No msync — simple write is enough for our purposes
}

// Validate header at beginning of attached segment
void SharedMemory::validate_header(void* addr) {
    if (!addr) throw std::runtime_error("Invalid address to validate header");
    ShmHeader hdr;
    std::memcpy(&hdr, addr, sizeof(ShmHeader));
    if (hdr.magic != SHM_MAGIC) {
        throw std::runtime_error("Shared memory header magic mismatch (segment not created by this toolkit)");
    }
    if (hdr.version > SHM_HEADER_VERSION) {
        throw std::runtime_error("Unsupported shared memory header version");
    }
    // header is acceptable
}

// --------------------- ShmAttachment implementation ---------------------

ShmAttachment::ShmAttachment(int shmid, int flags, bool require_header)
    : _shmid(shmid), _addr(nullptr), _owned(false)
{
    _addr = SharedMemory::attach(shmid, flags, require_header);
    _owned = true;
}

ShmAttachment::ShmAttachment(ShmAttachment&& other) noexcept
    : _shmid(other._shmid), _addr(other._addr), _owned(other._owned)
{
    other._addr = nullptr;
    other._owned = false;
}

ShmAttachment& ShmAttachment::operator=(ShmAttachment&& other) noexcept {
    if (this != &other) {
        // detach current if owned
        if (_owned && _addr) {
            try { SharedMemory::detach(_addr); } catch (...) {}
        }
        _shmid = other._shmid;
        _addr = other._addr;
        _owned = other._owned;
        other._addr = nullptr;
        other._owned = false;
    }
    return *this;
}

void* ShmAttachment::get() const noexcept {
    return _addr;
}

void ShmAttachment::release() noexcept {
    _owned = false;
}

ShmAttachment::~ShmAttachment() {
    if (_owned && _addr) {
        // best-effort detach; don't throw from destructor
        try {
            SharedMemory::detach(_addr);
        } catch (...) {
            // swallow
        }
    }
}