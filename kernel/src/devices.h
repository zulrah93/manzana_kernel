#ifndef PCI_DEVICES_H
#define PCI_DEVICES_H

#include <stdint.h>

#include "uart_logging.h"

#define FDT_BEGIN_NODE (0x00000001)
#define FDT_END_NODE (0x00000002)
#define FDT_NOP (0x00000004)
#define FDT_PROP (0x00000003)
#define FDT_END (0x00000009)

typedef struct __attribute__((packed)) {
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t pci_command;
    uint16_t pci_status;
    uint8_t revision_id;
    uint32_t class_code : 24;
    uint8_t cache_line_size;
    uint8_t master_latency_timer;
    uint8_t header_type;
    uint8_t bist;
    uint64_t pci_base_address_register;
} pci_configuration_space_header_t;

#define PCI_CONFIGURATION_SPACE_HEADER_SIZE 64
#define PCI_CONFIGURATION_SPACE_SIZE 4096
#define BUS_COUNT 256
#define DEVICE_COUNT 32 // 32 PCI Devices for every PCI Bus

pci_configuration_space_header_t get_header_at(uint8_t bus, uint8_t device, uint8_t function) {
    volatile char* ecam_address = (char*)(ECAM_VIRTUAL_ADDRESS + ((bus << 20) | (device << 15) | (function << 12)));
   // LOG_LINE_NEWLINE_HEX((uint64_t)ecam_address);
    return *((pci_configuration_space_header_t*)ecam_address);
}

void get_all_vendor_and_devicce_ids(pci_configuration_space_header_t* entries, size_t how_many) {
    if (NULL == entries) {
        return;
    }
    if (0 == how_many) {
        return;
    }
    size_t count = 0;
    for (size_t bus = 0; bus < BUS_COUNT; bus++) {
        for (size_t device = 0; device < DEVICE_COUNT; device++) {
            if (count >= how_many) {
                return;
            }
            pci_configuration_space_header_t header = get_header_at((char)bus, (char)device, 0);
            if (header.vendor_id != 0xFFFF) {
                entries[count++] = header;
            }
        }
    }
 }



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

void request_device_nodes(const flattened_device_tree_header_t* dbt_header, fdt_node_t* entries, size_t how_many_to_request) {
    if (NULL == dbt_header) {
        return;
    }
    if (NULL == entries) {
        return;
    }

    if (0 == how_many_to_request) {
        return;
    }

    int32_t* dbt_struct_tokens = (int32_t*)((char*)dbt_header +__builtin_bswap32(dbt_header->off_dt_struct));
    size_t node_count = 0;
    for (size_t index = 0; index < __builtin_bswap32(dbt_header->size_dt_struct); index++) {
        const int32_t current_token = dbt_struct_tokens[index];
        fdt_node_t current_node;

        switch (__builtin_bswap32(current_token)) {
            case FDT_BEGIN_NODE: {
                const char* node_name = (char*)&dbt_struct_tokens[index+1];
                if (node_name && node_name[0] == '\0') {
                    current_node.node_name = "/";
                    current_node.device_property = NULL;
                    index++;
                    break;
                }
                index += string_length(node_name);
                current_node.node_name = node_name;
                current_node.device_property = NULL;
                break;
            }
            case FDT_PROP: {
                current_node.device_property = (device_property_t*)(&dbt_struct_tokens[index+1]);
                index += sizeof(device_property_t);
                break;
            }
            case FDT_END_NODE: {
                if (node_count < how_many_to_request) {
                    entries[node_count++] = current_node;
                }
                current_node.node_name = NULL;
                current_node.device_property = NULL;
                break;
            }
            case FDT_NOP:
            default: {
                break;
            }
        }
    }
}

#endif