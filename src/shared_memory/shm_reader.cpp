#include "shared_memory/shared_memory.hpp"
#include "binary_semaphore/binary_semaphore.hpp"

#include <iostream>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <errno.h>

bool parse_key(const std::string& s, key_t& k) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; k = (key_t)v; return true; }
    catch (...) { return false; }
}

void print_usage() {
    std::cout << "Usage: shm_reader <shm_key> <sem_key> [--wait-init|-w] [--nowait|-n]\n"
              << "  --wait-init, -w   : wait for semaphore set initialization if it exists (default: yes)\n"
              << "  --nowait, -n      : non-blocking operation (fail immediately if semaphore busy)\n";
}

int main(int argc, char* argv[]) {
    key_t shm_key = -1, sem_key = -1;
    bool wait_init = false;
    bool nowait = false;

    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--wait-init" || a == "-w") wait_init = true;
        else if (a == "--nowait" || a == "-n") nowait = true;
        else args.push_back(a);
    }
    if (args.size() >= 2) {
        if (!parse_key(args[0], shm_key) || !parse_key(args[1], sem_key)) {
            std::cerr << "Invalid keys\n"; print_usage(); return 1;
        }
    } else {
        std::cout << "Enter shared memory key: "; std::string s; std::getline(std::cin, s);
        if (!parse_key(s, shm_key)) { std::cerr << "Invalid\n"; return 1; }
        std::cout << "Enter semaphore set key: "; std::getline(std::cin, s);
        if (!parse_key(s, sem_key)) { std::cerr << "Invalid\n"; return 1; }
    }

    try {
        int semid = semget(sem_key, 2, 0);
        if (semid == -1) throw std::runtime_error("semget failed: " + std::string(strerror(errno)));

        int max_tries = 10;
        if (wait_init || !nowait) {
            std::cout << "Waiting for semaphore set initialization (sem_otime==0)...\n";
            for (int tries = 0; tries < max_tries; ++tries) {
                try {
                    BinarySemaphoreInfo binfo = BinarySemaphore::get_info(semid, 0);
                    if (binfo.last_op_time != 0) { std::cout << "Semaphore set initialized!\n"; break; }
                } catch (...) {}
                std::cout << "  Try " << (tries+1) << "/" << max_tries << " ...\n";
                sleep(1);
                if (tries == max_tries-1) {
                    std::cerr << "Timeout waiting for semaphore initialization. Try running: ./shm_init " << semid << "\n";
                    return 1;
                }
            }
        }

        int shmid = shmget(shm_key, 0, 0);
        if (shmid == -1) throw std::runtime_error("shmget failed: " + std::string(strerror(errno)));

        ShmAttachment att(shmid, SHM_RDONLY, true);
        void* vbase = att.get(); if (!vbase) throw std::runtime_error("attach returned null");

        char* base = static_cast<char*>(vbase);
        for (;;) {
            if (nowait) {
                try { BinarySemaphore::try_reserve(semid, 1); }
                catch (const std::exception& e) { std::cerr << "Semaphore (reader turn) is busy (nowait): " << e.what() << "\n"; break; }
            } else {
                BinarySemaphore::reserve(semid, 1);
            }
            int cnt; memcpy(&cnt, base, sizeof(cnt));
            if (cnt == 0) break;
            ssize_t w = write(STDOUT_FILENO, base + sizeof(int), cnt);
            if (w != cnt) { perror("write"); break; }
            if (nowait) {
                try { BinarySemaphore::try_release(semid, 0); }
                catch (const std::exception& e) { std::cerr << "Failed to release writer turn (nowait): " << e.what() << "\n"; break; }
            } else {
                BinarySemaphore::release(semid, 0);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Reader failed: " << e.what() << "\n";
        return 1;
    }
    return 0;
}