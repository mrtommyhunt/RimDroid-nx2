// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "fixture_bytes.h"

static uint64_t get_le(const unsigned char *b, size_t n) {
    uint64_t v = 0;
    for (size_t i = 0; i < n; ++i) v |= (uint64_t)b[i] << (i * 8);
    return v;
}

// Intentionally not a general ELF loader. Exact fixture allowlist prevents
// arbitrary code execution; all offsets below are inside the fixed-size image.
static bool fixture_resolve(const unsigned char *b, size_t n, size_t *code_offset) {
    if (n != sizeof(expected_fixture) || memcmp(b, expected_fixture, n)) return false;
    if (memcmp(b, "\177ELF\2\1\1", 7) || get_le(b+16,2)!=3 || get_le(b+18,2)!=183 ||
        get_le(b+32,8)!=64 || get_le(b+40,8)!=0x180 || get_le(b+54,2)!=56 ||
        get_le(b+56,2)!=1 || get_le(b+58,2)!=64 || get_le(b+60,2)!=4) return false;
    const unsigned char *ph=b+64, *sym=b+0x140;
    if (get_le(ph,4)!=1 || get_le(ph+4,4)!=5 || get_le(ph+8,8)!=0x100 ||
        get_le(ph+16,8)!=0x100 || get_le(ph+32,8)!=8 || get_le(ph+40,8)!=8) return false;
    if (get_le(b+0x240+4,4)!=11 || get_le(b+0x240+24,8)!=0x128 ||
        get_le(b+0x240+32,8)!=48 || get_le(b+0x240+40,4)!=2 ||
        get_le(b+0x200+4,4)!=3 || get_le(b+0x200+24,8)!=0x108 ||
        get_le(sym,4)!=1 || sym[4]!=0x12 || get_le(sym+6,2)!=1 ||
        get_le(sym+8,8)!=0x100 || get_le(sym+16,8)!=8 ||
        memcmp(b+0x109,"probe_add",10)) return false;
    *code_offset=0x100;
    return true;
}
