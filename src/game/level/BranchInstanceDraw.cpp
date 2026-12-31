#include "engine/graphics/EPS2RC.h"
#include "game/ISimInstance.h"
#include "game/animation/WindTree.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/EOrderTableData.h"

inline void BranchInstance::UpdateDrawPositionInline(EVec3 &offset)
{
    u32 count = mAnim.Controller()->GetNodeCount();
    for (u32 i = 0; i < count; i++)
        *(EVec3 *)&mAnim.Controller()->GetNodeMatrix(i)->m[3] += offset;
}

void BranchInstance::UpdateDrawPosition(EVec3 &offset)
{
    UpdateDrawPositionInline(offset);
}

// Wii: a call of the base's. PS2 draws the list with a function of its own for bones.
void BranchInstance::DrawDigest(ERC *rc, const DigestGeomShaderPtr *digest)
{
    digest->mShader->Select(rc, mData.mModifiableColor);
    ((EPS2RC *)rc)->DisplayListSkinned(digest->mDL);
}

// The order table calls it for a branch of a planted tree; mPlayer is the tree, field_0x30 the
// shader's index and the data to draw. The branch goes where the tree's tip has moved.
void BranchInstance::BranchMidOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    TreeInstance *owner = (TreeInstance *)entry->mPlayer;
    BranchInstance *branch = (BranchInstance *)entry->mOwner;
    InstanceData *instance = (InstanceData *)entry->field_0x30[1];
    int index = entry->field_0x30[0];
    branch->SetInstAlpha(owner->GetInstAlpha());
    EVec3 position = owner->GetTreeTipPos();
    u32 orient = branch->mBranchOrient;
    u32 style = owner->mBranchStyle;
    EVec3 offset = position - TreeBranchManager::GetManager()->GetLastPosition(style, orient);
    branch->UpdateDrawPositionInline(offset);
    TreeBranchManager::GetManager()->SetLastPosition(position, style, orient);
    const Digest *digest = &instance->mDigests[index];
    branch->DrawSetup(data.mRC, instance);
    branch->DrawDigest(data.mRC, digest);
    branch->DrawFinish(data.mRC);
}

// The order table calls it for a branch of an object; mPlayer is the object, field_0x30 the
// shader's index and the data to draw. The branch goes where the object's last node has moved.
void BranchInstance::BranchSimOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    ISimInstance *owner = (ISimInstance *)entry->mPlayer;
    BranchInstance *branch = (BranchInstance *)entry->mOwner;
    InstanceData *instance = (InstanceData *)entry->field_0x30[1];
    int index = entry->field_0x30[0];
    branch->SetInstAlpha(owner->GetInstAlpha());
    EVec3 position = owner->GetLastNodePos();
    u32 orient = branch->mBranchOrient;
    u32 style = owner->GetTreeType();
    EVec3 offset = position - TreeBranchManager::GetManager()->GetLastPosition(style, orient);
    branch->UpdateDrawPositionInline(offset);
    TreeBranchManager::GetManager()->SetLastPosition(position, style, orient);
    const Digest *digest = &instance->mDigests[index];
    branch->DrawSetup(data.mRC, instance);
    branch->DrawDigest(data.mRC, digest);
    branch->DrawFinish(data.mRC);
}
