#ifndef DEVICES_H
#define DEVICES_H

#include <stdint.h>

#define FDT_BEGIN_NODE (0x00000001)
#define FDT_END_NODE (0x00000002)
#define FDT_PROP (0x00000003)
#define FDT_END (0x00000009)

//Source: https://devicetree-specification.readthedocs.io/en/stable/flattened-format.html
typedef struct {
    uint32_t magic;
    uint32_t totalsize;
    uint32_t off_dt_struct;
    uint32_t off_dt_strings;
    uint32_t off_mem_rsvmap;
    uint32_t version;
    uint32_t last_comp_version;
    uint32_t boot_cpuid_phys;
    uint32_t size_dt_strings;
    uint32_t size_dt_struct;
} flattened_device_tree_header_t;

typedef struct {
    uint32_t length;
    uint32_t offset_to_dt_strings;
} device_property_t;

typedef struct {
    uint64_t address;
    uint64_t size;
} fdt_reserve_entry_t;


void get_all_reserve_entries_for_devices(fdt_reserve_entry_t* entries) {
    if (NULL == entries) {
        return;
    }
}

#endif