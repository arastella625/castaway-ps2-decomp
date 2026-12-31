#include "game/cas/CasNpcEditor.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/SimBodyPart.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/UserDataSaveLoad.h"

inline CasEvent::~CasEvent()
{
}

inline CasEventInitCharacter::~CasEventInitCharacter()
{
}

// The event keeps its own copy of the Sim (as in CAFTarget.cpp).
inline CasEventInitCharacter::CasEventInitCharacter(CasSimDescription &description, bool render, int id, bool block)
    : mSimDescription(0), mRenderCharacter(render), mId(id), mBlockOnLoad(block)
{
    SetCategory(CATEGORY_INIT_CHARACTER);
    mSimDescription = new CasSimDescription(description);
}

static inline CasSimDescription *GetSimDescription(const UserDataSaveLoad &data)
{
    return data.mSimDescription;
}

// Shows the character or the icon the editor stands on. Of the characters only an adult (type 0)
// is loaded; for an icon the edited Sim wears the part and the icon is drawn again.
bool CasNpcEditor::LoadCurrentCharacter()
{
    if (mEditType == EDIT_NPC) {
        UserDataSaveLoad data;
        if (!GetNpcData(field_0x10, &data))
            return false;
        int type;
        if (GetNeighborhood()) {
            Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(data.mRelationshipId);
            if (neighbor)
                type = neighbor->GetSimType();
            else
                return false;
        } else {
            return false;
        }
        if (type == 0) {
            GetMediator()->PostEventInline(CasEventInitCharacter(*GetSimDescription(data), true, 0, true));
            CasSimRenderer *renderer = GetMediator()->mSimRenderer;
            renderer->UpdateClothingChange();
            renderer->SetFaceImage(renderer->CreateImage((Sim::eImageModelSetType)0, 0x20, 0x20, 8, 0));
        }
    } else if (mEditType == EDIT_ICON) {
        CasSimDescription *sim = GetMediator()->GetEditSimDescriptionInline();
        if (!sim)
            return false;
        if (mTattoo) {
            if (mBodyPart->GetTattooLocation() != 4)
                sim->TattooIndex((Sim::eTattooLocation)mBodyPart->GetTattooLocation()) = mTattooIndex;
        } else {
            SimBodyPart *part = sim->GetBodyPart(mPart);
            part->CopyFrom(mBodyPart);
            part->Validate();
        }
        GetMediator()->PostEventInline(CasEventInitCharacter(*sim, true, 0, true));
        CasSimRenderer *renderer = GetMediator()->mSimRenderer;
        renderer->UpdateClothingChange();
        if (sim->GetFlag(0) != mMale)
            SetBodyPartData();
        int index = mBodyPart->GetBodyPartDBIndex();
        renderer->SetFaceImage(mBodyPart->CreateIcon(renderer->GetSimModel(), &mIcons[index].mCameraPos, &mIcons[index].mCameraTarget,
                                                     mIcons[index].mFov, mIcons[index].mBackgroundTexture, mIcons[index].mAnimation, mIconWidth,
                                                     mIconHeight, mIconDepth, mUseShadowMap));
    }
    return true;
}
