#pragma once
#include "defs.h"
#include <stdint.h>

typedef uint8_t (*GB_read_memory_callback_t)(GB_gameboy_t *gb, uint16_t addr, uint8_t data);
typedef bool (*GB_write_memory_callback_t)(GB_gameboy_t *gb, uint16_t addr, uint8_t data); // Return false to prevent the write
void GB_set_read_memory_callback(GB_gameboy_t *gb, GB_read_memory_callback_t callback);
void GB_set_write_memory_callback(GB_gameboy_t *gb, GB_write_memory_callback_t callback);

uint8_t GB_read_memory(GB_gameboy_t *gb, uint16_t addr);
uint8_t GB_safe_read_memory(GB_gameboy_t *gb, uint16_t addr); // Without side effects
void GB_write_memory(GB_gameboy_t *gb, uint16_t addr, uint8_t value);

/* Simulated hardware bus faults. Each mask is OR-ed onto the address or data
   of every access going through the respective external bus. Accesses to the
   boot ROM, OAM, IO registers and HRAM are internal to the CPU and are never
   affected. */
typedef struct {
    uint16_t cart_address;          // Cartridge edge connector address lines (A0-A14)
    uint8_t  cart_data;             // Cartridge edge connector data lines
    uint16_t wram_address;          // CPU <-> WRAM address lines (A0-A12)
    uint8_t  wram_data;             // CPU <-> WRAM data lines
    uint16_t vram_address;          // VRAM address lines (A0-A12), including PPU fetches
    uint8_t  vram_data;             // VRAM data lines, including PPU fetches
    uint16_t cart_glitch_address;   // Intermittent cartridge address fault (active while a glitch is triggered)
    uint8_t  cart_glitch_data;      // Intermittent cartridge data fault (active while a glitch is triggered)
} GB_bus_faults_t;

#define GB_CART_GLITCH_DURATION_MS 5

void GB_set_bus_faults(GB_gameboy_t *gb, const GB_bus_faults_t *faults);
void GB_get_bus_faults(GB_gameboy_t *gb, GB_bus_faults_t *faults);
void GB_trigger_cart_glitch(GB_gameboy_t *gb); // Applies the intermittent cartridge faults for GB_CART_GLITCH_DURATION_MS of emulated time
bool GB_is_cart_glitch_active(GB_gameboy_t *gb);
#ifdef GB_INTERNAL
internal void GB_dma_run(GB_gameboy_t *gb);
internal bool GB_is_dma_active(GB_gameboy_t *gb);
internal void GB_hdma_run(GB_gameboy_t *gb);
internal void GB_trigger_oam_bug(GB_gameboy_t *gb, uint16_t address);
internal uint8_t GB_read_oam(GB_gameboy_t *gb, uint8_t addr);
internal void GB_cart_glitch_run(GB_gameboy_t *gb, unsigned cycles);
#endif
