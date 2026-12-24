#ifndef DEVICES_H
#define DEVICES_H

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

#endif