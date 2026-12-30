#ifndef GAME_NEWCONTROLPARMS_H
#define GAME_NEWCONTROLPARMS_H

#pragma interface

#include "common/types.h"

// Wii: NewControlParms, tuning for moving a Sim with the stick. PS2 vtable 0x4DB818. The Wii
// symbols don't name the fields; the words that hold 0 or 1 are bytes there.
class NewControlParms {
public:
    int field_0x0;       // 0x00
    f32 field_0x4;       // 0x04
    f32 field_0x8;       // 0x08
    f32 field_0xc;       // 0x0c
    f32 field_0x10;      // 0x10
    f32 field_0x14;      // 0x14
    f32 field_0x18;      // 0x18
    f32 field_0x1c;      // 0x1c
    f32 field_0x20;      // 0x20
    f32 field_0x24;      // 0x24
    int field_0x28;      // 0x28
    int field_0x2c;      // 0x2c
    int field_0x30;      // 0x30
    f32 field_0x34;      // 0x34
    f32 field_0x38;      // 0x38
    f32 field_0x3c;      // 0x3c
    int field_0x40;      // 0x40
    f32 field_0x44;      // 0x44
    f32 field_0x48;      // 0x48
    f32 field_0x4c;      // 0x4c
    int field_0x50;      // 0x50
    f32 field_0x54;      // 0x54
    int field_0x58;      // 0x58
    int field_0x5c;      // 0x5c
    f32 field_0x60;      // 0x60
    f32 field_0x64;      // 0x64
    int field_0x68;      // 0x68
    f32 field_0x6c;      // 0x6c
    f32 field_0x70;      // 0x70
    f32 field_0x74;      // 0x74
    int field_0x78;      // 0x78
    f32 field_0x7c;      // 0x7c
    f32 field_0x80;      // 0x80
    f32 field_0x84;      // 0x84
    f32 field_0x88;      // 0x88
    f32 field_0x8c;      // 0x8c
    f32 field_0x90;      // 0x90
    f32 field_0x94;      // 0x94
    f32 field_0x98;      // 0x98
    f32 field_0x9c;      // 0x9c
    int field_0xa0;      // 0xa0
    int field_0xa4;      // 0xa4
    f32 field_0xa8;      // 0xa8
    f32 field_0xac;      // 0xac
    f32 field_0xb0;      // 0xb0
    f32 field_0xb4;      // 0xb4
    f32 field_0xb8;      // 0xb8
    f32 field_0xbc;      // 0xbc

    NewControlParms(); // 0x311800
    virtual ~NewControlParms();
};

#endif
