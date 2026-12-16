#include "game/cas/CasNpcEditor.h"

#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SimBodyPart.h"

inline CasListener::~CasListener()
{
}

CasNpcEditor::CasNpcEditor()
    : mEditType(EDIT_NONE), field_0xc(0), field_0x10(0), mLoadDelay(0.0f), mBodyPart(0), mMale(false),
      mPart((Character::eBodyPart)0x1a), mPartDBIndex(0), field_0x2ad(0), field_0x2ae(0),
      field_0x2af(0), field_0x2b0(0), field_0x2b4(3), field_0x2b8(0),
      mFirstPart((Character::eBodyPart)0x1a), mFirstSimType(5), mFirstClothingSet(0), mFirstStyle(0),
      mFirstTexture(0), mFirstDegradation(0), field_0x2c8(0x80), field_0x2cc(0x80), field_0x2d0(0x20),
      field_0x2d4(0), field_0x2d8(0)
{
    field_0x18[0] = 0;
    field_0x38[0] = 0;
}

CasNpcEditor::~CasNpcEditor()
{
    delete mBodyPart;
    mBodyPart = 0;
}

void CasNpcEditor::Enable(eNPCEditTypeFlag type)
{
    if ((int)type < 3) {
        mEditType = type;
        field_0x58 = "";
        field_0x5c = "";
        field_0x60 = "";
        if (type == EDIT_ICON)
            ReadIconConfig();
    } else {
        mEditType = EDIT_NONE;
    }
}

bool CasNpcEditor::SaveSim()
{
    switch (mEditType) {
    case EDIT_NPC:
        return SaveNpc();
    case EDIT_ICON:
        return SaveIcon();
    }
    return false;
}

bool CasNpcEditor::IsLoadInProgress() const
{
    return mLoadDelay > 0.0f;
}

void CasNpcEditor::SetBodyPartData()
{
    CasSimDescription *description = mMediator->GetEditSimDescriptionInline();
    if (description)
        mMale = description->GetFlag(0);
    delete mBodyPart;
    mBodyPart = 0;
    mBodyPart = SimBodyPart::CreateInstance(mPart, mMale);
}

// Puts the Sim and the clothes the configuration names on screen.
void CasNpcEditor::DoInitialLoad()
{
    Character::eBodyPart part = mFirstPart;
    int index = part - 0x1a;
    if (index >= 0 && index < 13) {
        mPart = part;
        mPartDBIndex = CasUtils::GetBodyPartDBIndex(part);
    }
    if (mFirstSimType != 5) {
        CasSimDescription *description = mMediator->GetEditSimDescriptionInline();
        if (description) {
            bool male = description->GetFlag(0);
            if (mFirstSimType == 0) {
                if (!male)
                    description->InitializeToDefaultCostume(true);
            } else if (male) {
                description->InitializeToDefaultCostume(false);
            }
        }
    }
    SetBodyPartData();
    if (mBodyPart) {
        mBodyPart->SetClothingSetIndex(mFirstClothingSet);
        mBodyPart->StyleIndex() = mFirstStyle;
        mBodyPart->ModelCodeIndex() =
            mBodyPart->CalculateModelCodeIndexFromStyleIndex(mBodyPart->StyleIndex());
        mBodyPart->ModelIndex() = mBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
            mBodyPart->ModelCodeIndex(), mBodyPart->StyleIndex());
        mBodyPart->TextureIndex() = mFirstTexture;
        mBodyPart->DegradationState() = mFirstDegradation;
    }
    field_0x2d4 = true;
    mLoadDelay = 0.01f;
}
