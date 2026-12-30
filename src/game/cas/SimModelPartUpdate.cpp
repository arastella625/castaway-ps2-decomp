#include "game/cas/SimModelTSC6Inline.h"

#include "common/EVec2.h"
#include "engine/resource/ERModel.h"
#include "game/level/EIStaticModel.h"

void SimModelPart::Init(SimModelTSC6 *model, bool a)
{
    if (model) {
        mModel = model;
        if (a)
            mModel->SetSimModelPart((Character::eBodyPart)GetType(), this);
        mFlags.setFlag(10, true);
        Reset();
    }
}

// Loads the model the clothing asks for, or only redoes the part's skin map.
bool SimModelPart::Update(bool a, bool b, bool c)
{
    if (a) {
        return ChangeModel(GetExpectedModelIDInline(), b, c, true);
    }
    if (b)
        mModel->CompositeSkinPart(GetLayoutMapNumber());
    return false;
}

// Welding moves vertices, so the model is built again once it has been welded.
void SimModelPart::RebuildModified()
{
    if (mStaticModel && mStaticModel->mData.mModel && GetModelFlag(1) && !GetModelFlag(2))
        ((ERModel *)mStaticModel->mData.mModel)->RebuildAfterWelding();
    SetModelFlag(1, false);
}

// Joins the part to a neighbour where their vertices meet, within a ten-thousandth of a unit.
void SimModelPart::WeldSharedVertices(Character::eBodyPart part, bool a)
{
    SimModelPart *other = GetSimModelPart(part);
    if (mStaticModel && mStaticModel->mData.mModel && !GetModelFlag(2) && other && other->GetModel() &&
        other->GetModel()->mData.mModel && !other->GetModelFlag(2)) {
        ((ERModel *)mStaticModel->mData.mModel)
            ->WeldSharedVerts((ERModel *)other->GetModel()->mData.mModel, 0.0001f);
        if (a) {
            ((ERModel *)mStaticModel->mData.mModel)->RebuildAfterWelding();
            ((ERModel *)other->GetModel()->mData.mModel)->RebuildAfterWelding();
        } else {
            SetModelFlag(1, true);
            other->SetModelFlag(1, true);
        }
    }
}

// Puts the Sim's composited skin map on the model. A part with a second shader (hair, hats,
// the face) takes that one's texture from another part's map.
void SimModelPart::ApplySkin()
{
    if (!mStaticModel || GetModelFlag(2) || GetModelFlag(3))
        return;
    u32 shader = GetAltShaderID();
    ERTexture *texture = 0;
    if (shader)
        texture = GetQuadrantTexture(
            mModel->GetSimModelPartInline((Character::eBodyPart)GetAltBodyPart())
                ->GetLayoutMapNumber());
    mStaticModel->ReplaceBaseTexture(GetQuadrantTexture(GetLayoutMapNumber()), shader, texture,
                                     (EIStaticModel::ERenderPassReplaceTexture)0);
    TransformModelUV();
    SetModelFlag(3, true);
}

// The same for a map that has changed; the model's UVs are already moved.
void SimModelPart::ReapplySkin()
{
    if (!mStaticModel)
        return;
    u32 shader = GetAltShaderID();
    ERTexture *texture = 0;
    if (shader)
        texture = GetQuadrantTexture(
            mModel->GetSimModelPartInline((Character::eBodyPart)GetAltBodyPart())
                ->GetLayoutMapNumber());
    mStaticModel->ReplaceBaseTexture(GetQuadrantTexture(GetLayoutMapNumber()), shader, texture,
                                     (EIStaticModel::ERenderPassReplaceTexture)0);
    SetModelFlag(3, true);
}

// Flag 11 marks a part of the set being changed to: its neighbours are in that set too.
SimModelPart *SimModelPart::GetSimModelPart(Character::eBodyPart part)
{
    if (!mModel)
        return 0;
    if (GetModelFlag(11))
        return mModel->GetChangingSimModelPart(part);
    return mModel->GetSimModelPartInline(part);
}

EIStaticModel *SimModelPart::GetModelPart(Character::eBodyPart part)
{
    if (!mModel)
        return 0;
    if (GetModelFlag(11))
        return mModel->GetChangingModelPart(part);
    return mModel->GetModelPart(part);
}

// The morph targets of a face region are models too: rows 1 to 4 of the head's clothing set.
void SimModelPartHead::GetMorphTargetResID(Sim::eMorphTargetRegion region, u32 *ids, u32 count)
{
    memset(ids, 0, 4);
    int index = 0;
    switch (region) {
    case 3:
        index = mBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(1, 0);
        break;
    case 0:
        index = mBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(2, 0);
        break;
    case 2:
        index = mBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(3, 0);
        break;
    case 1:
        index = mBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(4, 0);
        break;
    }
    if (index) {
        const Sim::BodyPartGeometryTSC6 *data = mBodyPart->clothingSetData;
        if (data) {
            int size = data->modelIDs.size();
            int last = index - 1;
            last += count;
            if (size >= last) {
                for (u32 i = 0; i < count; i++)
                    ids[i] = data->modelIDs[index + i];
            }
        }
    }
}

void SimModelPart::DeallocateModel()
{
    if (mStaticModel) {
        if (mStaticModel->mData.mModel && GetModelFlag(8) && !GetModelFlag(2))
            ((ERModel *)mStaticModel->mData.mModel)->CleanMorphTargets(false);
        delete (EStorable *)mStaticModel;
        mStaticModel = 0;
    }
    SetModelFlag(1, false);
    SetModelFlag(2, false);
    SetModelFlag(3, false);
    SetModelFlag(4, false);
}

// Moves the model's texture coordinates to the part's corner of the skin map.
void SimModelPart::TransformModelUV()
{
    if (!mStaticModel || !mStaticModel->mData.mModel)
        return;
    EVec2 a, b, d, e;
    u32 c = 0;
    GetModelUVTransformParameters(a, b, c, d, e);
    ((ERModel *)mStaticModel->mData.mModel)->TransformModelUV(a, b, c, d, e, true);
}

// Flag 2 records that the morph data is gone, so nothing tries to weld or morph the part again.
void SimModelPart::DeallocateMorphResources()
{
    if (mStaticModel && mStaticModel->mData.mModel &&
        (((ERModel *)mStaticModel->mData.mModel)->GetNumLattices() ||
         ((ERModel *)mStaticModel->mData.mModel)->IsWeldable())) {
        SetModelFlag(2, true);
        ((ERModel *)mStaticModel->mData.mModel)->FreeAllMorphTargetAndLatticeResource(true);
        ((ERModel *)mStaticModel->mData.mModel)->FreeStripResource();
        ((ERModel *)mStaticModel->mData.mModel)->FreeMorphStripResource();
    }
}

bool SimModelPartHead::ClothingSetHasMorphTargets() const
{
    const Sim::BodyPartGeometryTSC6 *data = mBodyPart->clothingSetData;
    if (!data || data->modelIDs.size() == 0)
        return false;
    return true;
}

void SimModelPartHead::LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion region)
{
    if (!mStaticModel || !mStaticModel->mData.mModel)
        return;
    if (region == 9)
        return;
    ERModel *model = (ERModel *)mStaticModel->mData.mModel;
    u32 count = GetNumMorphTargetsInRegion(region);
    u32 ids[4];
    GetMorphTargetResID(region, ids, count);
    for (u32 i = 0; i < count; i++) {
        if (ids[i])
            model->RegisterCurrentBrowseMorphTarget(ids[i], i);
    }
}

// Bare arms need no sleeves: flag 6 of the clothing set says so.
bool SimModelPartSleeves::VerifyRequiredModels() const
{
    if (mBodyPart->clothingSetData->flags & 0x40) {
        if (mStaticModel)
            return false;
    } else if (!mStaticModel) {
        return false;
    }
    return true;
}

// Wii: TRect's Width and Height and EVec2's Set.
static inline u16 RectWidth(const TRect<u16> &rect) { return rect.right - rect.left; }
static inline u16 RectHeight(const TRect<u16> &rect) { return rect.bottom - rect.top; }
static inline void SetVec2(EVec2 &v, f32 x, f32 y)
{
    v.x = x;
    v.y = y;
}

// GetCurrentModelID, inlined here.
static inline u32 GetCurrentModelIDInline(const SimModelPart *part)
{
    if (part->mStaticModel == 0 || part->mStaticModel->mData.mModel == 0)
        return 0;
    return part->mStaticModel->mData.mModel->field_0x8;
}

// Where the part's corner of the skin map lies, as a size and an origin from 0 to 1, and the
// same for the map the second shader takes.
void SimModelPart::GetModelUVTransformParameters(EVec2 &a, EVec2 &b, u32 &c, EVec2 &d, EVec2 &e)
{
    TRect<u16> rect = mBodyPart->GetLayoutMapRect();
    SetVec2(a, RectWidth(rect) * 0.0078125f, RectHeight(rect) * 0.0078125f);
    SetVec2(b, rect.left * 0.0078125f, rect.top * 0.0078125f);
    c = GetAltShaderID();
    if (!c) {
        SetVec2(d, 0.0f, 0.0f);
        SetVec2(e, 0.0f, 0.0f);
    } else {
        SimModelPart *other = mModel->GetSimModelPartInline((Character::eBodyPart)GetAltBodyPart());
        TRect<u16> otherRect = other->mBodyPart->GetLayoutMapRect();
        SetVec2(d, RectWidth(otherRect) * 0.0078125f, RectHeight(otherRect) * 0.0078125f);
        SetVec2(e, otherRect.left * 0.0078125f, otherRect.top * 0.0078125f);
    }
}

// EIStaticModel's operator new, which PS2 inlines here.
static inline void *operator new(unsigned int size, EAHeap *heap)
{
    return heap->MallocAlignedWrapper(size, 0x10, 0, 0);
}

// Swaps the part's model for the one with this resource ID, 0 for none. Returns whether anything
// changed.
bool SimModelPart::ChangeModel(u32 id, bool a, bool b, bool c)
{
    if (id == 0) {
        if (mStaticModel) {
            DeallocateModel();
            return true;
        }
        return false;
    }
    if (GetCurrentModelIDInline(this) == id)
        return false;
    DeallocateModel();
    SetModelFlag(4, true);
    mStaticModel = ::new (MainHeap()) EIStaticModel;
    if (mStaticModel) {
        mStaticModel->SetModel(id, false, 0, 0);
        mStaticModel->Init();
        if (mStaticModel->mData.mModel && mStaticModel->mData.mModel->mManager)
            mStaticModel->mData.mModel->Detach();
        if (GetModelFlag(8) && ClothingSetHasMorphTargets()) {
            ERModel *model = (ERModel *)mStaticModel->mData.mModel;
            if (model) {
                u32 count = GetMaxNumMorphTargetsInAnyRegion();
                model->AllocateMorphTargetArray(count, GetNumMorphTargetRegions());
            }
        }
        SetModelFlag(1, true);
    }
    if (b) {
        ApplyLatticeMorphing();
        if (GetModelFlag(8))
            ApplyMorphTargets(false);
    }
    ApplySkin();
    if (a)
        mModel->CompositeSkinPart(GetLayoutMapNumber());
    return true;
}
