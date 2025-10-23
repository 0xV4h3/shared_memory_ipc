#include "shared_memory/shared_memory.hpp"

#include <iostream>
#include <string>
#include <unistd.h>

void print_usage() { std::cout << "Usage: shm_attach <shmid> [...]\n"; }

int main(int argc, char* argv[]) {
    if (argc < 2) { print_usage(); return 1; }
    for (int i = 1; i < argc; ++i) {
        int shmid = std::stoi(argv[i]);
        try {
            void* addr = SharedMemory::attach(shmid, 0);
            std::cout << argv[i] << " => " << addr << "\n";
            SharedMemory::detach(addr);
        } catch (const std::exception& e) {
            std::cerr << "shm_attach " << argv[i] << " failed: " << e.what() << "\n";
        }
    }
    sleep(1);
    return 0;
}