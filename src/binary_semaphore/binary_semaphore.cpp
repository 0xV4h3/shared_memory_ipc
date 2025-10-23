#include "binary_semaphore.hpp"

#include <sys/sem.h>
#include <sys/ipc.h>
#include <sys/types.h>
#include <stdexcept>
#include <cstring>
#include <string>
#include <errno.h>
#include <vector>
#include <unistd.h>

// For union semun definition on Linux
#if !defined(__APPLE__)
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
};
#endif

int BinarySemaphore::create_set(key_t key, int nsems, int perm) {
    int semid = semget(key, nsems, IPC_CREAT | IPC_EXCL | perm);
    if (semid == -1) {
        throw std::runtime_error("Failed to create semaphore set: " + std::string(strerror(errno)));
    }
    return semid;
}

int BinarySemaphore::get_set(key_t key) {
    int semid = semget(key, 0, 0);
    if (semid == -1) {
        throw std::runtime_error("Failed to get semaphore set: " + std::string(strerror(errno)));
    }
    return semid;
}

void BinarySemaphore::init_available(int semid, unsigned short semnum) {
    union semun arg;
    arg.val = 1;
    if (semctl(semid, semnum, SETVAL, arg) == -1) {
        throw std::runtime_error("Failed to init semaphore to available (1): " + std::string(strerror(errno)));
    }
}

void BinarySemaphore::init_inuse(int semid, unsigned short semnum) {
    union semun arg;
    arg.val = 0;
    if (semctl(semid, semnum, SETVAL, arg) == -1) {
        throw std::runtime_error("Failed to init semaphore to in-use (0): " + std::string(strerror(errno)));
    }
}

void BinarySemaphore::op(int semid, unsigned short semnum, short op, short flg) {
    struct sembuf sop;
    sop.sem_num = semnum;
    sop.sem_op = op;
    sop.sem_flg = flg;
    if (semop(semid, &sop, 1) == -1) {
        throw std::runtime_error("Failed to perform semaphore operation: " + std::string(strerror(errno)));
    }
}

void BinarySemaphore::ops(int semid, const std::vector<struct sembuf>& sops) {
    if (semop(semid, const_cast<struct sembuf*>(sops.data()), sops.size()) == -1) {
        throw std::runtime_error("Failed to perform semaphore operations: " + std::string(strerror(errno)));
    }
}

void BinarySemaphore::reserve(int semid, unsigned short semnum, short flg) {
    op(semid, semnum, -1, flg);
}

void BinarySemaphore::release(int semid, unsigned short semnum, short flg) {
    op(semid, semnum, 1, flg);
}

void BinarySemaphore::try_reserve(int semid, unsigned short semnum) {
    op(semid, semnum, -1, IPC_NOWAIT);
}

void BinarySemaphore::try_release(int semid, unsigned short semnum) {
    op(semid, semnum, 1, IPC_NOWAIT);
}

void BinarySemaphore::remove_set(int semid) {
    if (semctl(semid, 0, IPC_RMID) == -1) {
        throw std::runtime_error("Failed to remove semaphore set: " + std::string(strerror(errno)));
    }
}

BinarySemaphoreInfo BinarySemaphore::get_info(int semid, unsigned short semnum) {
    struct semid_ds ds;
    union semun arg;
    arg.buf = &ds;
    if (semctl(semid, semnum, IPC_STAT, arg) == -1) {
        throw std::runtime_error("Failed to get semaphore stat: " + std::string(strerror(errno)));
    }

    BinarySemaphoreInfo info;
    info.semid = semid;
    info.semnum = semnum;
#if defined(__linux__)
    info.key = ds.sem_perm.__key;
#else
    info.key = ds.sem_perm.key;
#endif
    info.owner_uid = ds.sem_perm.uid;
    info.owner_gid = ds.sem_perm.gid;
    info.permissions = ds.sem_perm.mode & 0777;
    info.last_op_time = ds.sem_otime;
    info.last_change_time = ds.sem_ctime;

    int val = semctl(semid, semnum, GETVAL);
    if (val == -1) throw std::runtime_error("Failed to get semaphore value: " + std::string(strerror(errno)));
    info.value = val;

    int pid = semctl(semid, semnum, GETPID);
    info.last_pid = (pid == -1) ? 0 : pid;
    int ncnt = semctl(semid, semnum, GETNCNT);
    info.ncnt = (ncnt == -1) ? 0 : ncnt;
    int zcnt = semctl(semid, semnum, GETZCNT);
    info.zcnt = (zcnt == -1) ? 0 : zcnt;

    return info;
}