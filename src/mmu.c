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

#define INDEX_MASK 0x1FF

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

uint64_t get_l4_index(uint64_t vaddr){
    return vaddr >> 39 & INDEX_MASK;
}
uint64_t get_l3_index(uint64_t vaddr){
    return vaddr >> 30 & INDEX_MASK;
}
uint64_t get_l2_index(uint64_t vaddr){
    return vaddr >> 21 & INDEX_MASK;
}
uint64_t get_l1_index(uint64_t vaddr){
    return vaddr >> 12 & INDEX_MASK;
}
void init_page_table(PageTable **p[4]){
    for (size_t i = 0; i < 4; i++)
    {
        *p[i] = allocate_phys_page();
    }
    
}
int main(){


    PageTable *l4,*l3,*l2,*l1;
    PageTable **pt[] = {&l4,&l3,&l2,&l1};
    init_page_table(pt);
    


}
