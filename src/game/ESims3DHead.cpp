#include "game/ESims3DHead.h"
#include "engine/graphics/ERShader.h"
#include "game/ESpriteRenderInline.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EResourceManager.h"

ESims3DHead::ESims3DHead(ESim *sim)
{
    mSim = sim;
    mPerson = 0;
    InitHead(sim->mPerson);
    mMatrix.Id();
}

ESims3DHead::~ESims3DHead()
{
}

void ESims3DHead::InitShaders()
{
    if (!m_pHeadBorder)
        m_pHeadBorder = (ERShader *)_shaderman.AddRef(0x9F93FF74, 0, 0);
}

void ESims3DHead::ResetShaders()
{
    RELEASE_REF(m_pHeadBorder);
}

void ESims3DHead::InitHead(cXPerson *person)
{
    mPerson = person;
    mWindow.SetProjection(14.0f, 1.0f, 0.5f, 500.0f);
    mOffset.x = 0.0845f;
    mOffset.y = 0.0f;
    mOffset.z = 0.11800003f;
}

void ESims3DHead::Update()
{
}

#ifdef NON_MATCHING
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/graphics/ELights.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/resource/ERModel.h"
#include "game/CameraDirector.h"
#include "game/cas/SimModelTSC6.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/UITables.h"

extern u32 _framecount; // 0x49FDB8

// Names ours; the Wii has both written out twice. The first test decides nothing: what it guarded,
// an assertion perhaps, is gone from both builds.
static inline void ClearLastColumn(EMat4 &mat)
{
    if (mat[0][3] == 0.0f && mat[1][3] == 0.0f && mat[2][3] == 0.0f && mat[3][3] == 1.0f) {
    }
    mat[0][3] = 0.0f;
    mat[1][3] = 0.0f;
    mat[2][3] = 0.0f;
    mat[3][3] = 1.0f;
}

// Wii: __as__5EVec4FRC5EVec3. w stays.
static inline void SetXYZ(EVec4 &row, const EVec3 &v)
{
    row.x = v.x;
    row.y = v.y;
    row.z = v.z;
}

// The body HasQueuedOperation has.
inline int ESim::HasQueuedOperationInline() const
{
    return field_0x76c > 0 ? 1 : mQueuedOperation;
}

// The corner's window: a border while the Sim changes, and else the head, seen from in front and lit
// by two lights that turn with it. The logic is complete. 82 of 865 words differ with 0x50 bytes set
// aside on the stack before `lights` (`{ u32 space[20]; }`), and all from one cause: the game takes
// the address of that space, and of `up`, right after BlendQuat, which moves the registers of the
// copies after it. Without the space the stack differs too. What stood there isn't known; the Wii
// has nothing. Tried: a matrix and a vector, the parts' array or an inline function there, the
// camera's set-up as one inline function, constructors for eye and up, and unused sums of vectors.
void ESims3DHead::Draw(ERC *rc, structDrawCBparams *params)
{
    CameraDirector *director = _globals.mCameraDirector;
    if (director && director->IsInControl() && director->GetLetterBox())
        return;

    EWindow *window = EWindow::m_pCurrentWindow;
    EWindow *window3D = EWindow::m_pCurrent3DWindow;
    f32 right = params->mMax->x * (1.0f / 640.0f);
    f32 bottom = params->mMax->y * (1.0f / 448.0f) + 0.006f;
    f32 left = params->mMin->x * (1.0f / 640.0f);
    f32 top = params->mMin->y * (1.0f / 448.0f);
    mCorner.x = left;
    mCorner.y = 0.0f;
    mCorner.z = top;
    mWindow.SetViewport(TRect<f32>(left, top, right, bottom));
    if (mSim->HasQueuedOperationInline()) {
        mWindow.E3DWindow::Select(rc);
        rc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
        rc->ZTest(true, 2, 0, 0);
        rc->AlphaTest(true, 5, 0.5f, 0);
        if (window3D)
            window3D->Select(rc);
        else if (window)
            window->Select(rc);
        m_pHeadBorder->Select(rc, 0);
        rc->Rect(EVec2(mWindow.mClip.left - 0.005f, mWindow.mClip.top),
                 EVec2(mWindow.mClip.right + 0.005f, mWindow.mClip.bottom), EVec2(0.0f, 1.0f),
                 EVec2(1.0f, 0.0f), _YELLOW, 0.0f);
        return;
    }

    EAnimController *anim = &mSim->mAnimController;
    EMat4 orient;
    orient = mSim->mOrient;
    anim->Compute(orient, _framecount);
    int nodeCount = anim->GetNodeCount();
    EMat4 *nodeMatrices = anim->GetNodeMatrices();
    rc->ModelMatrixList(nodeMatrices, nodeCount);

    // The head, and the node below it.
    EMat4 headOrient;
    f32 distance = 0.185f;
    int head = 16;
    int neck = 15;
    if (_globals.mPlayerPerson->IsChimp()) {
        head = 27;
        neck = 26;
    } else if (_globals.mPlayerPerson->IsBoar()) {
        head = 25;
        neck = 24;
    } else {
        switch (_globals.mPlayerPerson->GetSimType()) {
        case 0:
            break;
        case 1:
            head = 27;
            neck = 26;
            break;
        case 5:
            head = 25;
            neck = 24;
            break;
        default:
            distance = 0.14f;
            break;
        }
    }
    anim->CalcNodeOrient(neck, headOrient);
    EVec3 pos;
    pos.x = headOrient[3].x;
    pos.y = headOrient[3].y;
    pos.z = headOrient[3].z;
    EVec3 zero(0.0f);
    SetXYZ(headOrient[3], zero);
    ClearLastColumn(headOrient);
    EMat4 neckOrient;
    anim->CalcNodeOrient(head, neckOrient);
    SetXYZ(neckOrient[3], zero);
    ClearLastColumn(neckOrient);
    EMat4 blend;
    blend.BlendQuat(0.5f, headOrient, neckOrient);

    EVec3 eye;
    eye = EVec3(0.0f, 1.25f, 0.0f);
    eye *= blend;
    EVec3 up;
    up = EVec3(1.0f, 0.0f, 0.0f);
    up *= blend;
    pos += distance * up;
    EVec3 side;
    side = Cross(up, eye);
    EVec3 front(eye);
    eye += pos;
    mWindow.SetLookAt(eye, pos, up);
    mWindow.E3DWindow::Select(rc);
    rc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    rc->ZTest(true, 2, 0, 0);
    rc->AlphaTest(true, 5, 0.5f, 0);

    ELights lights;
    lights.mNumDirectional = 2;
    lights.mNumPoints = 0;
    if (mPerson->IsGhost())
        lights.mAmbient = EVec3(0.65f, 0.65f, 2.0f);
    else if (mPerson->IsGreen())
        lights.mAmbient = EVec3(0.8f, 1.8f, 0.65f);
    else
        lights.mAmbient = EVec3(0.4f, 0.4f, 0.4f);
    lights.mDirectional[0].mColor = EVec3(0.35f, 0.35f, 0.5f);
    lights.mDirectional[1].mColor = EVec3(0.5f, 0.5f, 0.45f);
    lights.mDirectional[0].mDirection = side * 10.0f + up * -3.0f + front * -10.0f;
    lights.mDirectional[1].mDirection = side * -10.0f + up * -3.0f + front * -10.0f;
    Normalize(lights.mDirectional[0].mDirection);
    Normalize(lights.mDirectional[1].mDirection);
    rc->Lights(&lights);

    SimModelTSC6 *model = mSim->mSimModel;
    if (model && !mSim->field_0x794) {
        Character::eBodyPart parts[16];
        u32 count = 0;
        model->GetImageModels((Sim::eImageModelSetType)1, parts, 15, count);
        for (u32 i = 0; i < count; i++) {
            EIStaticModel *part = model->GetModelPart(parts[i]);
            if (part && part->GetModel())
                part->GetModel()->Draw(rc);
        }
        rc->ModelMatrixList(nodeMatrices, nodeCount);
        if (model->GetModelPart((Character::eBodyPart)29))
            model->GetModelPart((Character::eBodyPart)29)->GetModel()->Draw(rc);
    }
    rc->ModelMatrixList(nodeMatrices, nodeCount);
    if (window3D)
        window3D->Select(rc);
    else if (window)
        window->Select(rc);
}
#endif
