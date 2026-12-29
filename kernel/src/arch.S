// Kernel entry point, exception vectors and the page table switch.

    .section .text
    .global _start
_start:
    // Limine may enter us using SP_EL0 (PSTATE.SP = 0). Exceptions always
    // switch to SP_ELx, which would then be garbage. Move our stack there.
    mov     x9, sp
    msr     spsel, #1
    mov     sp, x9
    b       kmain

// void switch_page_tables(uint64_t ident_root, uint64_t kernel_root,
//                         uint64_t empty_root, uint64_t trampoline_phys);
//
// Replacing TTBR1 while executing out of TTBR1 risks TLB conflicts, so jump to
// an identity mapped (TTBR0) copy of the address of the code below first.
    .global switch_page_tables
switch_page_tables:
    dsb     ish                 // all table writes are visible to the walker
    msr     ttbr0_el1, x0
    isb
    tlbi    vmalle1
    dsb     nsh
    isb
    br      x3                  // continue at the trampoline's PHYSICAL address

// Runs from the identity mapping. Must not touch the stack or any data, as
// those live in the higher half, which briefly does not exist.
    .section .trampoline, "ax"
    .balign 4096
    .global ttbr1_trampoline
ttbr1_trampoline:
    msr     ttbr1_el1, x2       // break: empty tables
    isb
    tlbi    vmalle1
    dsb     nsh
    isb
    msr     ttbr1_el1, x1       // make: our tables
    isb
    ret                         // x30 is still the higher half return address

// 16 vectors of 0x80 bytes each. All of them are fatal here, so no registers
// are saved; a real kernel must save them before calling C.
    .section .vectors, "ax"
    .balign 2048
    .global exception_vectors
exception_vectors:
    .set    vector, 0
    .rept   16
    .balign 128
    mov     x0, #vector
    mrs     x1, esr_el1
    mrs     x2, elr_el1
    mrs     x3, far_el1
    b       exception_handler
    .set    vector, vector + 1
    .endr
