// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
namespace rd45 {
// Pinned CoreLib: Interop.Sys.GetPid (0x060000d3) is an existing native
// boundary. Discard both reads. The second read keeps the object on stack.
static const uint8_t tokenBody[]={
    0x28,0xd3,0,0,6,0x26, 0x14,0x73,0xfe,0x7a,0,6,
    0x28,0xd3,0,0,6,0x26, 0x2a};
static const uint8_t defaultBody[]={
    0x28,0xd3,0,0,6,0x26, 0x73,1,0x7b,0,6,
    0x28,0xd3,0,0,6,0x26, 0x2a};
}
