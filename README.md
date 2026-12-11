# SameBoy

SameBoy is an open source Game Boy (DMG) and Game Boy Color (CGB) emulator, written in portable C. It has a native Cocoa frontend for macOS, an SDL frontend for other operating systems, and a libretro core. It also includes a text-based debugger with an expression evaluator. Visit [the website](https://sameboy.github.io/).

## Features
Features common to both Cocoa and SDL versions:
 * Supports Game Boy (DMG) and Game Boy Color (CGB) emulation
 * Lets you choose the model you want to emulate regardless of ROM
 * High quality 96KHz audio
 * Battery save support
 * Save states
 * Includes open source DMG and CGB boot ROMs:
   * Complete support for (and documentation of) *all* game-specific palettes in the CGB boot ROM, for accurate emulation of Game Boy games on a Game Boy Color
   * Supports manual palette selection with key combinations, with 4 additional new palettes (A + B + direction)
   * Supports palette selection in a CGB game, forcing it to run in 'paletted' DMG mode, if ROM allows doing so.
   * Support for games with a non-Nintendo logo in the header
   * No long animation in the DMG boot
 * Advanced text-based debugger with an expression evaluator, disassembler, conditional breakpoints, conditional watchpoints, backtracing and other features
 * Extremely high accuracy
 * Emulates [PCM_12 and PCM_34 registers](https://github.com/LIJI32/GBVisualizer)
 * T-cycle accurate emulation of LCD timing effects, supporting the Demotronic trick, Prehistorik Man, [GBVideoPlayer](https://github.com/LIJI32/GBVideoPlayer) and other tech demos
 * Real time clock emulation
 * Retina/High DPI display support, allowing a wider range of scaling factors without artifacts
 * Optional frame blending (Requires OpenGL 3.2 or later)
 * Several [scaling algorithms](https://sameboy.github.io/scaling/) (Including exclusive algorithms like OmniScale and Anti-aliased Scale2x; Requires OpenGL 3.2 or later or Metal)

Features currently supported only with the Cocoa version:
 * Native Cocoa interface, with support for all system-wide features, such as drag-and-drop and smart titlebars
 * Game Boy Camera support
 
[Read more](https://sameboy.github.io/features/).

## Bus fault simulation (SameBoy-bittest2 modifications)

> **Note:** The modifications described in this section were made by Claude AI (Anthropic's AI assistant), working at the direction of the repository owner. They are specific to this fork and are not part of upstream SameBoy.

This fork can simulate hardware faults in the external address and data buses, for example a bad contact at the cartridge edge connector or a broken trace between the CPU and a RAM chip. Faults are given as masks that are applied to every access on the affected bus:
 * **OR masks** set bits in the address or data, simulating lines stuck high. Available for every address and data bus.
 * **AND masks** are AND-ed onto the address, so every 0 bit in the mask forces that address line low. Available for the address buses only.

### Fault types

| Switch | Bus | Allowed mask | Affects |
|---|---|---|---|
| `--cart-addr-fault` | Cartridge address (A0-A14) | `0x0000-0x7FFF` | ROM, MBC register writes and cartridge SRAM: CPU reads, writes and instruction fetches, plus OAM DMA and HDMA source reads |
| `--cart-data-fault` | Cartridge data | `0x00-0xFF` | Same as above, for both reads and writes |
| `--wram-addr-fault` | CPU ↔ WRAM address (A0-A12) | `0x0000-0x1FFF` | WRAM and echo WRAM, all access types |
| `--wram-data-fault` | CPU ↔ WRAM data | `0x00-0xFF` | WRAM and echo WRAM, for both reads and writes |
| `--vram-addr-fault` | VRAM address (A0-A12) | `0x0000-0x1FFF` | CPU accesses, HDMA writes and all PPU fetches (tiles, maps, sprites) |
| `--vram-data-fault` | VRAM data | `0x00-0xFF` | CPU accesses, HDMA writes and all PPU fetches |
| `--cart-glitch-addr-fault` | Cartridge address, intermittent | `0x0000-0x7FFF` | Like `--cart-addr-fault`, but only while a glitch is triggered |
| `--cart-glitch-data-fault` | Cartridge data, intermittent | `0x00-0xFF` | Like `--cart-data-fault`, but only while a glitch is triggered |
| `--cart-addr-and-fault` | Cartridge address (A0-A14), AND | `0x0000-0x7FFF` | Same accesses as `--cart-addr-fault` |
| `--wram-addr-and-fault` | CPU ↔ WRAM address (A0-A12), AND | `0x0000-0x1FFF` | Same accesses as `--wram-addr-fault` |
| `--vram-addr-and-fault` | VRAM address (A0-A12), AND | `0x0000-0x1FFF` | Same accesses as `--vram-addr-fault` |
| `--cart-glitch-addr-and-fault` | Cartridge address, intermittent, AND | `0x0000-0x7FFF` | Like `--cart-addr-and-fault`, but only while a glitch is triggered |

AND masks only cover the faultable address lines. For example, `--cart-addr-and-fault 0x7FFE` forces A0 low and leaves A15 untouched. If an AND option isn't given, no lines are forced low.

Masks can be written as hexadecimal with a `0x` prefix (`0x10`), binary with a `b` prefix (`b10000`, or `0b10000`), or plain decimal. Binary values may use underscores as digit separators, for example `b111_1111_1111_1110`. Underscores are expected on nibble boundaries, every 4 bits counted from the right. An underscore anywhere else is still accepted, but a warning is printed along with the value that was used. An invalid or out-of-range value stops the program with an error message. At startup, the active masks are printed to the terminal.

### Precedence and overlap warnings

When several masks affect the same address bit, the precedence is, highest first: **intermittent AND, static AND, intermittent OR, static OR**. In practice, any AND mask wins over any OR mask, so each access applies a single combined OR followed by a single combined AND: `address = (address | OR masks) & AND masks`.

If an OR mask and an AND mask would affect the same bit of the same address bus, a warning is printed at startup naming both options and the affected bits (for example `A0`), and saying that the AND mask takes precedence. On the cartridge bus, every static/intermittent combination is checked.

Notes on behaviour:
 * Accesses to the boot ROM, OAM, IO registers and HRAM happen inside the CPU and are never affected.
 * The cartridge decodes the faulty address again. ROM-area accesses always stay in the ROM/MBC area. An SRAM access whose faulty address leaves `$A000-$BFFF` (for example with A14 stuck high or A13 stuck low) selects nothing on the cartridge: reads return open bus and writes are dropped. MBC register writes are affected too, so a fault can change bank switching.
 * The WRAM address fault applies to the 13 address lines going to the WRAM chip, so an echo RAM access can never turn into an OAM, IO or HRAM access. On CGB, forcing A12 high sends bank 0 accesses to the currently selected switchable bank, and forcing it low sends switchable-bank accesses to bank 0.
 * The VRAM address fault doesn't affect the CGB VRAM bank bit, because that is internal to the CPU.
 * Fault settings are not stored in save states, and they persist across resets. The debugger's tileset/tilemap viewers still show the raw memory contents.

### Trigger Glitch

The intermittent cartridge faults simulate briefly dislodging the cartridge. Each press of the **Trigger Glitch** input applies `--cart-glitch-addr-fault`, `--cart-glitch-addr-and-fault` and `--cart-glitch-data-fault` for 5 ms of emulated time, in both single and double speed mode. If static cartridge faults are also set, both are applied together while the glitch is active, following the precedence above.

The default key is **G**. You can rebind it under Controls → Keyboard, and it can also be mapped to a gamepad button. Holding the key down doesn't retrigger it.

### Quiet mode

A program that crashes, which is a likely outcome with bus faults active, can make the emulator print large numbers of diagnostic messages. Examples are `Wrote 39 to f006 (RAM Mirror)` when a runaway stack passes through echo RAM, and writes to unused hardware registers. Pass `--quiet` (or `-q`) to suppress these repetitive emulation-time messages.

The following messages are suppressed:
 * writes to echo RAM (`RAM Mirror`) and to unused hardware registers (`HW Register`)
 * the LCD line-rendering warning
 * unsupported HuC-3 modes
 * invalid camera register accesses
 * SGB header checksum failures and unimplemented SGB commands

Messages that only appear once are still shown, such as `Illegal Opcode. Halting.`, the PPU/APU odd-mode and double-speed camera warnings, ROM loading warnings and command-line errors.

### Other fixes

 * When quitting, the SDL frontend's console now moves to the start of a new line. Previously, quitting while the console's `> ` prompt was showing (for example by closing the window) left the shell's prompt starting two characters in.

### Examples

```
sameboy --cart-addr-fault 0x0040 game.gb
sameboy --wram-data-fault b00000001 --vram-addr-fault 0x0100 game.gbc
sameboy --cart-glitch-addr-fault 0x7FFF --cart-glitch-data-fault 0xFF game.gb
sameboy --cart-addr-and-fault 0x7FDF --wram-addr-and-fault b1111111111110 game.gb
sameboy -q --cart-glitch-data-fault 0xFF game.gb
```

The command-line switches and the Trigger Glitch input are only available in the SDL frontend. The fault simulation itself lives in the core and is exposed through the `GB_bus_faults_t` struct (AND masks are stored there as `*_address_clear`, the bits to force low) and `GB_set_bus_faults()`, `GB_get_bus_faults()`, `GB_trigger_cart_glitch()` and `GB_is_cart_glitch_active()` in `Core/memory.h`. Quiet mode is `GB_set_quiet_mode()` in `Core/gb.h`.

## Compatibility
SameBoy passes all of [blargg's test ROMs](http://gbdev.gg8.se/wiki/articles/Test_ROMs#Blargg.27s_tests), all of [mooneye-gb's](https://github.com/Gekkio/mooneye-gb) tests (Some tests require the original boot ROMs), and all of [Wilbert Pol's tests](https://github.com/wilbertpol/mooneye-gb/tree/master/tests/acceptance). SameBoy should work with most games and demos, please [report](https://github.com/LIJI32/SameBoy/issues/new) any broken ROM. The latest results for SameBoy's automatic tester are available [here](https://sameboy.github.io/automation/).

## Contributing
SameBoy is an open-source project licensed under the Expat license (with an additional exception for the iOS folder), and you're welcome to contribute by creating issues, implementing new features, improving emulation accuracy and fixing existing open issues. You can read the [contribution guidelines](CONTRIBUTING.md) to make sure your contributions are as effective as possible.

## Compilation
SameBoy requires the following tools and libraries to build:
 * clang (Recommended; required for macOS) or GCC
 * make
 * macOS Cocoa frontend: macOS SDK and Xcode (For command line tools and ibtool)
 * SDL frontend: libsdl2
   * When building for operating systems other than Windows and macOS, libpng is also required
 * [rgbds](https://github.com/gbdev/rgbds/releases/), for boot ROM compilation
 * [cppp](https://github.com/LIJI32/cppp), for cleaning up headers when compiling SameBoy as a library

On Windows, SameBoy also requires:
 * Visual Studio (For headers, etc.)
 * [Git Bash](https://git-scm.com/downloads/win) or another distribution of basic Unix utilities
   * Git Bash does not include make, you can get it [here](https://sourceforge.net/projects/ezwinports/files/make-4.4.1-without-guile-w32-bin.zip/download).
 * Running `vcvars64.bat` or `vcvarsx86_amd64.bat` before running make. Make sure all required tools, libraries, and headers are in %PATH%, %lib%, and %include%`, respectively. (see [Build FAQ](https://github.com/LIJI32/SameBoy/blob/master/build-faq.md) for more details on Windows compilation)

To compile, simply run `make`. The targets are:
 * `cocoa` (Default for macOS)
 * `sdl` (Default for everything else)
 * `lib` (Creates libsameboy.o and libsameboy.a for statically linking SameBoy, libsameboy.dylib/so/dll for dynamically linking SameBoy, as well as a headers directory with corresponding headers)
   * Static libraries are currently not supported on Windows due to linker limitations.
 * `ios` (Plain iOS .app bundle), `ios-ipa` (iOS IPA archive for side-loading), `ios-deb` (iOS deb package for jailbroken devices)
 * `libretro`
 * `bootroms`
 * `tester` 

You may also specify `CONF=debug` (default), `CONF=release`, `CONF=native_release` or `CONF=fat_release`  to control optimization, symbols and multi-architectures. `native_release` is faster than `release`, but is optimized to the host's CPU and therefore is not portable. `fat_release` is exclusive to macOS and builds x86-64 and ARM64 fat binaries; this requires using a recent enough `clang` and macOS SDK using `xcode-select`, or setting them explicitly with `CC=` and `SYSROOT=`, respectively. All other configurations will build to your host architecture, except for the iOS targets. You may set `BOOTROMS_DIR=...` to a directory containing precompiled boot ROM files, otherwise the build system will compile and use SameBoy's own boot ROMs.

The SDL port will look for resource files with a path relative to executable and inside the directory specified by the `DATA_DIR` variable. If you are packaging SameBoy, you may wish to override this by setting the `DATA_DIR` variable during compilation to the target path of the directory containing all files (apart from the executable, that's not necessary) from the `build/bin/SDL` directory in the source tree. Make sure the variable ends with a `/` character. On FreeDesktop environments, `DATA_DIR` will default to `/usr/local/share/sameboy/`. `PREFIX` and `DESTDIR` follow their standard usage and default to an empty string an `/usr/local`, respectively

Linux, BSD, and other FreeDesktop users can run `sudo make install` to install SameBoy as both a GUI app and a command line tool.

SameBoy is compiled and tested on macOS, Ubuntu and 64-bit Windows 10.
