#include "shared_memory/shared_memory.hpp"
#include "binary_semaphore/binary_semaphore.hpp"

#include <iostream>
#include <string>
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
    std::cout << "Usage: shm_writer <shm_key> <sem_key> [--wait-init|-w] [--nowait|-n]\n"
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
        int semid = semget(sem_key, 2, IPC_CREAT | IPC_EXCL | 0600);
        bool created = (semid != -1);
        if (!created) semid = semget(sem_key, 2, 0);
        if (semid == -1) throw std::runtime_error("semget failed: " + std::string(strerror(errno)));

        if (created) {
            BinarySemaphore::init_available(semid, 0);
            BinarySemaphore::init_inuse(semid, 1);
            std::cout << "Semaphore set created and initialized.\n";
        } else {
            // wait for initialization (sem_otime != 0)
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
        }

        size_t total_size = 4096;
        int shmid = shmget(shm_key, total_size, IPC_CREAT | IPC_EXCL | 0600);
        bool shm_created = (shmid != -1);
        if (!shm_created) shmid = shmget(shm_key, 0, 0);
        if (shmid == -1) throw std::runtime_error("shmget failed: " + std::string(strerror(errno)));

        ShmAttachment att(shmid, 0, false);
        void* vbase = att.get(); if (!vbase) throw std::runtime_error("attach returned null");
        if (shm_created) SharedMemory::write_header(vbase);
        else SharedMemory::validate_header(vbase);

        char* base = static_cast<char*>(vbase);
        const size_t BUF_SIZE = total_size - sizeof(int);
        ssize_t n;
        while (true) {
            if (nowait) {
                try { BinarySemaphore::try_reserve(semid, 0); }
                catch (const std::exception& e) { std::cerr << "Semaphore (writer turn) is busy (nowait): " << e.what() << "\n"; break; }
            } else {
                BinarySemaphore::reserve(semid, 0);
            }
            n = read(STDIN_FILENO, base + sizeof(int), BUF_SIZE);
            if (n < 0) { perror("read"); break; }
            int cnt = (int)n; memcpy(base, &cnt, sizeof(cnt));
            if (nowait) {
                try { BinarySemaphore::try_release(semid, 1); }
                catch (const std::exception& e) { std::cerr << "Failed to release reader turn (nowait): " << e.what() << "\n"; break; }
            } else {
                BinarySemaphore::release(semid, 1);
            }
            if (cnt == 0) break;
        }
    } catch (const std::exception& e) {
        std::cerr << "Writer failed: " << e.what() << "\n";
        return 1;
    }
    return 0;
}