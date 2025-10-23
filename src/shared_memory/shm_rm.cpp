#include "shared_memory/shared_memory.hpp"

#include <iostream>
#include <sstream>
#include <string>

bool parse_int(const std::string& s, int& value) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; value = (int)v; return true; }
    catch(...) { return false; }
}

void print_usage() { std::cout << "Usage: shm_rm <shmid> [shmid ...]\n"; }

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Enter shmid(s) separated by spaces: ";
        std::string line; std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string tok;
        while (iss >> tok) {
            int id; if (!parse_int(tok, id)) { std::cerr << "Invalid shmid: " << tok << "\n"; return 1; }
            try { SharedMemory::remove(id); std::cout << "Removed shmid " << id << "\n"; }
            catch (const std::exception& e) { std::cerr << "Failed to remove " << id << ": " << e.what() << "\n"; }
        }
    } else {
        for (int i = 1; i < argc; ++i) {
            int id; if (!parse_int(argv[i], id)) { std::cerr << "Invalid shmid: " << argv[i] << "\n"; return 1; }
            try { SharedMemory::remove(id); std::cout << "Removed shmid " << id << "\n"; }
            catch (const std::exception& e) { std::cerr << "Failed to remove " << id << ": " << e.what() << "\n"; }
        }
    }
    return 0;
}