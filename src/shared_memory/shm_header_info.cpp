#include "shared_memory/shared_memory.hpp"

#include <iostream>
#include <string>
#include <cstring>
#include <iomanip>


bool parse_int(const std::string& s, int& value) {
    try { size_t idx; long v = std::stol(s, &idx, 0); if (idx != s.size()) return false; value = (int)v; return true; }
    catch(...) { return false; }
}

void print_usage() { std::cout << "Usage: shm_header_info <shmid>\n"; }

int main(int argc, char* argv[]) {
    int shmid = -1;
    if (argc >= 2) {
        if (!parse_int(argv[1], shmid)) {
            std::cerr << "Error: Invalid shmid value.\n";
            print_usage();
            return 1;
        }
    } else {
        std::cout << "Enter shmid: "; std::string s; std::getline(std::cin, s);
        if (!parse_int(s, shmid)) { std::cerr << "Invalid shmid\n"; return 1; }
    }

    try {
        // Attach read-only (do not require header in attach; validate explicitly to report clear message)
        ShmAttachment att(shmid, SHM_RDONLY, false);
        void* v = att.get();
        if (!v) throw std::runtime_error("attach returned null");

        // Try to read header
        try {
            SharedMemory::validate_header(v);
            ShmHeader hdr;
            std::memcpy(&hdr, v, sizeof(ShmHeader));
            std::cout << "Shared memory header:\n";
            std::cout << "  magic     : 0x" << std::hex << std::setw(8) << std::setfill('0') << hdr.magic << std::dec << "\n";
            std::cout << "  version   : " << hdr.version << "\n";
            std::cout << "  owner UID : " << hdr.owner << "\n";
            std::cout << "  group GID : " << hdr.group << "\n";
            std::cout << "  created   : " << hdr.created << " (" << std::ctime(&hdr.created) << ")\n";
        } catch (const std::exception& e) {
            std::cout << "Header unavailable or invalid: " << e.what() << "\n";
        }

        // RAII detaches
    } catch (const std::exception& e) {
        std::cerr << "Failed to read header: " << e.what() << "\n";
        return 1;
    }

    return 0;
}