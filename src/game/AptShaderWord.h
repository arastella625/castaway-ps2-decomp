#ifndef GAME_APTSHADERWORD_H
#define GAME_APTSHADERWORD_H

#pragma interface

#include "game/AptWord.h"

// Wii: AptShaderWord, a picture inside a text, such as a controller button. PS2 vtable 0x4DB0E8.
class AptShaderWord : public AptWord {
public:
    f32 mSpaceWidth; // 0x30  what InsertSpace added. Name ours.
    int mShader;     // 0x34  SetShader's

    AptShaderWord() : mSpaceWidth(0.0f) {}
    virtual ~AptShaderWord(); // 0x343AD8
    virtual void Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add); // 0x304040
    virtual void InsertSpace();    // 0x3043B8
    virtual void Resize(f32 size); // 0x3446C8
};

#endif
