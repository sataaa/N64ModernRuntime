// N64ModernRuntime — Transfer Pak (GB Pak) shared cart model.
//
// Copyright (c) 2026 Matthew Stanley
//
// One game-agnostic implementation of the N64 Transfer Pak's Game Boy cartridge
// for every recompiled game. The per-game HLE layers — the libultra accessory
// API (gbpak.cpp) and the SI/joybus processor (si_joybus.cpp) — and the app
// (cart registration via set_cart) sit on top of this. See
// PocketMonstersStadiumRecomp/docs/transfer_pak_universal_design.md.
//
// ---------------------------------------------------------------------
#ifndef LIBRECOMP_GBCART_HPP
#define LIBRECOMP_GBCART_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace librecomp::gbcart {
    // libultra accessory block size (bytes) — the unit of read_block/write_block.
    constexpr int block_size = 32;

    // Mount (or, with empty paths, clear) the Game Boy cart in the Transfer Pak
    // on N64 controller port `port` (0..3). Called by the app — e.g. the
    // launcher — from its per-port config. Thread-safe.
    //
    // Returns false, with the reason in `error`, when the ROM can't be used or a
    // save that is there can't be read. With `require_save` the save must also
    // exist and have exactly the size the cartridge has. The port is then empty,
    // and the file is never written.
    bool set_cart(int port, const std::filesystem::path& rom, const std::filesystem::path& save,
                  bool require_save = false, std::string* error = nullptr);

    // Tells whether cartridge RAM holds a complete save, as far as the game can be
    // asked. Set it before the first cartridge.
    using SaveCheck = bool (*)(const uint8_t* ram, size_t size);
    void set_save_check(SaveCheck check);

    // True iff a cart is mounted + loaded on this port.
    bool has_pak(int port);

    // Read/write one accessory block (block_size bytes) at libultra block
    // address `block_address`. `out`/`data` point to block_size bytes. Returns 0
    // on success, or a libultra PFS error code (1 = no pak, 5 = invalid arg).
    int read_block(int port, uint16_t block_address, uint8_t* out);
    int write_block(int port, uint16_t block_address, const uint8_t* data);

    // The save files follow the RAM by themselves: all together, once none of the
    // cartridges was written to for half a second and the save check passes
    // for each. Bank 0 is left out of that, it is scratch memory.
    //
    // True when that is the case now.
    bool saves_settled();
    // Grows with every change of any cartridge's RAM outside bank 0.
    uint64_t save_changes();
    // Writes every file that is behind its cartridge, now. One result per port.
    std::array<bool, 4> flush_all();
    // No save file is written after this. For a process that is about to be ended
    // from outside the game's threads. Writes the files once more if they are settled.
    void close_all();

    // Copies cartridge RAM, for tests.
    bool read_ram(int port, size_t offset, size_t size, uint8_t* out);

    // Diagnostic: dump the always-on block-I/O ring (last `tail` entries + a
    // summary of which ROM banks were read) to `path`. Lets a probe see exactly
    // which cart addresses/banks a feature (e.g. GB Tower's full-cart read) walks
    // and where it stalls, without perturbing boot timing.
    void ring_dump(const char* path, int tail);
}

#endif // LIBRECOMP_GBCART_HPP
