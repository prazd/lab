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
#include <array>
#include <iostream>
#include <cassert>

constexpr size_t PAGE_SZ = 4096;

template <std::integral T>
struct RingBuffer {
    unsigned char* addr{};
    T* head{};
    T* tail{};
    size_t cap = PAGE_SZ / sizeof(T);
    size_t sz{};
    int fd{};
    RingBuffer(): fd(memfd_create("magic_ring_buffer", 0)){
        ftruncate(fd, PAGE_SZ);
        addr = (unsigned char*)mmap(nullptr, PAGE_SZ * 2, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        mmap(addr, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        mmap(((unsigned char*)addr) + PAGE_SZ, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        head = reinterpret_cast<T*>(addr);
        tail = head;
    } 
    void inc(auto& ptr){
        ptr = ((void*)ptr == (void*)(addr + PAGE_SZ)) ? reinterpret_cast<T*>(addr) : ptr + 1;
    }
    void dec(auto& ptr){
        ptr = ((void*)ptr == (void*)(addr)) ? reinterpret_cast<T*>(addr + PAGE_SZ-1) : ptr - 1;
    }
    bool tail_gt_head() const {
        return tail > head;
    }
    T front() const {
        return *head;
    }
    T back() const {
        return *(tail - 1);
    }
    void push(T val){
        *tail = val;
        inc(tail);
        if (head == tail) inc(head);
        sz += (sz != cap);
    }
    void pop(){
        if (head == tail) return;
        dec(tail);
        sz -= (bool(sz));
    }
    size_t size() const {
        return sz;
    }
    // TODO: debug
    void copy(const auto& arr){
        auto arr_sz = std::size(arr);
        if (arr_sz > PAGE_SZ) return;
        std::copy(std::begin(arr), std::end(arr), tail);
        bool overflow = (void*)(tail + arr_sz) > (void*)(addr + PAGE_SZ);
        sz = std::min(sz + arr_sz, cap);
        tail = (overflow) ? ((T*)(addr) + ((tail + arr_sz) - ((T*)(addr + PAGE_SZ))) + 1) : tail + arr_sz;
        head = (sz == cap) ? tail - 1 : head;
    }
    // TODO: add iter
    void clear(){
        head = tail = (T*)(addr);
        sz = 0;
    }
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
    RingBuffer<long> rg;
    assert(rg.size() == 0);
    rg.push(10);
    assert(rg.size() == 1);
    for (size_t i = 0; i != 511; ++i) rg.push(22);
    assert(rg.size() == 512);
    assert(rg.tail_gt_head());
    rg.push(22);
    assert(rg.size() == 512);
    assert(!rg.tail_gt_head());
    rg.pop();
    assert(rg.tail_gt_head());


    rg.clear();
    assert(rg.size() == 0);
    std::array<long,512> arr{};
    std::fill(arr.begin(), arr.end(), 512);
    rg.copy(arr);
    assert(rg.size() == 512);
    assert(rg.front() == 512);
    assert(rg.back() == 512);  
#if 0
    // TODO: debug
    std::array<long,256> arr2{};
    std::fill(arr.begin(), arr.end(), 256);
    rg.copy(arr2);
    assert(rg.size() == 512);
    assert(rg.front() == 512);
    assert(rg.back() == 256);
    auto ptr = (long*)rg.addr;
    for (size_t i = 0; i != 255; ++i){
        assert(*(ptr + i) == 256);
        assert(*(ptr + 256 + i) == 512);
    }
#endif    
}
