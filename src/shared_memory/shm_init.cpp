#include "binary_semaphore/binary_semaphore.hpp"

#include <iostream>
#include <string>
#include <cstring>

bool parse_int(const std::string& s, int& value) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; value = (int)v; return true; }
    catch(...) { return false; }
}

void print_usage() { std::cout << "Usage: shm_init <semid>\n"; }

int main(int argc, char* argv[]) {
    int semid = -1;
    if (argc >= 2) {
        if (!parse_int(argv[1], semid)) { std::cerr << "Invalid semid\n"; return 1; }
    } else {
        std::cout << "Enter semaphore set ID (semid): "; std::string s; std::getline(std::cin, s);
        if (!parse_int(s, semid)) { std::cerr << "Invalid\n"; return 1; }
    }

    try {
        BinarySemaphore::try_release(semid, 0);
        BinarySemaphore::try_reserve(semid, 0);
        std::cout << "Semaphore set initialized (sem_otime set). semid: " << semid << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize semaphore set: " << e.what() << "\n";
        return 1;
    }
    return 0;
}