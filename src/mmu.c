#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#include <stdint.h>

// x86_64 Paging Constants
#define ENTRIES 512
#define PAGE_SIZE 4096

// PTE Flags (The "Metadata" bits 0-2)
#define P_PRESENT (1ULL << 0)
#define P_RW      (1ULL << 1)
#define P_USER    (1ULL << 2)

typedef uint64_t PTE_T;
typedef struct 
{
    PTE_T entries[ENTRIES];
}PageTable;

PageTable* allocate_phys_page() {
    void* page = (void*)syscall(SYS_mmap, NULL, 4096, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    
    if (page == (void*)-1) {
        return NULL; 
    }
    return (PageTable*)page;
}
