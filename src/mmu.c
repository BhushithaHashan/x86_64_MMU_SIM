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
PTE_T fill_entry(PageTable *pte_layer,uint64_t index){
    PTE_T entry = pte_layer->entries[index];
    if (!(entry & 0x000000000000001ULL))
    {
        PageTable *tbl;
        init_page_table(&tbl);
        entry = get_pointer_masked(tbl);
        pte_layer->entries[index] = entry;
        return entry;
    }
    return entry;
    
}
void *assign_mem_page(){
    void *page = (void *)syscall(SYS_mmap,NULL,4096,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_PRIVATE,-1,0);
    return page;
}
uintptr_t add_entry(uint64_t vaddr,PageTable *pte_base){
    uint64_t l4_index = get_l4_index(vaddr);
    PTE_T l3_entry = fill_entry(pte_base,l4_index);
    PageTable *l3_addr = page_entry_to_ptr(pte_base->entries[l4_index]);
    uint64_t l3_index = get_l3_index(vaddr);
    PTE_T l2_entry = fill_entry(l3_addr,l3_index);
    PageTable *l2_addr = page_entry_to_ptr(l3_addr->entries[l3_index]);
    uint64_t l2_index = get_l2_index(vaddr);
    PTE_T l1_entry = fill_entry(l2_addr,l2_index);
    PageTable *l1_addr = page_entry_to_ptr(l1_entry);
    uint64_t l1_index = get_l1_index(vaddr);
    uintptr_t page_addr = assign_mem_page();
    l1_addr->entries[l1_index] = get_pointer_masked((PageTable *)page_addr);
    return page_addr;
}
void* translate_vaddr(PageTable *pml4, uint64_t vaddr) {
    // 1. Get the L4 Entry
    PTE_T l4_entry = pml4->entries[get_l4_index(vaddr)];
    if (!(l4_entry & P_PRESENT)) return NULL;

    // 2. Move to L3
    PageTable *l3 = page_entry_to_ptr(l4_entry);
    PTE_T l3_entry = l3->entries[get_l3_index(vaddr)];
    if (!(l3_entry & P_PRESENT)) return NULL;

    // 3. Move to L2
    PageTable *l2 = page_entry_to_ptr(l3_entry);
    PTE_T l2_entry = l2->entries[get_l2_index(vaddr)];
    if (!(l2_entry & P_PRESENT)) return NULL;

    // 4. Move to L1
    PageTable *l1 = page_entry_to_ptr(l2_entry);
    PTE_T l1_entry = l1->entries[get_l1_index(vaddr)];
    if (!(l1_entry & P_PRESENT)) return NULL;

    // 5. Final Stop: Get the Physical Page + Offset
    uintptr_t phys_frame = (uintptr_t)page_entry_to_ptr(l1_entry);
    uint16_t offset = vaddr & 0xFFF; // The Bottom 12 bits

    return (void*)(phys_frame + offset);
}
int main() {
    // Initialize the Root
    PageTable *l4_root;
    init_page_table(&l4_root);
    printf("--- [MMU Simulation Started] ---\n");
    printf("L4 Root Table Physical Address: %p\n\n", (void*)l4_root);

    //Map the first virtual address
    uint64_t vaddr1 = 0x00007FFFFFFFF000;
    uintptr_t phys1 = add_entry(vaddr1, l4_root);
    
    // Store data directly into the "physical" page
    sprintf((char*)phys1, "Kernel_Secret_Data");
    printf("Mapping 1: 0x%lx -> %p (Data: %s)\n", vaddr1, (void*)phys1, (char*)phys1);

    // Map a second virtual address (Very close to the first one)
    // This should REUSE L4, L3, and L2, only creating a new L1 entry.
    uint64_t vaddr2 = vaddr1 + 4096; // Next page
    uintptr_t phys2 = add_entry(vaddr2, l4_root);
    sprintf((char*)phys2, "User_App_Data");
    printf("Mapping 2: 0x%lx -> %p (Data: %s)\n\n", vaddr2, (void*)phys2, (char*)phys2);

    //THE ULTIMATE TEST: Translate via the MMU Walk
    printf("--- [Simulating CPU Memory Access] ---\n");
    
    uint64_t test_vaddrs[] = {vaddr1, vaddr2 + 5}; // Addr 2 with an offset of 5
    for(int i = 0; i < 2; i++) {
        void* resolved = translate_vaddr(l4_root, test_vaddrs[i]);
        if(resolved) {
            printf("CPU wants 0x%lx... Translated to %p... Found Data: \"%s\"\n", 
                    test_vaddrs[i], resolved, (char*)resolved);
        } else {
            printf("CPU wants 0x%lx... Translation Failed (Page Fault)!\n", test_vaddrs[i]);
        }
    }

    return 0;
}