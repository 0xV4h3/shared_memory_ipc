#include "shared_memory/shared_memory.hpp"

#include <iostream>
#include <pwd.h>
#include <grp.h>
#include <string>
#include <iomanip>
#include <vector>
#include <sys/sem.h>
#include <unistd.h>
#include <cstring>

bool parse_int(const std::string& s, int& value) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; value = (int)v; return true; }
    catch(...) { return false; }
}

void print_usage() {
    std::cout << "Usage: shm_info <shmid> [--wait-init|-w]\n"
              << "  <shmid>         : shared memory segment ID\n"
              << "  [--wait-init|-w]: wait for related semaphore set initialization before showing info (if semid is known)\n";
}

std::string get_username(uid_t uid) {
    struct passwd *pw = getpwuid(uid);
    return pw ? pw->pw_name : std::to_string(uid);
}
std::string get_groupname(gid_t gid) {
    struct group *gr = getgrgid(gid);
    return gr ? gr->gr_name : std::to_string(gid);
}

std::string format_time(time_t t) {
    if (t == 0) return "N/A";
    char buf[64];
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

// Optional: try to guess the semaphore key/semid (if conventionally named)
bool get_related_semkey(int shmid, key_t& sem_key) {
    // This is a stub. In advanced setups, you might have a mapping "shm_key <-> sem_key"
    // For now, just return false so wait-init is a no-op unless you have a policy.
    return false;
}

int main(int argc, char* argv[]) {
    int shmid = -1;
    bool wait_init = false;

    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--wait-init" || std::string(argv[i]) == "-w") {
            wait_init = true;
        } else {
            args.push_back(argv[i]);
        }
    }

    if (args.size() >= 1) {
        if (!parse_int(args[0], shmid)) {
            std::cerr << "Error: Invalid shmid value.\n";
            print_usage();
            return 1;
        }
    } else {
        std::cout << "Enter shmid: "; std::string s; std::getline(std::cin, s);
        if (!parse_int(s, shmid)) { std::cerr << "Invalid shmid\n"; return 1; }
    }

    // Try to optionally wait for related semaphore set initialization
    if (wait_init) {
        key_t sem_key;
        if (get_related_semkey(shmid, sem_key)) {
            int semid = semget(sem_key, 2, 0);
            if (semid != -1) {
                // Wait for sem_otime != 0 (max 10 tries)
                int max_tries = 10;
                bool initialized = false;
                for (int tries = 0; tries < max_tries; ++tries) {
                    struct semid_ds ds;
                    union semun { int val; struct semid_ds *buf; unsigned short *array; struct seminfo *__buf; };
                    union semun arg; arg.buf = &ds;
                    if (semctl(semid, 0, IPC_STAT, arg) != -1) {
                        if (ds.sem_otime != 0) { initialized = true; break; }
                    }
                    std::cout << "Waiting for semaphore set initialization... (" << (tries+1) << "/" << max_tries << ")\n";
                    sleep(1);
                }
                if (!initialized) {
                    std::cerr << "Timeout waiting for related semaphore set initialization.\n";
                }
            }
        } else {
            std::cout << "Warning: Can't guess related semaphore set for shmid " << shmid << ". Skipping wait-init.\n";
        }
    }

    try {
        ShmSegmentInfo info = SharedMemory::get_info(shmid);
        std::cout << "Shared memory info:\n";
        std::cout << "  shmid       : " << info.shmid << "\n";
        std::cout << "  key         : " << info.key << "\n";
        std::cout << "  size        : " << info.size << "\n";
        std::cout << "  owner       : " << get_username(info.owner_uid) << " (UID " << info.owner_uid << ")\n";
        std::cout << "  group       : " << get_groupname(info.owner_gid) << " (GID " << info.owner_gid << ")\n";
        std::cout << "  permissions : 0" << std::oct << info.permissions << std::dec << "\n";
        std::cout << "  nattch      : " << info.nattch << "\n";
        std::cout << "  lpid        : " << info.lpid << "\n";
        std::cout << "  last attach : " << format_time(info.atime) << "\n";
        std::cout << "  last detach : " << format_time(info.dtime) << "\n";
        std::cout << "  last change : " << format_time(info.ctime) << "\n";
    } catch (const std::exception& e) {
        std::cout << "Shared memory Info unavailable: " << e.what() << "\n";
        std::cout << "  shmid       : " << shmid << "\n";
        return 1;
    }

    return 0;
}