#include "game/animation/SAnimator2.h"
#include "engine/graphics/ERShader.h"
#include "common/EBound3.h"
#include "engine/graphics/E3DWindow.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"
#include "game/simulator/core2/cXPerson.h"

// A service NPC is one model with no morphs, so its matrices are enough. Its skin draws by itself.
void ESim::ServiceNpcOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    if (entry->field_0x30[2] & 2)
        return;
    ESim *sim = (ESim *)entry->mOwner;
    ERC *erc = data.mRC;
    if (sim->field_0x78c) {
        EMat4 orient;
        orient = sim->mOrient;
        sim->mAnimController.Draw(erc, (ERModel *)sim->mNPCModel, orient);
        ((SAnimator *)sim->mPerson->mAnimator)->DrawProps(erc, false, 0);
    }
    sim->DrawSimAndNpcCommonItems(erc);
    data.DirtyModelMatrix();
    data.DirtyShader();
}

int ESim::VisibilityTest(E3DWindow &window)
{
    if (HasQueuedOperation())
        return 0;
    if (mAnimController.GetNodeMatrices()) {
        EMat4 orient;
        orient = mOrient;
        EBound3 box(0.0f);
        mAnimController.CalcTightBoundBox(orient, box, 0);
        return window.Test(box);
    }
    return window.Test(*(const EBoundSphere *)pad_0x150);
}
