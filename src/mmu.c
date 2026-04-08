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
#define P_NO_EXEC (1ULL << 63)
#define INDEX_MASK 0x1FF

typedef uint64_t PTE_T;
typedef struct 
{
    PTE_T entries[ENTRIES];
}PageTable;

static PageTable* allocate_phys_page() {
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
void init_page_table(PageTable **p){
    *p = allocate_phys_page();
    
}
uintptr_t get_pointer_masked(PageTable *ptr){
    return (uintptr_t)ptr | P_NO_EXEC | P_PRESENT;
}
PageTable * page_entry_to_ptr(uintptr_t pte){
    return (PageTable *)(pte & 0x000FFFFFFFFFF000ULL);
}
int main(){

    uint64_t vaddress = 0x00007FFFFFFFF000;
    PageTable *l4;
    init_page_table(&l4);
    uint64_t l4_index = get_l4_index(vaddress);
    printf("%ld\n",l4_index);
    PageTable *l3;
    init_page_table(&l3);
    printf("%p\n",l3);
    uintptr_t masked_l3_table_entry = get_pointer_masked(l3);
    l4->entries[l4_index] = masked_l3_table_entry;
    printf("%p\n",page_entry_to_ptr(l4->entries[l4_index]));

}
