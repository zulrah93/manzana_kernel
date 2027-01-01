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

typedef struct {
    uint8_t controller_reset : 1;
    uint8_t flush_control : 1;
    uint8_t reserved_0 : 5;
    uint8_t accept_unsoliciated_response_enable : 1;
    uint32_t reserved : 22;
}intel_hda_global_control_register_t;

typedef struct {
    uint8_t unimplemented_bits : 6; // Should be set to zero always
    uint32_t base_address : 24;
} intel_hda_corb_lower_base_address_t;

typedef struct {
    intel_hda_corb_lower_base_address_t lower_base_address;
    uint32_t upper_base_address;
} intel_hda_corb_base_address_t;

typedef struct {
    uint8_t offset;
    uint8_t reserved;
} intel_hda_corb_write_pointer_t;

typedef struct {
    uint8_t offset;
    uint8_t reserved : 7;
    uint8_t reset : 1;
}intel_hda_corb_read_pointer_t;

typedef struct {
    uint8_t memory_error_interrupt_enable : 1;
    uint8_t enable_dma_engine : 1;
    uint8_t reserved : 5;
} intel_hda_corb_control_t;

typedef struct {
    uint8_t memory_error_indication : 1;
    uint8_t reserved : 7;
} intel_hda_corb_status_t;

enum intel_hda_rirb_corb_entry_size_t : uint8_t {
    two_entries = 0,
    sixteen_entries = 1,
    two_fifty_six_entries = 2,
    reserved = 3
};

enum intel_hda_rirb_corb_capability_bit_mask_t : uint8_t {
    two_entries_mask = 1,
    sixteen_entries_mask = (1 << 1),
    two_fifty_six_entries_mask = (1 << 2),
    reserved_entries_mask = (1 << 3)
};

typedef struct {
    uint8_t corb_size : 2;
    uint8_t reserved_0 : 2;
    uint8_t corb_capabilities : 4;

} intel_hda_corb_size_t;

typedef struct {
    uint32_t stream_interrupt_status : 30;
    uint8_t controller_interrupt_status : 1;
    uint8_t global_interrupt_status : 1;
} intel_hda_interrupt_status_t;

typedef struct {
    uint8_t unimplemented_bits : 6;
    uint32_t base_address : 24;
} intel_hda_rirb_lower_base_address_t;

typedef struct {
    intel_hda_rirb_lower_base_address_t lower_base_address;
    uint32_t upper_base_address;
} intel_hda_rirb_base_address_t;

typedef struct {
    uint8_t offset;
    uint8_t reserved : 7;
    uint8_t reset : 1;
} intel_hda_rirb_write_pointer_t;

typedef struct {
    uint8_t count;
    uint8_t reserved;
} intel_hda_response_interrupt_count_t;

typedef struct {
    uint8_t enable_interupt : 1;
    uint8_t enable_dma : 1;
    uint8_t response_overrun_interrupt_control : 2;
    uint8_t reserved : 4;
} intel_hda_rirb_control_t;

typedef struct {
    uint8_t response_interrupt : 1;
    uint8_t reserved_0 : 1;
    uint8_t response_overrun_interrupt_status : 2;
    uint8_t reserved : 1;
} intel_hda_rirb_status_t;

typedef struct {
    uint8_t size : 2;
    uint8_t reserved : 2;
    uint8_t rirb_capabilities : 4;
} intel_hda_rirb_size_t;

typedef struct {
    uint8_t enable_buffer : 1;
    uint8_t reserved : 6;
    uint8_t base_address : 24;
} intel_hda_dma_lower_base_address_t;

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

intel_hda_rirb_size_t* get_writeable_rirb_size_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_rirb_size_t*)&intel_hda_base_pointer[0x5e];
}

intel_hda_rirb_status_t* get_writeable_rirb_status_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_rirb_status_t*)&intel_hda_base_pointer[0x5d];
}

intel_hda_rirb_control_t* get_writeable_rirb_control_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_rirb_control_t*)&intel_hda_base_pointer[0x5c];
}

intel_hda_response_interrupt_count_t* get_writeable_response_interrupt_count_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_response_interrupt_count_t*)&intel_hda_base_pointer[0x5a];
}

intel_hda_rirb_write_pointer_t* get_writeable_rirb_write_pointer_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_rirb_write_pointer_t*)&intel_hda_base_pointer[0x58];
}

void get_intel_hda_interrupt_status(intel_hda_interrupt_status_t* interrupt_status) {
    if (NULL == interrupt_status) {
        return;
    }
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    *interrupt_status  = *(intel_hda_interrupt_status_t*)&intel_hda_base_pointer[0x24];
}

intel_hda_corb_write_pointer_t* get_writeable_corb_write_pointer_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_write_pointer_t*)&intel_hda_base_pointer[0x48];
}

intel_hda_corb_read_pointer_t* get_writeable_corb_read_pointer_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_read_pointer_t*)&intel_hda_base_pointer[0x4a];
}

intel_hda_corb_size_t* get_writeable_corb_size_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_size_t*)&intel_hda_base_pointer[0x4e];
}

intel_hda_corb_status_t* get_writeable_corb_status_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_status_t*)&intel_hda_base_pointer[0x4d];
}

intel_hda_corb_control_t* get_writeable_corb_control_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_control_t*)&intel_hda_base_pointer[0x4c];
}

bool start_corb_dma_engine() {
    intel_hda_corb_control_t* corb_control_register = get_writeable_corb_control_register();
    corb_control_register->enable_dma_engine = 1;
    corb_control_register->memory_error_interrupt_enable = 0;
    return (1 == corb_control_register->enable_dma_engine)
            && (0 == corb_control_register->memory_error_interrupt_enable);
}

bool stop_corb_dma_engine() {
    intel_hda_corb_control_t* corb_control_register = get_writeable_corb_control_register();
    corb_control_register->enable_dma_engine = 0;
    corb_control_register->memory_error_interrupt_enable = 0;
    return (0 == corb_control_register->enable_dma_engine)
            && (0 == corb_control_register->memory_error_interrupt_enable);
}

bool is_corb_memory_ok() {
    return 0 == get_writeable_corb_status_register()->memory_error_indication;
}

uint32_t get_intel_hda_wall_clock() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return *(uint32_t*)&intel_hda_base_pointer[0x30];
}

intel_hda_corb_base_address_t* get_writable_corb_base_address_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_corb_base_address_t*)&intel_hda_base_pointer[0x40];
}

intel_hda_global_control_register_t* get_writable_global_control_register() {
    volatile char* intel_hda_base_pointer = (volatile char*)INTEL_HDA_MMIO_BASE_ADDRESS;
    return (intel_hda_global_control_register_t*)&intel_hda_base_pointer[0x08];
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