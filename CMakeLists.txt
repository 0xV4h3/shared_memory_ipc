cmake_minimum_required(VERSION 3.10)
project(shared_memory_ipc)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

include_directories(${SRC_DIR})

add_library(binary_semaphore STATIC
    ${SRC_DIR}/binary_semaphore/binary_semaphore.cpp
)
target_include_directories(binary_semaphore PUBLIC ${SRC_DIR})

add_library(shared_memory STATIC
    ${SRC_DIR}/shared_memory/shared_memory.cpp
)
target_include_directories(shared_memory PUBLIC ${SRC_DIR})
target_link_libraries(shared_memory PRIVATE binary_semaphore)

add_executable(shm_create ${SRC_DIR}/shared_memory/shm_create.cpp)
target_link_libraries(shm_create PRIVATE shared_memory)

add_executable(shm_writer ${SRC_DIR}/shared_memory/shm_writer.cpp)
target_link_libraries(shm_writer PRIVATE shared_memory binary_semaphore)

add_executable(shm_reader ${SRC_DIR}/shared_memory/shm_reader.cpp)
target_link_libraries(shm_reader PRIVATE shared_memory binary_semaphore)

add_executable(shm_rm ${SRC_DIR}/shared_memory/shm_rm.cpp)
target_link_libraries(shm_rm PRIVATE shared_memory)

add_executable(shm_info ${SRC_DIR}/shared_memory/shm_info.cpp)
target_link_libraries(shm_info PRIVATE shared_memory)

add_executable(shm_init ${SRC_DIR}/shared_memory/shm_init.cpp)
target_link_libraries(shm_init PRIVATE binary_semaphore)

add_executable(shm_wait_init ${SRC_DIR}/shared_memory/shm_wait_init.cpp)
target_link_libraries(shm_wait_init PRIVATE shared_memory)

add_executable(shm_attach ${SRC_DIR}/shared_memory/shm_attach.cpp)
target_link_libraries(shm_attach PRIVATE shared_memory)

add_executable(shm_header_info ${SRC_DIR}/shared_memory/shm_header_info.cpp)
target_link_libraries(shm_header_info PRIVATE shared_memory)

add_executable(semaphore_rm ${SRC_DIR}/binary_semaphore/semaphore_rm.cpp)
target_link_libraries(semaphore_rm PRIVATE binary_semaphore)