#ifndef INTEL_HDA_H
#define INTEL_HDA_H

#define INTEL_HDA_MMIO_BASE_ADDRESS (INTEL_HDA_VIRTUAL_ADDRESS)
#include <uart_logging.h>
#include <devices.h>

#include "devices.h"

#define INTEL_HDA_VENDOR_ID (0x8086)
#define INTEL_HDA_DEVICE_ID (0x2668)

typedef struct {
    uint8_t addressing_is_64_bits : 1;
    uint8_t number_of_serial_data_out_signals : 2;
    uint8_t number_of_bidirectional_streams_supported : 5;
    uint8_t number_of_input_streams_supported : 4;
    uint8_t number_of_output_streams_supported : 4;
}intel_hda_global_capabilities_t;

bool initalize_intel_hda() {
    uint8_t bus = '\0';
    uint8_t device = '\0';
    uint8_t function = '\0';
    if (!get_bus_device_function(INTEL_HDA_VENDOR_ID, INTEL_HDA_DEVICE_ID, &bus, &device, &function)) {
        return false;
    }

    pci_configuration_space_header_t* header = get_true_pci_header_at(bus, device, function);
    header->pci_command &= ~PCI_CMD_MEMORY;
    header->base_address_register_0 = INTEL_HDA_PHYSICAL_ADDRESS;
    header->base_address_register_1 = 0x0;
    header->pci_command |= (PCI_CMD_MEMORY | PCI_CMD_MASTER);
    return true;
}

intel_hda_global_capabilities_t get_intel_hda_global_capabilities() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    uint16_t raw_bytes = *(uint16_t*)&intel_hda_base_pointer[0x0];
    LOG_LINE_STRING("Value of GCAP is ");
    LOG_NEWLINE_HEX(raw_bytes);
    return *(intel_hda_global_capabilities_t*)&raw_bytes;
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