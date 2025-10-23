#include "binary_semaphore/binary_semaphore.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>

bool parse_int(const std::string& s, int& value) {
    try {
        size_t idx;
        long v = std::stol(s, &idx, 0);
        if (idx != s.size() || v < 0) return false;
        value = static_cast<int>(v);
        return true;
    } catch (...) {
        return false;
    }
}

void print_usage() {
    std::cout << "Usage: semaphore_rm <semid> [semid ...]\n"
              << "  <semid>: semaphore set ID(s) to remove\n"
              << "  You can specify multiple IDs separated by spaces.\n";
}

int main(int argc, char* argv[]) {
    std::vector<int> semids;

    if (argc >= 2) {
        for (int i = 1; i < argc; ++i) {
            int semid = -1;
            if (!parse_int(argv[i], semid)) {
                std::cerr << "Error: Invalid semid value '" << argv[i] << "'.\n";
                print_usage();
                return 1;
            }
            semids.push_back(semid);
        }
    } else {
        std::cout << "Enter semaphore set ID(s) to remove (separated by spaces): ";
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string token;
        while (iss >> token) {
            int semid = -1;
            if (!parse_int(token, semid)) {
                std::cerr << "Error: Invalid semid value '" << token << "'.\n";
                return 1;
            }
            semids.push_back(semid);
        }
        if (semids.empty()) {
            std::cerr << "No valid semid provided.\n";
            return 1;
        }
    }

    bool any_failed = false;
    for (int semid : semids) {
        try {
            BinarySemaphore::remove_set(semid);
            std::cout << "Semaphore set removed successfully!\n";
            std::cout << "  semid : " << semid << "\n";
        } catch (const std::exception& e) {
            std::cerr << "Failed to remove semaphore set " << semid << ": " << e.what() << "\n";
            any_failed = true;
        }
    }

    return any_failed ? 1 : 0;
}