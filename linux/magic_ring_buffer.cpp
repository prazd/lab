#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <pthread.h>
#include <assert.h>
#include <string.h>
#include <stdatomic.h>
#include <linux/userfaultfd.h>
#include <iostream>
#include <cassert>

constexpr size_t PAGE_SZ = 4096;

struct RingBuffer {
    unsigned char* addr{};
    int fd{};
    RingBuffer(): fd(memfd_create("magic_ring_buffer", 0)){
        ftruncate(fd, PAGE_SZ);
        addr = (unsigned char*)mmap(nullptr, PAGE_SZ * 2, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        mmap(addr, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        mmap(((unsigned char*)addr) + PAGE_SZ, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    }
    /*TODO*/
    ~RingBuffer(){
        munmap(addr, PAGE_SZ * 2);
        close(fd);
    }
};

void test(){
    int fd = memfd_create("test", 0);
    ftruncate(fd, PAGE_SZ);
    auto addr = mmap(nullptr, PAGE_SZ * 2, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    auto fp = (unsigned char*)mmap(addr, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    auto sp = (unsigned char*)mmap(((unsigned char*)addr) + PAGE_SZ, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
    *fp = 42;
    assert(*fp == *sp);
    munmap(addr, PAGE_SZ * 2);
    close(fd);
}

int main(){
    test();
    RingBuffer rg;
}
