# x86_64 Paging Explained: How Your Computer Lies About Memory

## What is this?

This is a **simple, no‑fluff simulator** that shows how an x86_64 CPU turns a *virtual address* (what your program thinks it sees) into a *physical address* (the real RAM location).  

You will learn:
- Why virtual addresses are **not really 64‑bits** (only 48 bits are used).
- How the OS cleverly **reuses page tables** (L4, L3, L2) to save memory.
- What the **last 12 bits** of an address are for, and how the **offset** works.
- Which **register** holds the physical memory base of every process (the `CR3` register, stored in the `task_struct`).

The code is written in raw C – no `malloc`, no fancy bit‑fields, just bit‑shifting and masks.

---

## The one register that keeps the real physical base

Inside the CPU there is a special register called **`CR3`** (Control Register 3).  
It contains the **physical address** of the **PML4 table** – the very top of the page table hierarchy.

When the OS switches from one program to another (a “context switch”), it puts the new program’s page table base address into `CR3`.  
In the Linux kernel, that address lives in the `task_struct` for each process (in the `mm_struct → pgd` field). So `CR3` is the hardware’s way of knowing **where the real physical memory map starts**.

---

## Why virtual addresses are not 64‑bit (and how the OS cheats)

Even though we say “64‑bit CPU”, **virtual addresses only use 48 bits** (bits 0‑47).  
Bits 48 through 63 must all be the same – either all `0` or all `1` (this is called *canonical form*).  
So the real address space is “only” 256 TB, not the impossible 16 exabytes.

**Why do that?**  
Because 48 bits are more than enough for today’s computers, and it keeps page tables smaller.  
The remaining 16 bits (2 bytes) are just “left over” – they are ignored by the paging hardware.

---

## How the OS cleverly reuses page tables to save memory

A full set of page tables for a single program can be huge (one PML4, 512 PDPT entries, etc.).  
But the OS does not create brand‑new tables every time you ask for memory.

Instead, when you allocate a new virtual address, the OS tries to **reuse existing L4, L3, and L2 tables** if the address belongs to a region that already has those tables.  

For example:
- If you have already mapped addresses in the same **1 GB** block (same L2 table), a new allocation can use the **same L4, L3, and L2 tables** – only the final L1 (page table) might be new.
- This sharing drastically reduces the total page table memory across many allocations.

In this simulator, you will see exactly that: the code walks down the tables, and **only creates a new table if the entry is missing**.

---

## What is the “offset” and the last 12 bits?

A 4 KB page of memory (the smallest unit the MMU handles) has **4096 bytes**.  
The last 12 bits of any virtual address (bits 0‑11) tell you **which byte inside that 4 KB page** you are accessing.

These 12 bits are called the **page offset**.  
They are never translated – they just point into the physical page.

**Example:**  
Virtual address `0x7F00` (binary: `0111 1111 0000 0000`)  
- The last 12 bits = `0x700` (the 1792nd byte inside the page).  
- The rest of the bits (12‑47) are used to walk the page tables.

So the 12 offset bits look like a simple number from `0x000` to `0xFFF`.  
The “left corner” (bits 48‑63) are **all zeros** for most normal addresses – those 2 leftover bytes are simply ignored.

---
### The 64-Bit Breakdown

| Range | Size | Purpose | Logic |
| :--- | :--- | :--- | :--- |
| **Bits 52–63** | **12 Bits** | **The "Left Corner"** | Contains the **NX (No-Execute)** bit and 11 bits for the OS to play with (like Swap info). |
| **Bits 12–51** | **40 Bits** | **The "Meat"** | This is the **Physical Frame Number**. It’s the address of the next table or data page. |
| **Bits 0–11** | **12 Bits** | **The "Right Corner"** | Contains the **Hardware Flags** (Present, Read/Write, User/Supervisor, etc.). |


### Why the math is "Perfect"
You noticed that $40 + 12 + 12 = 64$. 

1.  **The Middle (40 bits):** Since we always point to 4KB aligned pages, we don't need to store the bottom 12 bits of the address (they are always zero). So, those 40 bits actually represent a **52-bit physical address space** ($40 + 12 = 52$). 
2.  **The Right (12 bits):** Because those bottom 12 address bits were "useless zeros," we reclaimed that space for **Permissions**.
3.  **The Left (12 bits):** We used the remaining top space for **Security (NX)** and **OS Tracking**.

### The "Ghost" Bits
When the CPU hardware actually uses that 40-bit "Meat" to find a page in your RAM, it internally does this:
* It takes the **40 bits**.
* It appends **twelve 0s** to the right.
* It appends **twelve 0s** to the left.
* **Result:** A clean 64-bit physical pointer that it sends to the memory controller.
---
## How the simulator works

When you ask to map a virtual address, the code:
1. Reads the `CR3` register (simulated – in real life, the CPU does this).
2. Splits the virtual address into:
   - 9 bits for L4 index
   - 9 bits for L3 index
   - 9 bits for L2 index
   - 9 bits for L1 index
   - 12 bits for offset
3. Walks down the tables, creating new ones when missing (lazy allocation).
4. Applies protection flags: **Present**, **User/Supervisor**, **NX (No‑Execute)**.
5. Finally extracts the physical address and the offset.

The code does **not** rely on the OS’s `malloc` – it uses raw `mmap` syscalls to simulate physical memory frames.

---

## Running the code

```bash
gcc mmu.c -o mmu
./mmu
```

You will see a full walkthrough: allocating a root table, mapping a high‑memory address, and a manual “CPU walk” that finds a secret string inside a physical frame.

---

## Is this useful?

- If you want to build a web app ? probably not.
- If you want to understand why your computer feels like it has 16 GB of RAM when a thousand processes are running ? **yes**.
- If you want to see how the kernel hides in the “higher half” of memory, and how paging makes virtual memory possible ? **this is for you**.

Now go and see the lies your computer tells you about memory.