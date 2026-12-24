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
#include <iterator>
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

    struct Iter{
       using iterator_category = std::random_access_iterator_tag;
       using value_type = T;
       using difference_type = std::ptrdiff_t;
       using pointer = T*;
       using reference = T&;
       using const_reference = const T&;
    private:
       pointer it;
    public:    
       Iter() = default;
       Iter(pointer it): it(it){}
       reference operator*()const{return *it;}
       reference operator[](difference_type i)const{return *(it + i);}
       difference_type operator-(const Iter& rhs)const{return it - rhs.it;}
       Iter operator+(difference_type n)const{return Iter{it + n};}
       Iter operator-(difference_type n)const{return Iter{it - n};}
       Iter& operator+=(difference_type n){it += n;return *this;}
       Iter& operator-=(difference_type n){it -= n;return *this;}
       Iter& operator++(){++it; return *this;}
       Iter& operator--(){--it; return *this;}
       Iter operator++(int){auto tmp = it; this->operator++(); return Iter{tmp};}
       Iter operator--(int){auto tmp = it; this->operator--(); return Iter{tmp};}
       friend Iter operator+(difference_type n, const Iter& it){return it + n;};
       auto operator<=>(const Iter& rhs) const = default;
    };

    RingBuffer(): fd(memfd_create("magic_ring_buffer", 0)){
        ftruncate(fd, PAGE_SZ);
        addr = (unsigned char*)mmap(nullptr, PAGE_SZ * 2, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        mmap(addr, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        mmap(((unsigned char*)addr) + PAGE_SZ, PAGE_SZ, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0);
        head = reinterpret_cast<T*>(addr);
        tail = head;
    }
    
    // TODO: rule of five

    static inline void inc(auto& ptr, auto& addr){
        ptr = (ptr == ((T*)(addr + PAGE_SZ))-1) ? reinterpret_cast<T*>(addr) : ptr + 1;
    }
    
    static inline void dec(auto& ptr, auto& addr){
        ptr = ((void*)ptr == (void*)(addr)) ? reinterpret_cast<T*>(addr + PAGE_SZ)-1 : ptr - 1;
    }

    T front() const {return *head;}
    T back() const {
        auto t = tail;
        dec(t, addr);
        return *t;
    }
    void push(T val){
        *tail = val;
        if (head == tail && sz == cap) inc(head, addr);
        inc(tail, addr);
        sz += (sz != cap);
    }
    void pop(){
        if (!sz) return;
        dec(tail, addr);
        sz -= (bool(sz));
    }
    size_t size() const {return sz;}

    void copy(const auto& arr){
        auto arr_sz = std::size(arr);
        if (arr_sz > cap) return;
        std::copy(std::begin(arr), std::end(arr), tail);
        bool overflow = (void*)(tail + arr_sz) >= (void*)(addr + PAGE_SZ);
        sz = std::min(sz + arr_sz, cap);
        tail = (overflow) ? ((T*)(addr) + ((tail + arr_sz) - ((T*)(addr + PAGE_SZ)))) : tail + arr_sz;
        head = (sz == cap) ? tail : head;
    }

    auto begin() {return Iter{head};}
    auto end(){return Iter{tail <= head && sz ? tail + cap : tail};}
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
    static_assert(std::random_access_iterator<RingBuffer<long>::Iter>);
    
    assert(rg.size() == 0);
    rg.push(10);
    assert(rg.size() == 1);
    for (size_t i = 0; i != 511; ++i) rg.push(22);
    assert(rg.size() == 512);

    rg.clear();
    assert(rg.size() == 0);
    std::array<long,512> arr{};
    std::fill(arr.begin(), arr.end(), 512);
    rg.copy(arr);
    assert(rg.size() == 512);
    assert(rg.front() == 512);
    assert(rg.back() == 512);  
    size_t i = 0;
    for (auto el: rg) assert(el == 512);
    std::array<long,256> arr2{};
    std::fill(arr2.begin(), arr2.end(), 256);
    rg.copy(arr2);
    assert(rg.size() == 512);
    assert(rg.front() == 512);
    assert(rg.back() == 256);
    auto ptr = (long*)rg.addr;
    for (size_t i = 1; i != 256; ++i){
        assert(*(ptr + i) == 256);
        assert(*(ptr + 256 + i) == 512);
    }
}