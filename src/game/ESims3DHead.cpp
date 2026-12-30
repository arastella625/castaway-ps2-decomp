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
