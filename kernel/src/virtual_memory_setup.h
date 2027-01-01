#ifndef VIRT_MEM_SETUP_H
#define VIRT_MEM_SETUP_H

#define UART_PHYSICAL_ADDRESS (0x09000000ULL)
#define UART_VIRTUAL_ADDRESS (0xffffd00000000000ULL)
#define INTEL_HDA_PHYSICAL_ADDRESS (0x10000000UL)
#define INTEL_HDA_VIRTUAL_ADDRESS (0xffffff0000000000ULL)
#define ECAM_PHYSICAL_ADDRESS (0x4010000000) // PCI-E stuff
#define ECAM_VIRTUAL_ADDRESS (0xfffffff000000000ULL)

#define HEAP_PHYSICAL_ADDRESS (0x100000000UL)

#define CORB_PHYSICAL_ADDRESS (0x80000000UL)
#define CORB_VIRTUAL_ADDRESS (0xfffffffff0000000ULL)


#define VMM_WRITE       (1u << 0)
#define VMM_EXEC        (1u << 1)
#define VMM_USER        (1u << 2)
#define VMM_DEVICE      (1u << 3)
#define VMM_FRAMEBUFFER (1u << 4)

// Descriptor bits.
#define PTE_VALID       (1ULL << 0)
#define PTE_TABLE       (1ULL << 1) // levels 0-2: points to the next table
#define PTE_PAGE        (1ULL << 1) // level 3: must also be set
#define PTE_ATTR(n)     ((uint64_t)(n) << 2) // index into MAIR_EL1
#define PTE_USER        (1ULL << 6)  // AP[1]: EL0 may access
#define PTE_READONLY    (1ULL << 7)  // AP[2]
#define PTE_INNER_SHARE (3ULL << 8)
#define PTE_AF          (1ULL << 10) // access flag; faults on use if clear
#define PTE_NOT_GLOBAL  (1ULL << 11) // tagged with an ASID
#define PTE_PXN         (1ULL << 53) // no execution at EL1
#define PTE_UXN         (1ULL << 54) // no execution at EL0
#define PTE_ADDR_MASK   0x0000fffffffff000ULL


#define MAIR_NORMAL      0
#define MAIR_FRAMEBUFFER 1
#define MAIR_DEVICE      2

#define READ_SYSREG(reg) ({ \
    uint64_t v_; \
    asm volatile ("MRS %0, " #reg : "=r"(v_)); \
    v_; \
})
#define WRITE_SYSREG(reg, value) \
    asm volatile ("MSR " #reg ", %0" :: "r"((uint64_t)(value)) : "memory")

extern char __requests_start[], __requests_end[];
extern char __text_start[], __text_end[];
extern char __rodata_start[], __rodata_end[];
extern char __data_start[], __data_end[];

void switch_page_tables(uint64_t ident_root, uint64_t kernel_root,
                        uint64_t empty_root, uint64_t trampoline_phys);
void ttbr1_trampoline(void);

uint64_t kernel_root;

static struct limine_memmap_response *map;
static uint64_t hhdm;
static uint64_t entry_index;
static uint64_t offset;

void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    map = memmap;
    hhdm = hhdm_offset;
}

void *physical_to_virtual_adress(uint64_t physical_address) {
    return (void *)(physical_address + hhdm);
}

uint64_t pmm_alloc_page(void) {
    for (; entry_index < map->entry_count; entry_index++, offset = 0) {
        struct limine_memmap_entry *e = map->entries[entry_index];
        if (e->type == LIMINE_MEMMAP_USABLE && offset < e->length) {
            uint64_t physical_address = e->base + offset;
            offset += PAGE_SIZE;
            memset(physical_to_virtual_adress(physical_address), 0, PAGE_SIZE);
            return physical_address;
        }
    }

    for (;;) {
        asm volatile ("wfi");
    }
}


static uint64_t *walk(uint64_t root, uint64_t virtual_address, bool create) {
    uint64_t *table = (uint64_t*)physical_to_virtual_adress(root);

    for (int shift = 39; shift > 12; shift -= 9) {
        uint64_t *entry = &table[(virtual_address >> shift) & 0x1ff];

        if (!(*entry & PTE_VALID)) {
            if (!create) {
                return NULL;
            }
            uint64_t next = pmm_alloc_page();

            asm volatile ("dsb ishst" ::: "memory");
            *entry = next | PTE_TABLE | PTE_VALID;
        }

        table = (uint64_t*)physical_to_virtual_adress(*entry & PTE_ADDR_MASK);
    }

    return &table[(virtual_address >> 12) & 0x1ff];
}

static uint64_t make_pte(uint64_t physical_address, uint32_t flags) {
    uint64_t pte = (physical_address & PTE_ADDR_MASK) | PTE_VALID | PTE_PAGE | PTE_AF;

    if (flags & VMM_DEVICE) {
        pte |= PTE_ATTR(MAIR_DEVICE);
    } else if (flags & VMM_FRAMEBUFFER) {
        pte |= PTE_ATTR(MAIR_FRAMEBUFFER) | PTE_INNER_SHARE;
    } else {
        pte |= PTE_ATTR(MAIR_NORMAL) | PTE_INNER_SHARE;
    }

    if (!(flags & VMM_WRITE)) {
        pte |= PTE_READONLY;
    }

    if (flags & VMM_USER) {
        // The kernel never executes user pages.
        pte |= PTE_USER | PTE_NOT_GLOBAL | PTE_PXN;
        if (!(flags & VMM_EXEC)) {
            pte |= PTE_UXN;
        }
    } else {
        pte |= PTE_UXN;
        if (!(flags & VMM_EXEC)) {
            pte |= PTE_PXN;
        }
    }

    return pte;
}

bool vmm_map_page(uint64_t root, uint64_t virtual_address, uint64_t physical_address, uint32_t flags) {
    uint64_t *entry = walk(root, virtual_address, true);
    uint64_t pte = make_pte(physical_address, flags);

    if (*entry & PTE_VALID) {
        return *entry == pte;
    }

    *entry = pte;

   asm("dsb ishst; isb" ::: "memory");
    return true;
}

bool vmm_unmap_page(uint64_t root, uint64_t virtual_address) {
    uint64_t *entry = walk(root, virtual_address, false);
    if (entry == NULL || !(*entry & PTE_VALID)) {
        return false;
    }

    *entry = 0;

    uint64_t operand = (virtual_address >> 12) & ((1ULL << 44) - 1);
   asm(
        "dsb ishst\n"
        "tlbi vaae1is, %0\n"
        "dsb ish\n"
        "isb"
        :: "r"(operand) : "memory");
    return true;
}

bool vmm_translate(uint64_t root, uint64_t virtual_address, uint64_t *physical_address) {
    uint64_t *entry = walk(root, virtual_address, false);
    if (entry == NULL || !(*entry & PTE_VALID)) {
        return false;
    }

    *physical_address = (*entry & PTE_ADDR_MASK) | (virtual_address & (PAGE_SIZE - 1));
    return true;
}

static void must_map(uint64_t root, uint64_t virtual_address, uint64_t physical_address, uint32_t flags) {
    if (!vmm_map_page(root, virtual_address, physical_address, flags)) {
        for (;;) {
           asm("wfi");
        }
    }
}

static void map_kernel_part(struct limine_executable_address_response *kaddr,
                            char *start, char *end, uint32_t flags) {
    for (uint64_t virtual_address = (uint64_t)start; virtual_address < (uint64_t)end; virtual_address += PAGE_SIZE) {
        uint64_t physical_address = virtual_address - kaddr->virtual_base + kaddr->physical_base;
        must_map(kernel_root, virtual_address, physical_address, flags);
    }
}


static void map_hhdm(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        uint32_t flags = VMM_WRITE;

        switch (entry->type) {
        case LIMINE_MEMMAP_USABLE:
        case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:
        case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES:
        case LIMINE_MEMMAP_ACPI_RECLAIMABLE:
        case LIMINE_MEMMAP_ACPI_NVS:
        case LIMINE_MEMMAP_RESERVED_MAPPED:
            break;
        case LIMINE_MEMMAP_FRAMEBUFFER:
            flags |= VMM_FRAMEBUFFER;
            break;
        default:
            continue;
        }

        uint64_t start = entry->base & ~(PAGE_SIZE - 1);
        uint64_t end = (entry->base + entry->length + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
        for (uint64_t physical_address = start; physical_address < end; physical_address += PAGE_SIZE) {
            must_map(kernel_root, physical_address + hhdm_offset, physical_address, flags);
        }
    }
}

static void setup_translation_registers(void) {
    uint64_t mair = READ_SYSREG(mair_el1);
    mair &= ~(0xffULL << (8 * MAIR_DEVICE));
    WRITE_SYSREG(mair_el1, mair);

    uint64_t ips = READ_SYSREG(id_aa64mmfr0_el1) & 0xf;
    if (ips > 5) {
        ips = 5;
    }

    uint64_t tcr =
          (16ULL << 0)   // T0SZ: 48-bit lower half
        | (1ULL << 8)    // IRGN0: table walks are write-back cacheable
        | (1ULL << 10)   // ORGN0
        | (3ULL << 12)   // SH0: inner shareable
        | (0ULL << 14)   // TG0: 4KiB
        | (16ULL << 16)  // T1SZ: 48-bit higher half
        | (1ULL << 24)   // IRGN1
        | (1ULL << 26)   // ORGN1
        | (3ULL << 28)   // SH1
        | (2ULL << 30)   // TG1: 4KiB (encoded differently from TG0!)
        | (ips << 32);   // IPS
    WRITE_SYSREG(tcr_el1, tcr);
   asm("isb");
}

void vmm_init(struct limine_memmap_response *memmap,
              struct limine_executable_address_response *kaddr,
              uint64_t hhdm_offset) {
    kernel_root = pmm_alloc_page();


    map_kernel_part(kaddr, __requests_start, __requests_end, VMM_WRITE);
    map_kernel_part(kaddr, __text_start, __text_end, VMM_EXEC);
    map_kernel_part(kaddr, __rodata_start, __rodata_end, 0);
    map_kernel_part(kaddr, __data_start, __data_end, VMM_WRITE);

    map_hhdm(memmap, hhdm_offset);

    for (size_t page_count = 0; page_count < 17; page_count++) {
        must_map(kernel_root, ECAM_VIRTUAL_ADDRESS + (page_count * PAGE_SIZE),
            ECAM_PHYSICAL_ADDRESS + (page_count * PAGE_SIZE), VMM_WRITE | VMM_DEVICE);
    }
    must_map(kernel_root, UART_VIRTUAL_ADDRESS, UART_PHYSICAL_ADDRESS, VMM_WRITE | VMM_DEVICE);
    must_map(kernel_root, INTEL_HDA_VIRTUAL_ADDRESS, INTEL_HDA_PHYSICAL_ADDRESS, VMM_WRITE | VMM_DEVICE);
    must_map(kernel_root, CORB_VIRTUAL_ADDRESS, CORB_PHYSICAL_ADDRESS, VMM_WRITE | VMM_DEVICE);

    for (size_t page_count = 0; page_count < HEAP_SIZE_IN_PAGES; page_count++) {
        must_map(kernel_root, HEAP_VIRTUAL_ADDRESS + (page_count * PAGE_SIZE),
            HEAP_PHYSICAL_ADDRESS + (page_count * PAGE_SIZE), VMM_WRITE);
    }

    uint64_t empty_root = pmm_alloc_page();
    uint64_t ident_root = pmm_alloc_page();
    uint64_t trampoline = (uint64_t)ttbr1_trampoline
                        - kaddr->virtual_base + kaddr->physical_base;
    must_map(ident_root, trampoline, trampoline, VMM_EXEC);

    setup_translation_registers();
    switch_page_tables(ident_root, kernel_root, empty_root, trampoline);

    WRITE_SYSREG(ttbr0_el1, empty_root);
    asm("isb; tlbi vmalle1; dsb nsh; isb" ::: "memory");
}

#endif