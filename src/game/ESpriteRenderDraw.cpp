#include "game/ESpriteRenderInline.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"

void ESpriteRender::DrawDirectly(ERC *rc)
{
    if (mMarked)
        return;
    SpriteSlot *slot = mObject->GetSpriteSlot();
    if (!slot->IsActive())
        return;
    ISimInstance *instance = (ISimInstance *)mObject->GetISimInstance();
    if (!instance)
        return;
    rc->ModelMatrixId();

    EVec3 pos;
    if (instance->mObject && instance->mObject->mSelector->GetIsPerson()) {
        ((SAnimator *)instance->mObject->GetPerson()->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, pos);
        f32 offset = slot->mAltOffset;
        pos.z += offset;
    } else {
        pos = instance->GetBounds()->Center();
        pos.z = slot->mAltOffset;
    }
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (window)
        pos += Scale(*(EVec4 *)window->mCamera.m[2], 0.125f);

    f32 scaleX = slot->field_0x50[0];
    f32 scaleY = slot->field_0x50[1];
    int drawn = 1;
    // The balloon behind the picture, moved back by its shader's sort offset.
    if (mShader2) {
        int sort = mShader2->GetShader()->mDef.mSortOffset;
        EVec3 back;
        back = Scale(Scale(*(EVec4 *)window->mCamera.m[2], sort), 0.01f);
        mSprite2.mColor.w = slot->field_0x58;
        mShader2->Select(rc, 0);
        drawn = SetUpRect(rc, mSprite2.mOffset + pos + back, mSprite2.mSize.x * scaleX,
                          mSprite2.mSize.y * scaleY, mSprite2);
    }
    if (mShader) {
        if (!drawn)
            return;
        mBalloon.mColor.w = slot->field_0x58;
        mShader->Select(rc, 0);
        SetUpRect(rc, mBalloon.mOffset + pos, mBalloon.mSize.x * scaleX,
                  mBalloon.mSize.y * scaleY, mBalloon);
        if (mShader3) {
            mShader3->Select(rc, 0);
            int sort = mShader3->GetShader()->mDef.mSortOffset;
            EVec3 back;
            back = Scale(Scale(*(EVec4 *)window->mCamera.m[2], sort), 0.01f);
            SetUpRect(rc, mSprite3.mOffset + pos + back, mSprite3.mSize.x * scaleX,
                      mSprite3.mSize.y * scaleY, mSprite3);
        }
    } else if (mShader4 && mShader5) {
        mBalloon.mColor.w = slot->field_0x58;
        SetUpDoubleRect(rc, mBalloon.mOffset + pos, mBalloon.mSize.x * scaleX,
                        mBalloon.mSize.y * scaleY, mShader5, mShader4, mBalloon);
    }
}
