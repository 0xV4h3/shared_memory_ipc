#include "shared_memory/shared_memory.hpp"

#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/sem.h>
#include <errno.h>
#include <cstring>

bool parse_int(const std::string& s, int& value) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; value = (int)v; return true; }
    catch(...) { return false; }
}

void print_usage() { std::cout << "Usage: shm_wait_init <semid> [max_tries]\n"; }

int main(int argc, char* argv[]) {
    int semid = -1, max_tries = 10;
    if (argc >= 2) {
        if (!parse_int(argv[1], semid)) { std::cerr << "Invalid semid\n"; return 1; }
        if (argc >= 3) if (!parse_int(argv[2], max_tries)) { std::cerr << "Invalid max_tries\n"; return 1; }
    } else {
        std::cout << "Enter semid: "; std::string s; std::getline(std::cin, s); if (!parse_int(s, semid)) return 1;
        std::cout << "Enter max tries (default 10): "; std::getline(std::cin, s); if (!s.empty()) if (!parse_int(s, max_tries)) return 1;
    }

    struct semid_ds ds;
    union semun {
        int val;
        struct semid_ds *buf;
        unsigned short *array;
#if defined(__linux__)
        struct seminfo * __buf;
#endif
    } arg;
    arg.buf = &ds;
    int tries = 0;
    while (tries < max_tries) {
        if (semctl(semid, 0, IPC_STAT, arg) == -1) {
            std::cerr << "Failed to stat semid: " << strerror(errno) << "\n";
            return 1;
        }
        if (ds.sem_otime != 0) {
            std::cout << "Semaphore set initialized (sem_otime non-zero).\n";
            return 0;
        }
        sleep(1);
        ++tries;
    }
    std::cerr << "Timeout waiting for initialization (sem_otime still 0)\n";
    return 1;
}