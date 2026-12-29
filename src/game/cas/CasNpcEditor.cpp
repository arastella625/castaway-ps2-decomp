#include "game/cas/CasNpcEditor.h"

#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SimBodyPart.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/utility/ConfigReader.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"

extern "C" int strnicmp(const char *a, const char *b, unsigned int count); // 0x47DF90

inline CasListener::~CasListener()
{
}

CasNpcEditor::CasNpcEditor()
    : mEditType(EDIT_NONE), field_0xc(0), field_0x10(0), mLoadDelay(0.0f), mBodyPart(0), mMale(false),
      mPart((Character::eBodyPart)0x1a), mPartDBIndex(0), field_0x2ad(0), field_0x2ae(0),
      field_0x2af(0), mTattoo(0), field_0x2b4(3), mTattooIndex(0),
      mFirstPart((Character::eBodyPart)0x1a), mFirstSimType(5), mFirstClothingSet(0), mFirstStyle(0),
      mFirstTexture(0), mFirstDegradation(0), mIconHeight(0x80), mIconWidth(0x80), mIconDepth(0x20),
      mInitialized(0), mUseShadowMap(0)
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
    mInitialized = true;
    mLoadDelay = 0.01f;
}

#ifdef NON_MATCHING
#include "base/core/ewcs.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/simulator/core/UserDataSaveLoad.h"
#include "game/ui/core/UIAUDIO.h"

// All 402 words match once UserDataSaveLoad has its inline constructor and its virtual destructor
// (vtable 0x4AC908 at 8), which this header does not declare yet.
// Wii: GetBtnPressed and GetBtnDown, inlined on PS2.
static inline bool GetBtnPressed(EController *controller, u32 mask)
{
    return controller->GetBtnResult(controller->GetBtnPressedMask(0), false, mask);
}

static inline bool GetBtnDown(EController *controller, u32 mask)
{
    return controller->GetBtnResult(controller->GetBtnDownMask(0), false, mask);
}

// Wii: UserDataSaveLoad::GetSimDescription. The accessor is what puts the load of the description
// ahead of the stores before the first copy.
static inline CasSimDescription *GetSimDescription(const UserDataSaveLoad &data)
{
    return data.mSimDescription;
}

// The editor's buttons: two step through the characters or the icons, one saves what is shown or,
// with another held, all of them, one goes to the next body part's icon and one reads the icon
// settings again. A sound tells whether it worked.
void CasNpcEditor::Update(f32 dt)
{
    if (!mEditType)
        return;
    if (!mInitialized)
        DoInitialLoad();
    if (IsLoadInProgress()) {
        mLoadDelay -= dt;
        if (mLoadDelay <= 0.0f) {
            mLoadDelay = 0.0f;
            if (LoadCurrentCharacter())
                UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
            else
                UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
        }
    }
    bool next = GetBtnPressed(_pCtrlMan->GetController(0), s_buttonInfo[0].mButton);
    bool previous = GetBtnPressed(_pCtrlMan->GetController(0), s_buttonInfo[2].mButton);
    bool save = GetBtnPressed(_pCtrlMan->GetController(0), s_buttonInfo[3].mButton);
    bool all = GetBtnDown(_pCtrlMan->GetController(0), s_buttonInfo[4].mButton);
    bool part = GetBtnPressed(_pCtrlMan->GetController(0), s_buttonInfo[5].mButton);
    bool read = GetBtnPressed(_pCtrlMan->GetController(0), s_buttonInfo[6].mButton);
    if (mEditType == EDIT_NPC)
        previous = false;
    if ((next || previous) && !save && !all) {
        if (mEditType == EDIT_NPC) {
            s16 count = Globs::pNghResFile->Count('User');
            u32 index = field_0x10 + 1;
            if (index > (u32)count)
                index = 1;
            UserDataSaveLoad data;
            if (GetNpcData(index, &data)) {
                field_0x10 = index;
                mLoadDelay = 3.0f;
                CopyWStringToCharStr(GetSimDescription(data)->firstName, field_0x18, sizeof(field_0x18));
                CopyWStringToCharStr(GetSimDescription(data)->lastName, field_0x38, sizeof(field_0x38));
                field_0xc = data.mRelationshipId;
                MakeDataset(data);
            } else {
                UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
            }
        } else if (mEditType == EDIT_ICON) {
            bool moved = true;
            if (next) {
                if (!IncrementIcon())
                    moved = false;
            } else if (previous) {
                if (!DecrementIcon())
                    moved = false;
            }
            if (!moved)
                UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
            mLoadDelay = 3.0f;
        }
    } else if (!IsLoadInProgress() && save) {
        if (all) {
            if (mEditType == EDIT_NPC) {
                if (SaveAllNpcs())
                    UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
                else
                    UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
            } else if (mEditType == EDIT_ICON) {
                if (SaveAllIcons())
                    UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
                else
                    UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
            }
        } else {
            if (SaveSim())
                UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
            else
                UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
        }
    } else if (!IsLoadInProgress() && part) {
        if (mEditType == EDIT_ICON) {
            if (!mTattoo) {
                int nextPart = (u8)mPart + 1;
                mPart = (Character::eBodyPart)(nextPart < 0x1a ? 0x26 : (nextPart > 0x26 ? 0x1a : nextPart));
                mPartDBIndex = CasUtils::GetBodyPartDBIndex(mPart);
                if (mPart == 0x1a)
                    mTattoo = true;
                SetBodyPartData();
            } else {
                mTattoo = false;
            }
            UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
        } else {
            UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
        }
    } else if (!IsLoadInProgress() && read) {
        if (mEditType == EDIT_ICON) {
            if (ReadIconConfig())
                UIAUDIO::Instance()->PlaySound(0xB2AD3ECD);
            else
                UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
        } else {
            UIAUDIO::Instance()->PlaySound(0xC8CEDA2F);
        }
    }
}
#endif

#ifdef NON_MATCHING
// 47 of 617 words differ, 600 align. Left: which register holds the address of the button names in
// the "No NPC loaded" lines, where the game keeps it in s0 for all three, and the order of a few
// stores after each "Loading in" and "Press" pair. Tried: the line as a macro, an inline function
// and a position function, by value and reference, counted in and after the expression, of three
// types and declared in six places; the names through an index, a pointer, a local and accessors.
// Draws the text and moves on to the next line. A macro: only with the ++ inside the expression
// does the last line's place stay a computation, as in the game.
#define DRAW_LINE(text)                                                                                 \
    _globals.mFont->Draw(erc, text, EVec2(left + 0.01f, 0.86f + line++ * 0.04f), (EFontAlignX)0,        \
                         (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true)

// The help lines in the corner of the screen, 0.04 of its height apart.
void CasNpcEditor::Draw(ERC *erc)
{
    if (!mEditType)
        return;
    f32 left = 0.43f;
    _globals.mFont->Select(erc);
    _globals.mFont->SetSize(15.0f, 1.0f, true);
    _globals.mFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));
    char text[64];
    erc->Rect(EVec2(left, 0.85f), EVec2(1.0f, 1.0f), EVec2(0.0f, 0.0f), EVec2(0.0f, 0.0f),
              EVec4(0.1f, 0.1f, 0.1f, 0.5f), 0.0f);
    u32 line = 0;
    if (!mMediator->GetEditSimDescriptionInline()) {
        Snprintf(text, sizeof(text), "No character description");
        DRAW_LINE(text);
    } else if (mEditType == EDIT_NPC) {
        if (!field_0x10) {
            Snprintf(text, sizeof(text), "No NPC loaded");
            DRAW_LINE(text);
            Snprintf(text, sizeof(text), "%s=Load Next, %s=Save", (s_buttonInfo + 0)->mName, (s_buttonInfo + 3)->mName);
            DRAW_LINE(text);
            Snprintf(text, sizeof(text), "%s: Saves All NPCs", (s_buttonInfo + 4)->mName);
            DRAW_LINE(text);
        } else {
            s16 count = Globs::pNghResFile->Count('User');
            if (IsLoadInProgress())
                SNPRINTF_FLOAT(text, sizeof(text), "Loading in %1.2f seconds:", mLoadDelay);
            else
                Snprintf(text, sizeof(text), "Press %s to save:", (s_buttonInfo + 3)->mName);
            DRAW_LINE(text);
            Snprintf(text, sizeof(text), "NPC %s %s (%d of %d)", field_0x18, field_0x38, field_0x10, count);
            DRAW_LINE(text);
            Snprintf(text, sizeof(text), "guid: %d (0x%X)", field_0xc, field_0xc);
            DRAW_LINE(text);
        }
    } else if (mEditType == EDIT_ICON) {
        if (IsLoadInProgress())
            SNPRINTF_FLOAT(text, sizeof(text), "Loading in %1.2f seconds:", mLoadDelay);
        else
            Snprintf(text, sizeof(text), "Press %s to save:", (s_buttonInfo + 3)->mName);
        DRAW_LINE(text);
        if (!mBodyPart)
            return;
        if (mTattoo && mBodyPart->GetTattooLocation() != 4) {
            CasSimDescription *description = mMediator->GetEditSimDescriptionInline();
            if (!description)
                return;
            EString name = description->GetTattooClothingSetName((Sim::eTattooLocation)mBodyPart->GetTattooLocation());
            Snprintf(text, sizeof(text), "%s [%s:%02i/%02i]", mBodyPart->GetBodyPartTypeInfo()->name, name.c_str(),
                     mTattooIndex,
                     CasUtils::GetNumTattooTextures(mMale, (Sim::eTattooLocation)mBodyPart->GetTattooLocation()) - 1);
            DRAW_LINE(text);
        } else {
            Snprintf(text, sizeof(text), "%s [%s:%02i/%02i]", mBodyPart->GetBodyPartTypeInfo()->name,
                     mBodyPart->GetClothingSetData()->name, mBodyPart->GetClothingSetIndex(),
                     mBodyPart->GetNumPossibleClothingSets() - 1);
            DRAW_LINE(text);
            Snprintf(text, sizeof(text), "[M:%02i/%02i] [T:%02i/%02i] [D:%02i/%02i]", mBodyPart->ModelIndex(),
                     mBodyPart->GetType() == 0x1c ? mBodyPart->GetNumPossibleStyles(0) - 1
                                                  : mBodyPart->GetNumPossibleModels() - 1,
                     mBodyPart->TextureIndex(), mBodyPart->GetNumPossibleTextureVariations() - 1,
                     mBodyPart->DegradationState(), mBodyPart->GetNumPossibleDegradationStates() - 1);
            DRAW_LINE(text);
        }
    }
}

#undef DRAW_LINE
#endif

inline int ConfigReader::GetNumSections()
{
    return mSections.size();
}

inline const char *ConfigReader::GetSectionName(int section)
{
    if (section >= 0 && section < (int)mSections.size())
        return mSections[section]->mName;
    return 0;
}

inline bool ConfigReader::GetStringValue(int section, const char *name, const char *&out)
{
    return GetStringValue(section, GetItemIndex(section, name), out);
}

inline bool ConfigReader::GetFloatValue(int section, const char *name, f32 &out)
{
    return GetFloatValue(section, GetItemIndex(section, name), out);
}

inline bool ConfigReader::GetIntValue(int section, const char *name, int &out)
{
    return GetIntValue(section, GetItemIndex(section, name), out);
}

inline bool ConfigReader::GetBoolValue(int section, const char *name, bool &out)
{
    return GetBoolValue(section, GetItemIndex(section, name), out);
}

// Reads where the camera stands and what is shown for each body part's icon. The section "start"
// says what is on screen first; every other section is named after a body part.
bool CasNpcEditor::ReadIconConfig()
{
    for (int i = 0; i < 13; i++) {
        mIcons[i].mCameraPos.Set(0.3f, -3.05f, 1.52f);
        mIcons[i].mCameraTarget.Set(-1.52f, 2.74f, 0.61f);
        mIcons[i].mFov = 14.0f;
        mIcons[i].mBackgroundTexture = 0;
        mIcons[i].mAnimation = 0;
        mIcons[i].mExclude = false;
    }
    if (!mInitialized) {
        mPart = (Character::eBodyPart)0x1a;
        mPartDBIndex = CasUtils::GetBodyPartDBIndex(mPart);
    }
    ConfigReader reader;
    if (!reader.Init(CAS_ICON_EDITOR_CONFIG_FILENAME, 2))
        return false;
    int sections = reader.GetNumSections();
    for (int i = 0; i < sections; i++) {
        const char *section = reader.GetSectionName(i);
        const char *value = 0;
        if (!mInitialized && strnicmp(section, "start", 100) == 0) {
            int number;
            if (reader.GetStringValue(i, "gender", value)) {
                if (strnicmp(value, "male", 10) == 0)
                    mFirstSimType = 0;
                else
                    mFirstSimType = 1;
            }
            if (reader.GetStringValue(i, "bodyPart", value)) {
                Character::eBodyPart part = CasUtils::GetBodyPartByName(value);
                int index = part - 0x1a;
                if (index >= 0 && index < 13)
                    mFirstPart = part;
            }
            if (reader.GetIntValue(i, "clothingSetIndex", number))
                mFirstClothingSet = number;
            if (reader.GetIntValue(i, "styleIndex", number))
                mFirstStyle = number;
            if (reader.GetIntValue(i, "textureIndex", number))
                mFirstTexture = number;
            if (reader.GetIntValue(i, "degradationState", number))
                mFirstDegradation = number;
            if (reader.GetIntValue(i, "iconHeight", number))
                mIconHeight = (u8)number;
            if (reader.GetIntValue(i, "iconWidth", number))
                mIconWidth = (u8)number;
            if (reader.GetIntValue(i, "iconDepth", number))
                mIconDepth = (u8)number;
            if (!reader.GetBoolValue(i, "useShadowMap", mUseShadowMap))
                mUseShadowMap = false;
        } else {
            Character::eBodyPart part = CasUtils::GetBodyPartByName(section);
            int offset = part - 0x1a;
            if (offset >= 0 && offset < 13) {
                u8 index = CasUtils::GetBodyPartDBIndex(part);
                if (index != 0x7f) {
                    f32 x, y, z;
                    if (reader.GetFloatValue(i, "px", x) && reader.GetFloatValue(i, "py", y) &&
                        reader.GetFloatValue(i, "pz", z))
                        mIcons[index].mCameraPos.Set(x, y, z);
                    if (reader.GetFloatValue(i, "tx", x) && reader.GetFloatValue(i, "ty", y) &&
                        reader.GetFloatValue(i, "tz", z))
                        mIcons[index].mCameraTarget.Set(x, y, z);
                    if (reader.GetFloatValue(i, "fov", x))
                        mIcons[index].mFov = x;
                    if (reader.GetStringValue(i, "BackgroundTexture", value))
                        mIcons[index].mBackgroundTexture = EResourceManager::CalcId(value, true);
                    if (reader.GetStringValue(i, "Animation", value))
                        mIcons[index].mAnimation = EResourceManager::CalcId(value, true);
                    bool flag = false;
                    if (reader.GetBoolValue(i, "Exclude", flag))
                        mIcons[index].mExclude = flag;
                    // BUG: the test is the wrong way round, so the setting is only stored when
                    // it is missing or can't be read.
                    if (!reader.GetBoolValue(i, "IncludeTattooPass", flag))
                        mIcons[index].mIncludeTattooPass = flag;
                }
            }
        }
    }
    return true;
}
