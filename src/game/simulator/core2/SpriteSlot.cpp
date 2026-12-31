#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"

// Wii core2: SpriteSlot(cXObject *), the descriptor constructor (SlotLoader.cpp) with every
// offset 0.
SpriteSlot::SpriteSlot(cXObject *object)
{
    mOffsetX = 0.0f;
    mOffsetY = 0.0f;
    mAltOffset = 0.0f;
    mObject = object;
    Globs::pEORGlobals->AllocSpriteRenderer(object);
    mSpriteID = 0;
    field_0x1c = 0;
    field_0x20 = 400;
    field_0x24 = 0;
    field_0x28 = 0;
    field_0x30 = 0;
    mTicksLeft = 0;
    mPriority = 0;
    mShowOverInactivePeople = 0;
    mBalloonSprite = -1;
    mOverlaySprite = -1;
    field_0x4c = 0.0f;
    Reset();
}

void SpriteSlot::Reset()
{
    mSpriteID = 0;
    field_0x1c = 0;
    mOptions = 0;
    field_0x50[0] = 1.0f;
    field_0x50[1] = 1.0f;
    field_0x58 = 1.0f;
    mPopSize = 1.0f;
    mAltOffset = field_0x4c;
    mTicksLeft = 0;
}

void SpriteSlot::SetSprite(ObjSelector *selector)
{
    mShownSelector = selector;
    mSpriteID = -1;
    field_0x2c = 1;
    field_0x30 = 0;
    field_0x34 = 1;
    Globs::pEORGlobals->UpdateSpriteRenderer(this);
    mBalloonSprite = -1;
    mOverlaySprite = -1;
}

void SpriteSlot::SetSprite(int id, int frames, bool backward)
{
    mSpriteID = id;
    field_0x2c = frames;
    if (backward) {
        field_0x30 = frames - 1;
        field_0x34 = -1;
    } else {
        field_0x30 = 0;
        field_0x34 = 1;
    }
    Globs::pEORGlobals->UpdateSpriteRenderer(this);
    mBalloonSprite = -1;
    mOverlaySprite = -1;
}

void SpriteSlot::AlternateWithSprite(int sprite, int ticks)
{
    field_0x1c = sprite;
    field_0x20 = ticks;
    mOptions |= 0x40;
}

void SpriteSlot::ActivateForTicks(int ticks)
{
    ActivateForTicksInline(ticks);
}

void SpriteSlot::ActivateForLoops(int loops)
{
    int ticks = field_0x2c * 12;
    ActivateForTicksInline(ticks * loops);
}
