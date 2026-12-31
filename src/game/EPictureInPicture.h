#ifndef GAME_EPICTUREINPICTURE_H
#define GAME_EPICTUREINPICTURE_H

#pragma interface

#include "common/types.h"
#include "common/TRect.h"
#include "engine/graphics/E3DWindow.h"
#include "game/level/EResource.h"

class ERC;
class ERFont;
class ERShader;
class cXObject;

// Wii: EPictureInPicture (game/unity), the inset view the game shows of a Sim or object for a
// while. Its fields are the Wii's less 4: the Wii keeps its vptr at 0, PS2 after the fields
// (not declared yet). Names are ours unless said.
class EPictureInPicture {
public:
    int mActive;        // 0x000  Wii +0x04, a byte; Update does nothing without it
    cXObject *mObject;  // 0x004  Wii +0x08: the object shown; cleared, the view resets
    int field_0x8;      // 0x008  Wii +0x0C; 1 after resetPiP
    int mSize;          // 0x00c  Wii +0x10: GetPIPRect's width is (mSize + 1) tenths
    u16 mText[0x80];    // 0x010  Wii +0x14: the caption, copied by DoPictureInPicture
    int mHasText;       // 0x110  Wii +0x114, a byte
    f32 mTime;          // 0x114  Wii +0x118: seconds shown so far
    f32 mDuration;      // 0x118  Wii +0x11C: how long to show it; 0 is until reset, -1 for
                        //        none given
    u32 pad_0x11c;
    int field_0x120;    // 0x120  Wii +0x121, a byte: DoPictureInPicture's last argument
    E3DWindow mWindow;  // 0x130  Wii +0x128: the inset's view. Name ours
    ERFont *mFont;      // 0x480  Wii too. Name ours
    s16 mObjectID;      // 0x484  Wii too: the object's id
    ERShader *mShaders[8]; // 0x488  Wii too. Name ours
    // vptr 0x4a8, vtable 0x4DBDA8

    EPictureInPicture();          // 0x339B68
    virtual ~EPictureInPicture(); // 0x34DC80
    void operator delete(void *block) { MainHeap()->Free(block); }

    // Wii's names.
    void Update();                 // 0x34DCF8
    void Draw(ERC *erc);           // 0x339CE8
    f32 ClampToPixelX(f32 x);      // 0x34DE68
    f32 ClampToPixelY(f32 y);      // 0x34DEB8
    void resetPiP();               // 0x34DF10
    // resetPiP's body: DoPictureInPicture has it inline twice, so it needs a second name.
    void ResetInline()
    {
        mActive = 0;
        mObject = 0;
        field_0x8 = 1;
        mSize = 0;
        mText[0] = 0;
        mHasText = 0;
        mTime = 0.0f;
        mDuration = 0.0f;
        field_0x120 = 0;
    }
    TRect<f32> GetPIPRect();       // 0x34DDB8
    inline TRect<f32> GetPIPRectInline();
    void setupPortal();            // 0x33A748
    void DoPictureInPicture(bool show, cXObject *object, bool b, int durationMs, int c, int size,
                            bool d, bool keep, const u16 *text, bool e); // 0x34DF40
};

#endif
