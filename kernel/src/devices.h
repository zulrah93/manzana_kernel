#ifndef DEVICES_H
#define DEVICES_H

#include <stdint.h>

#define FDT_BEGIN_NODE (0x00000001)
#define FDT_END_NODE (0x00000002)
#define FDT_NOP (0x00000004)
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
    uint32_t length; // Length of data after this property in bytes can be zero thus empty property
    uint32_t offset_to_dt_strings;
} device_property_t;

typedef struct {
    uint64_t address;
    uint64_t size;
} fdt_reserve_entry_t;

typedef struct {
    char* node_name; // If root it will be null string as path '/'
    device_property_t* device_property;
} fdt_node_t;

char* get_all_dbt_string(const flattened_device_tree_header_t* dbt_header) {
    return (char*)dbt_header + __builtin_bswap32(dbt_header->off_dt_strings);

}

fdt_reserve_entry_t* get_memory_reservation_entries(const flattened_device_tree_header_t* dbt_header, size_t* how_many_entries) {
    if (NULL == dbt_header) {
        return NULL;
    }
    fdt_reserve_entry_t* entries = (fdt_reserve_entry_t*)((char*)dbt_header + __builtin_bswap32(dbt_header->off_mem_rsvmap)); // May not handle alignment
    fdt_reserve_entry_t* temp = entries;
    size_t count = 0;
    while (temp && (__builtin_bswap32(temp->address) != 0 || __builtin_bswap32(temp->size) != 0)) {
        count++;
        temp++;
    }
    if (how_many_entries) {
        *how_many_entries = count;
    }
    return entries;
}

void get_all_device_nodes(const flattened_device_tree_header_t* dbt_header, fdt_node_t* entries) {
    if (NULL == dbt_header) {
        return;
    }
    if (NULL == entries) {
        return;
    }

    int32_t* dtb_struct_tokens = (int32_t*)((char*)dbt_header +__builtin_bswap32(dbt_header->off_dt_struct));
}

#endif