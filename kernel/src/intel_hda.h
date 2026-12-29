#ifndef INTEL_HDA_H
#define INTEL_HDA_H

#define INTEL_HDA_MMIO_BASE_ADDRESS (INTEL_HDA_VIRTUAL_ADDRESS)
#include "virtual_memory_setup.h"

void initalize_intel_hda() {
   volatile uint64_t* bar0 = (uint64_t*)ECAM_VIRTUAL_ADDRESS;
    *bar0 = INTEL_HDA_MMIO_BASE_ADDRESS;
}

uint8_t get_intel_hda_minor_version(void) {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return intel_hda_base_pointer[0x2];
}
uint8_t get_intel_hda_major_version(void) {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return intel_hda_base_pointer[0x3];
}

#endif