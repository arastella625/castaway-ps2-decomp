#include "game/ESpriteRenderInline.h"
#include "common/EGlobal.h"
#include "engine/manager/EShaderManager.h"
#include "game/simulator/objectdata/XObjLang.h"

extern u32 gValueIndexShaders[]; // 0x49AAC0  Wii too: the shaders of the digits 0 to 9

// The shader drawn for a sprite that has none.
const u32 kNoSpriteShader = 0xD59C7BB5;

// The part of an object's definition that names its picture. Names ours.
struct SpriteDefinition {
    u8 pad_0x0[0xc0];
    struct Catalog {
        u32 pad_0x0[7];
        u32 mShaderID; // 0x1c
    } *mCatalog; // 0xc0
};

inline SpriteDefinition *GetSpriteDefinition(ObjSelector *selector)
{
    return (SpriteDefinition *)selector->GetDefinition();
}

// Wii: EVec2::Set.
inline void SetSize(EVec2 &size, f32 width, f32 height)
{
    size.x = width;
    size.y = height;
}

// Loads the shaders of what the object's sprite slot shows now, and places them: the skill meter
// and marker of a Sim, a want's picture, a number from 0 to 99, another object, or a sprite.
void ESpriteRender::SetSprite()
{
    DeleteShaders();
    SpriteSlot *slot = mObject->GetSpriteSlot();
    int spriteID = slot->mSpriteID;
    mBalloon.mColor = 1.0f;
    mSprite2.mColor = 1.0f;
    mSprite3.mColor = 1.0f;

    if ((slot->mOptions >> 4) & 1) { // Wii: IsSkillMeter
        ESim *sim = (ESim *)mObject->mESimPerson;
        if (slot->IsActive()) {
            if (slot->mSpriteID < 10) {
                mSkillMeterValue = slot->mSpriteID * 0.1f;
                SetSkillMeterState(1);
            } else {
                mSkillMeterValue = (slot->mSpriteID - 10.0f) * 0.1f;
                SetSkillMeterState(2);
            }
            SetPlumbBobState(sim, 1);
        } else {
            SetPlumbBobState(sim, 0);
        }
    } else if (((slot->mOptions >> 7) & 1) && slot->mSpriteID != -1) { // Wii: IsWantIcon
        mShaderID = slot->mSpriteID;
        if (!mShaderID)
            mShaderID = kNoSpriteShader;
        mShader = (ERShader *)_shaderman.AddRefAsync(mShaderID);
        mBalloon.mColor = 1.0f;
        mBalloon.mOffset.Set(0.0f, 0.0f, 0.65f);
        SetSize(mBalloon.mSize, 0.2f, 0.2f);
    } else if (spriteID >= 1000 && spriteID < 1100) {
        int index = spriteID - 1000;
        int value = index < 100 ? index : 99;
        int tens = value / 10;
        int ones = value % 10;
        mShaderID5 = gValueIndexShaders[tens];
        mShaderID4 = gValueIndexShaders[ones];
        mShader5 = (ERShader *)_shaderman.AddRefAsync(mShaderID5);
        mShader4 = (ERShader *)_shaderman.AddRefAsync(mShaderID4);
        mBalloon.mOffset.Set(0.0f, 0.0f, 0.8f);
        SetSize(mBalloon.mSize, 0.03f, 0.0875f);
        mBalloon.mColor = 1.0f;
    } else if (slot->mSpriteID == -1) {
        ObjSelector *selector = (ObjSelector *)slot->field_0x28;
        if (selector && selector->GetIsPerson()) {
            selector->GetThumbnail(&mShader);
            if (!mShader) {
                mShaderID = kNoSpriteShader;
                mShader = (ERShader *)_shaderman.AddRefAsync(kNoSpriteShader);
            } else {
                mShaderID = mShader->GetResId();
            }
        } else {
            mShaderID = kNoSpriteShader;
            if (selector && GetSpriteDefinition(selector)->mCatalog) {
                u32 id = GetSpriteDefinition(selector)->mCatalog->mShaderID;
                if (id)
                    mShaderID = id;
            } else {
                // A picture from another part of the same object.
                ObjSelector *master = selector->GetMasterSelector();
                ObjSelector *other = GetObjectFolder()->GetNextSelector(0);
                while (other) {
                    if (other != selector) {
                        SpriteDefinition *definition = GetSpriteDefinition(other);
                        if (other->GetMasterSelector() == master && definition->mCatalog
                            && definition->mCatalog->mShaderID) {
                            mShaderID = definition->mCatalog->mShaderID;
                            break;
                        }
                    }
                    other = GetObjectFolder()->GetNextSelector(other);
                }
            }
            mShader = (ERShader *)_shaderman.AddRefAsync(mShaderID);
        }
        mBalloon.mOffset.Set(0.0f, 0.0f, 0.65f);
        SetSize(mBalloon.mSize, 0.2f, 0.2f);
        mBalloon.mColor = 1.0f;
    } else {
        const SpriteIdToResIdNode *node = _globals.ConvertSpriteIdToResId(spriteID);
        if (node) {
            mShaderID = node->field_0x4;
            mBalloon.mOffset.Set(node->mPlacement->mX, node->mPlacement->mY, node->mPlacement->mZ);
            SetSize(mBalloon.mSize, node->mPlacement->mWidth, node->mPlacement->mHeight);
            if (!mShaderID)
                mShaderID = kNoSpriteShader;
            mShader = (ERShader *)_shaderman.AddRefAsync(mShaderID);
        }
    }

    const SpriteIdToResIdNode *balloon = _globals.ConvertSpriteIdToResId(slot->mBalloonSprite);
    mShaderID2 = 0;
    if (balloon) {
        mShaderID2 = balloon->field_0x4;
        mSprite2.mOffset.Set(balloon->mPlacement->mX, balloon->mPlacement->mY, balloon->mPlacement->mZ);
        SetSize(mSprite2.mSize, balloon->mPlacement->mWidth, balloon->mPlacement->mHeight);
    }
    if (slot->mBalloonSprite != -1 && mShaderID2)
        mShader2 = (ERShader *)_shaderman.AddRefAsync(mShaderID2);

    const SpriteIdToResIdNode *overlay = _globals.ConvertSpriteIdToResId(slot->mOverlaySprite);
    mShaderID3 = 0;
    if (overlay) {
        mShaderID3 = overlay->field_0x4;
        mSprite3.mOffset.Set(overlay->mPlacement->mX, overlay->mPlacement->mY, overlay->mPlacement->mZ);
        SetSize(mSprite3.mSize, overlay->mPlacement->mWidth, overlay->mPlacement->mHeight);
    }
    if (slot->mOverlaySprite != -1 && mShaderID3)
        mShader3 = (ERShader *)_shaderman.AddRefAsync(mShaderID3);
    mMarkedAsNew = 0;
}
