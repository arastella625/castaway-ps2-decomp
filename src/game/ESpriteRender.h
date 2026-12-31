#ifndef GAME_ESPRITERENDER_H
#define GAME_ESPRITERENDER_H

#pragma interface

#include "base/core/ENodeList.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/EVec4.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/level/EOrderTableData.h"

class ELevelDrawData;
class ERC;
class ERModel;
class ERShader;
class SpriteSlot;
class cXObject;

// Wii: SpriteIdToResIdNode, a row of EGlobal's sprite table: the shader and the rectangle a
// sprite id stands for. Names ours.
struct SpriteIdToResIdNode {
    struct Placement {
        f32 mWidth, mHeight; // 0x00
        f32 mX, mY, mZ;      // 0x08
    };

    u32 mSpriteId;               // 0x00
    u32 field_0x4;               // 0x04  the shader's resource id
    const Placement *mPlacement; // 0x08
};

// Wii: ESpriteRender, what draws an object's sprite: the thought balloon over a Sim and the
// skill meter. 0x130 bytes. Fields without a Wii accessor are named by us.
class ESpriteRender {
public:
    // Wii: ESpriteRender::SpriteData, one of the balloon's rectangles.
    struct SpriteData {
        EVec2 mSize;     // 0x00
        EVec3 mOffset;   // 0x08
        EVec4 mColor __attribute__((aligned(16))); // 0x20  DrawDirectly sets w from the slot's fade

        SpriteData() {}
    };

    // mSkillMeterState. Which is which follows from UpdateSkillMeter. Names ours.
    enum { kMeterOff = 0, kMeterOn = 1, kMeterOn2 = 2, kMeterStop = 10 };

    int mMarked;           // 0x00  Wii: Mark, GetMarked. Deleted at the next Update
    int mMarkedAsNew;      // 0x04  Wii: MarkAsNew, GetMarkedAsNew
    int mSkillMeterState;  // 0x08
    f32 mSkillMeterValue;  // 0x0c  Wii: SetSkillmeterValue
    f32 mSkillMeterTime;   // 0x10  seconds in this state
    ERModel *mMeterModel;  // 0x14
    cXObject *mObject;     // 0x18  Wii: GetObject
    u32 mShaderID;         // 0x1c  the balloon's and each other shader's ID, then its reference
    ERShader *mShader;     // 0x20
    u32 mShaderID2;        // 0x24
    ERShader *mShader2;    // 0x28
    u32 mShaderID3;        // 0x2c
    ERShader *mShader3;    // 0x30
    ERShader *mShader4;    // 0x34
    u32 mShaderID4;        // 0x38
    ERShader *mShader5;    // 0x3c
    u32 mShaderID5;        // 0x40
    SpriteData mBalloon;   // 0x50  drawn with mShader, or with mShader4 and mShader5
    SpriteData mSprite2;   // 0x80  with mShader2
    SpriteData mSprite3;   // 0xb0  with mShader3
    EOrderTableData mOrder; // 0xe0
    EVec3 mPos;            // 0x11c  what mOrder sorts by

    ESpriteRender();          // 0x322540
    virtual ~ESpriteRender(); // 0x348FE0

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }

    void DeleteShaders();              // 0x322628
    void Update();                     // 0x322760
    void DrawIntoOrderTable();         // 0x322938
    void DrawDirectly(ERC *rc);        // 0x322BB8
    void SetSprite();                  // 0x3231D8
    void SetSkillMeterState(int state); // 0x324130
    void UpdateSkillMeter();           // 0x3490A0
    // Moves the meter between its states; gives its two colours and returns its size.
    f32 UpdateSkillMeter(EVec3 &color, EVec3 &outerColor); // 0x3242D0
    void DrawSkillMeter(ERC *rc); // 0x3245E0  Wii's name
    int SetUpRect(ERC *rc, const EVec3 &pos, f32 width, f32 height,
                  const SpriteData &data) const; // 0x323850
    int SetUpDoubleRect(ERC *rc, const EVec3 &pos, f32 width, f32 height, ERShader *a, ERShader *b,
                        const SpriteData &data); // 0x323B70
    static void SpriteRenderOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x349058

    void Mark() { mMarked = 1; }
};

// Wii: ESpriteRenderMan, the list of them.
class ESpriteRenderMan : public ENodeList {
public:
    ~ESpriteRenderMan(); // Wii: a function; inlined on PS2, in EGlobalReset.cpp
    void Update();              // 0x3490E8
    void RemoveMarkedSprites(); // 0x349140
    void DrawIntoOrderTable();  // 0x3491D8
    void DrawDirectly(ERC *rc); // 0x349218

    ESpriteRender *AddSprite(cXObject *object)
    {
        ESpriteRender *sprite = new ESpriteRender;
        sprite->mObject = object;
        AddTail((u32)sprite);
        return sprite;
    }
    void MarkSprite(cXObject *object)
    {
        for (ENodeListNode *node = mList.mHead; node; node = node->mNext) {
            ESpriteRender *sprite = (ESpriteRender *)node->mData;
            if (sprite->mObject == object)
                sprite->Mark();
        }
    }
};

#endif
