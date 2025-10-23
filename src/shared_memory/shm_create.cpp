#include "shared_memory.hpp"

#include <iostream>
#include <string>
#include <sstream>
#include <pwd.h>
#include <grp.h>
#include <unistd.h>

bool parse_key_t(const std::string& s, key_t& key) {
    try {
        size_t idx;
        long k = std::stol(s, &idx, 0);
        if (idx != s.size() || k < 0) return false;
        key = static_cast<key_t>(k);
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_size(const std::string& s, size_t& out) {
    try {
        size_t idx;
        long v = std::stol(s, &idx, 0);
        if (idx != s.size() || v <= 0) return false;
        out = static_cast<size_t>(v);
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_permissions(const std::string& s, unsigned short& perms) {
    try {
        size_t idx;
        perms = static_cast<unsigned short>(std::stoul(s, &idx, 8));
        return idx == s.size();
    } catch (...) {
        return false;
    }
}

std::string get_username(uid_t uid) {
    struct passwd *pw = getpwuid(uid);
    return pw ? pw->pw_name : std::to_string(uid);
}

std::string get_groupname(gid_t gid) {
    struct group *gr = getgrgid(gid);
    return gr ? gr->gr_name : std::to_string(gid);
}

void print_usage() {
    std::cout << "Usage: shm_create <key> <size> [permissions]\n";
}

int main(int argc, char* argv[]) {
    key_t key = -1;
    size_t size = 0;
    unsigned short perms = 0600;

    if (argc >= 3) {
        if (!parse_key_t(argv[1], key) || !parse_size(argv[2], size)) {
            std::cerr << "Invalid arguments\n";
            print_usage();
            return 1;
        }
        if (argc >= 4) {
            if (!parse_permissions(argv[3], perms)) {
                std::cerr << "Invalid permissions\n";
                return 1;
            }
        }
    } else {
        std::cout << "Enter shared memory key (integer): ";
        std::string key_str; std::getline(std::cin, key_str);
        if (!parse_key_t(key_str, key)) { std::cerr << "Invalid key\n"; return 1; }
        std::cout << "Enter segment size (bytes): ";
        std::string size_str; std::getline(std::cin, size_str);
        if (!parse_size(size_str, size)) { std::cerr << "Invalid size\n"; return 1; }
        std::cout << "Enter permissions (octal, default 0600): ";
        std::string perm_str; std::getline(std::cin, perm_str);
        if (!perm_str.empty() && !parse_permissions(perm_str, perms)) { std::cerr << "Invalid perms\n"; return 1; }
    }

    try {
        int shmid = SharedMemory::create(key, size, perms);

        void* addr = SharedMemory::attach(shmid, 0, false);
        try {
            SharedMemory::write_header(addr);
            SharedMemory::detach(addr);
        } catch (...) {
            SharedMemory::detach(addr);
            throw;
        }

        try {
            ShmSegmentInfo info = SharedMemory::get_info(shmid);
            std::cout << "Shared memory created successfully!\n";
            std::cout << "  shmid       : " << info.shmid << "\n";
            std::cout << "  key         : " << info.key << "\n";
            std::cout << "  size        : " << info.size << "\n";
            std::cout << "  owner       : " << get_username(info.owner_uid) << " (UID " << info.owner_uid << ")\n";
            std::cout << "  group       : " << get_groupname(info.owner_gid) << " (GID " << info.owner_gid << ")\n";
            std::cout << "  permissions : 0" << std::oct << info.permissions << std::dec << "\n";
            std::cout << "  nattch      : " << info.nattch << "\n";
            std::cout << "  lpid        : " << info.lpid << "\n";
        } catch (const std::exception& e) {
            std::cout << "Shared memory created successfully!\n";
            std::cout << "  shmid       : " << shmid << "\n";
            std::cout << "  key         : " << key << "\n";
            std::cout << "  size        : " << size << "\n";
            std::cout << "  permissions : 0" << std::oct << perms << std::dec << "\n";
            std::cout << "  Info unavailable due to permission restrictions.\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to create shared memory: " << e.what() << "\n";
        return 1;
    }

    return 0;
}