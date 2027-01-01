#include <limits.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>
#include <system.h>
#include <heap.h>
#include <virtual_memory_setup.h>
#include <vga.h>
#include <fonts.h>
#include <kernel_string.h>
#include <intel_hda.h>
#include <uart_logging.h>

// Set the base revision to 6, this is recommended as this is the latest
// base revision described by the Limine boot protocol specification.
// See specification for further info.

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

// The Limine requests can be placed anywhere, but it is important that
// the compiler does not optimise them away, so, usually, they should
// be made volatile or equivalent, _and_ they should be accessed at least
// once or marked as used with the "used" attribute as done here.

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_dtb_request dtb_request = {
    .id = LIMINE_DTB_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_address_request address_request = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
    .revision = 0
};

// Finally, define the start and end markers for the Limine requests.
// These can also be moved anywhere, to any .c file, as seen fit.

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

// Halt and catch fire function.
static void halt_catch_fire(void) {
    for (;;) {
        asm ("wfi");
    }
}

static void initialize_virtual_memory(void) {
    uint64_t hhdm_offset = hhdm_request.response->offset;
    pmm_init(memmap_request.response, hhdm_offset);
    vmm_init(memmap_request.response, address_request.response, hhdm_offset);
}

// The following will be our kernel's entry point.
// If renaming kmain() to something else, make sure to change the
// linker script accordingly.
void kmain(void) {
    // Ensure the bootloader actually understands our base revision (see spec).
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) {
        halt_catch_fire();
    }

    initialize_virtual_memory();
    initialize_uart();

    uart_flag_register_t uart_flag_register = get_uart_flag_register();

    if (0 == uart_flag_register.uart_busy) {
        LOG_LINE_NEWLINE_STRING("UART Not Read The Flag Register Successfully");
    }

    LOG_LINE_STRING("HHDM Offset: ");
    LOG_NEWLINE_HEX(hhdm_request.response->offset);

    if (!initalize_intel_hda()) {
        LOG_LINE_NEWLINE_STRING("Failed to initialize Intel-HDA PCI Device :(");
        return;
    }


    intel_hda_rirb_size_t* rirb_size_register = get_writeable_rirb_size_register();
    if ((rirb_size_register->rirb_capabilities) & two_entries_mask) {
        LOG_LINE_NEWLINE_STRING("2 Entries RIRB Size Supported!");
    }
    if ((rirb_size_register->rirb_capabilities) & sixteen_entries_mask) {
        LOG_LINE_NEWLINE_STRING("16 Entries RIRB Size Supported!");
    }
    if ((rirb_size_register->rirb_capabilities) & two_fifty_six_entries_mask) {
        LOG_LINE_NEWLINE_STRING("256 Entries RIRB Size Supported!");
    }

    intel_hda_corb_size_t* corb_size_register = get_writeable_corb_size_register();
    if ((corb_size_register->corb_capabilities) & two_entries_mask) {
        LOG_LINE_NEWLINE_STRING("2 Entries CORB Size Supported!");
    }
    if ((corb_size_register->corb_capabilities) & sixteen_entries_mask) {
        LOG_LINE_NEWLINE_STRING("16 Entries CORB Size Supported!");
    }
    if ((corb_size_register->corb_capabilities) & two_fifty_six_entries_mask) {
        LOG_LINE_NEWLINE_STRING("256 Entries CORB Size Supported!");
    }

    const size_t how_many = 3;
    pci_configuration_space_header_t headers[how_many];
    get_all_vendor_and_devices_ids(headers, how_many);
    for (size_t index = 0; index < how_many; index++) {
        LOG_LINE_STRING(" ");
        LOG_STRING("Vendor ID: ");
        LOG_HEX(headers[index].vendor_id);
        LOG_STRING(" Device ID: ");
        LOG_HEX(headers[index].device_id);
        LOG_STRING(" Revision ID: ");
        LOG_HEX(headers[index].revision_id);
        LOG_STRING(" Class Code: ");
        LOG_HEX(headers[index].class_code);
        LOG_STRING(" Header Type: ");
        LOG_NUMBER(headers[index].header_type & 0x7F);
        LOG_STRING(" BAR0: ");
        LOG_NEWLINE_HEX(get_base_address_from_pci_bar(&headers[index]));
    }

    // Ensure we got a framebuffer.
    if (framebuffer_request.response == NULL
     || framebuffer_request.response->framebuffer_count < 1) {
        halt_catch_fire();
    }
    
    const size_t entry_count = memmap_request.response->entry_count; 
    struct limine_memmap_entry** entries = memmap_request.response->entries;

    flattened_device_tree_header_t* dtb_header = (flattened_device_tree_header_t*)dtb_request.response->dtb_ptr;
    //size_t device_count = 0;
  //  fdt_reserve_entry_t* device_address_entries = get_memory_reservation_entries(dtb_header, &device_count);

    const bool use_stack = false;
    init_memory_pool(entries, entry_count, use_stack);

    bitmap_header_t* boot_logo_bmp_header = get_boot_sprite_sheet();

    intel_hda_global_capabilities_t global_capabilities = get_intel_hda_global_capabilities();

    LOG_LINE_STRING("Number of Output Streams Supported: ");
    LOG_NEWLINE_NUMBER(global_capabilities.number_of_output_streams_supported);

    LOG_LINE_STRING("Intel HDA Major Version: ");
    LOG_LINE_NEWLINE_HEX(get_intel_hda_major_version());

   // fdt_node_t node = {};
   // request_device_nodes(dtb_header, &node, 1);

    // Fetch the first framebuffer.
    struct limine_framebuffer *framebuffer = framebuffer_request.response->framebuffers[0];
    LOG_LINE_STRING("Framebuffer is located @ ");
    LOG_NEWLINE_HEX((uint64_t)framebuffer->address);
    id_aa64pfr0_el1 features = get_id_aa64pfr0_el1();
    clear_screen(framebuffer, BLUE);
    seed_random(get_system_ticks_2());
    reset_cursor_position();
    kernel_string kernel_buffer;
    create_empty_kernel_string(&kernel_buffer, 2048);
    append_c_str_to_kernel_string(&kernel_buffer, "Manzana Kernel\nCPU Freq : ");
    append_integer_to_kernel_string(&kernel_buffer, get_current_cpu_frequency_el0() /  1000000);
    append_c_str_to_kernel_string(&kernel_buffer, "Mhz \nPMU Version 0b");
    append_binary_to_kernel_string(&kernel_buffer, features.el1_pmu_version);
    append_c_str_to_kernel_string(&kernel_buffer, " \nAnd we are at exception level ");
    append_integer_to_kernel_string(&kernel_buffer, get_current_exception_level().level);
    append_c_str_to_kernel_string(&kernel_buffer, " and SCTLR_EL1 is 0x");
    append_hex_to_kernel_string(&kernel_buffer, get_sctrl_el1());
    append_c_str_to_kernel_string(&kernel_buffer,  " and DTB magic value is 0x");
    append_hex_to_kernel_string(&kernel_buffer, __builtin_bswap32(dtb_header->magic));
    append_c_str_to_kernel_string(&kernel_buffer,  " and DTB Version");
    append_integer_to_kernel_string(&kernel_buffer, __builtin_bswap32(dtb_header->version));
    append_c_str_to_kernel_string(&kernel_buffer,  " \n and all DTB strings ");
    char* strings = get_all_dbt_string(dtb_header);
    size_t strings_count = 0;
    //append_c_str_to_kernel_string(&kernel_buffer, node.node_name);
    while (strings && strings_count < __builtin_bswap32(dtb_header->size_dt_strings)) {
        append_c_str_to_kernel_string(&kernel_buffer, (strings_count % 10 == 0) ? "\n" : " "); // Every 10 new line
        append_c_str_to_kernel_string(&kernel_buffer, strings);
        const size_t length = string_length(strings) + 1;
        strings += length;
        strings_count += length;
    }
    //append_hex_to_kernel_string(&kernel_buffer,  __builtin_bswap32(device_address_entries[3].address));
    append_c_str_to_kernel_string(&kernel_buffer, "\nIs this machine little endian? ");
    append_c_str_to_kernel_string(&kernel_buffer, is_little_endian_system() ? "yes and is FEAT_RNG_TRAP supported? " : "no and is FEAT_RNG_TRAP supported?");
    aarch64_processor_feature_t aarch64 = get_id_aa64pfr1_el1_register_decoded();
    append_c_str_to_kernel_string(&kernel_buffer, aarch64.feat_rng_trap ? " yes and is FEAT_DoubleFault2 supported? " : " no FEAT_DoubleFault2 is supported? ");
    append_c_str_to_kernel_string(&kernel_buffer, aarch64.feat_df2 ? "yes\nIs ARM implementer code is 0x" : "no\nIs ARM implementer code is 0x");
    aarch64_main_id_register_t main_id = get_main_id_register_decoded();
    uint8_t implementer_code = main_id.implementer_code;
    append_hex_to_kernel_string(&kernel_buffer, implementer_code);
    aarch64_system_control_register_t system_control_register = get_system_control_register_decoded();
    append_c_str_to_kernel_string(&kernel_buffer,  system_control_register.mmu_enabled ? " MMU is enabled and is WFI trapping? " : " MMU is not enabled and is WFI trapping? ");
    append_c_str_to_kernel_string(&kernel_buffer, system_control_register.wfi_traps ? "yes\nMAIR_EL1 [ " : "no\nMAIR_EL1 [ ");
    aarch64_memory_indirection_register_t memory_indir_register = get_memory_indirection_register_el1_decoded();
    for(size_t index = 0; index < 8; index++) {
       append_c_str_to_kernel_string(&kernel_buffer, "0x");
       append_hex_to_kernel_string(&kernel_buffer, memory_indir_register.attributes[index]);
       append_c_str_to_kernel_string(&kernel_buffer, " ");
    }
    append_c_str_to_kernel_string(&kernel_buffer, " ] and base address of top level page table is 0x");
    aarch64_translation_table_base_register_1_t ttb = get_translation_table_base_register_1_el1_decoded();
    append_hex_to_kernel_string(&kernel_buffer, ttb.base_address);
    print_kernel_string(framebuffer, kernel_buffer, WHITE);
    tile_info_t tile_info;
    tile_info.width = 48;
    tile_info.height = 48;
    tile_info.tile_index = 0;
    size_t frequency = get_current_cpu_frequency_el0();
    seed_random(get_system_ticks_2());
     do {
       draw_bitmap(framebuffer, boot_logo_bmp_header, 250, 400, &tile_info);
       sleep(300);
       tile_info.tile_index++;
       if (tile_info.tile_index > 20) {
            tile_info.width = 48;
            tile_info.height = 48;
            tile_info.tile_index = 0;
       }
   }
   while(true); 
    // We're done, just hang...
    halt_catch_fire();
}
