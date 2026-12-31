#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/ERModel.h"
#include "game/CursorHighLight.h"
#include "game/PlumbBob.h"
#include "game/animation/SAnimator2.h"

// 0x321358: the mark over a Sim under the cursor, in the plumb bob's colour, or white over one that
// isn't selected.
void ESim::DrawCursorHighLight(ERC *rc, bool selected)
{
    if (_globals.mDisableObjectHighlighting || _globals.mPlayerPerson == mPerson || HasQueuedOperation())
        return;
    EVec3 color(PlumbBob::s_plumbBobParms.mColor);
    EMat4 orient;
    orient = mOrient;
    EVec3 &pos = *(EVec3 *)&orient[3];
    mCursorTime += _dt;
    if (!selected) {
        mCursorTime = 0.0f;
        color = EVec3(0.0f, 1.0f, 1.0f);
    }
    f32 sizes[2] = {1.1f, 1.6f};
    if (mCursorTime > kCursorTime) {
        int from = mCursorFrom;
        mCursorFrom = mCursorTo;
        mCursorTo = from;
        mCursorTime = 0.0f;
    }
    f32 size = BlendFloat(HermiteBlend(mCursorTime * (1.0f / kCursorTime)), sizes[mCursorFrom], sizes[mCursorTo]);
    f32 height = 1.0f;
    if (((ERModel *)mCursorModel)->mMdf.field_0x4) {
        size *= ((ERModel *)mCursorModel)->mScale;
        height *= ((ERModel *)mCursorModel)->mScale;
    }
    EMat4 mat;
    mat.Id();
    mat.Scale(size, size, height);
    mat.PostTranslate(pos.x, pos.y, pos.z + 0.1f);
    rc->ModelMatrices(&mat, 1);
    ELights lights;
    lights.mNumDirectional = 0;
    lights.mNumPoints = 0;
    lights.mAmbient = color;
    rc->Lights(&lights);
    ((ERModel *)mCursorModel)->Draw(rc);
}
