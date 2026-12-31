#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/ERModel.h"
#include "game/ISimsObjectModel.h"
#include "game/PlumbBob.h"
#include "game/CursorHighLight.h"

// 0x337028: ESim::DrawCursorHighLight for an object; the time turns into thousandths here.
void ISimsObjectModel::DrawCursorHighLight(ERC *rc, EVec3 &pos, bool selected)
{
    if (_globals.mDisableObjectHighlighting)
        return;
    EVec3 color(PlumbBob::s_plumbBobParms.mColor);
    mCursorTime += _dt;
    if (!selected) {
        mCursorTime = 0.0f;
        color = EVec3(0.0f, 1.0f, 1.0f);
    }
    int time = (int)(mCursorTime * 1000.0f) % 800;
    int from = 0;
    int to = 1;
    if (time > 400) {
        from = 1;
        to = 0;
    }
    time %= 400;
    f32 sizes[2] = {1.1f, 1.6f};
    f32 size = BlendFloat(HermiteBlend(time * (1.0f / 1000.0f) * (1.0f / kCursorTime)), sizes[from], sizes[to]);
    f32 height = 1.0f;
    if (mCursorModel->mMdf.field_0x4) {
        size *= mCursorModel->mScale;
        height *= mCursorModel->mScale;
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
    mCursorModel->Draw(rc);
}
