#include "game/ui/targets/cas/CASGridTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/cas/CasMediator.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/UIDB.h"
#include "base/core/ewcs.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/cas/CasUtils.h"
#include "common/EGlobal.h"
#include "engine/manager/EShaderManager.h"
#include "engine/manager/ETextureManager.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ERTexture.h"
#include "engine/manager/EControllerManager.h"
#include "game/level/EResource.h"
#include "game/cas/ReleaseMacros.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// "CGR_Hi" moves the highlight. "CGR_ShadToItem" is "cell,item": the cell shows the item's
// texture, the empty shader when it has none, or the last selection shader for item -1.
void CASGridTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("CGR_Hi", name) == 0) {
        mHighlighted = AtoI(value);
    } else if (strcmp("CGR_ScrollCB", name) == 0) {
    } else if (strcmp("CGR_ShadMax", name) == 0) {
    } else if (strcmp("CGR_ShadToItem", name) == 0) {
        int cell = -1;
        int item = -1;
        if (Sscanf(value, "%d,%d", &cell, &item) == 2 && cell >= 0) {
            if (item == -1) {
                Install2DObject(GridGadgetShaderTable[cell], (ERShader *)mLastSelectionShader, 0);
            } else if (mIndexes[item].iconTextureID != 0) {
                ERTexture *texture = (ERTexture *)_textureman.AddRef(mIndexes[item].iconTextureID, 0, 0);
                if (texture) {
                    ((ERShader *)mSelectionShaders[cell])->SwapTexture(texture, 0);
                    Install2DObject(GridGadgetShaderTable[cell], (ERShader *)mSelectionShaders[cell], 0);
                } else {
                    Install2DObject(GridGadgetShaderTable[cell], 0xd2205195, 0);
                }
            } else {
                Install2DObject(GridGadgetShaderTable[cell], 0xd2205195, 0);
            }
        }
    }
}

// The buffer has three bytes per grid item, at least three. "CGR_showKissCode", "CGR_NewInv"
// and "CGR_UnavInv" are recognised and answered with an empty string.
int CASGridTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc((mTotalItems > 0 ? mTotalItems : 1) * 3);
    result[0] = 0;
    if (strcmp("CGR_firstSelect", name) == 0) {
        Sprintf(result, "%d", ConvertCurUIFocusToCharDescriptionField(mMediator->GetEditSimDescription()));
    } else if (strcmp("CGR_showKissCode", name) == 0) {
    } else if (strcmp("CGR_TotInv", name) == 0) {
        Sprintf(result, "%d", mTotalItems);
    } else if (strcmp("CGR_NewInv", name) == 0) {
    } else if (strcmp("CGR_UnavInv", name) == 0) {
    }
    strlen(result);
    return (int)result;
}

int CASGridTarget::GetLocalizable(const char *name)
{
    return 0;
}

// Empty on PS2: the Wii tracks the pointer over the grid here.
void CASGridTarget::Update()
{
}

void CASGridTarget::Initialize()
{
    if (!mMediator || !mMediator->mNavTarget)
        return;
    mFilter = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())
                  ->AddFilter(0, "Cas_Grid_Filter", 100);
    CASTargetTSC6 *nav = mMediator->mNavTarget;
    mFocus = nav->GetCurrentUIFocus();
    mFemale = UIDB::UIDBGetInt("CAS_gender") == 1;
    mTotalItems = 0;
    if (!nav->GetCASTarget())
        return;
    CasSimDescription *sim = mMediator->GetEditSimDescription();
    if (!sim) {
        mTotalItems = 0;
        return;
    }
    Sim::eTattooLocation location;
    Character::eBodyPart part;
    if (ConvertUiFocusToBodyTextureType(mFocus, location))
        mTotalItems = sim->GetValidTattooIndexes(location, mIndexes);
    else if (ConvertUiFocusToBodyPart(mFocus, part))
        mTotalItems = sim->GetValidClothingSetIndexes(part, mIndexes);
}

// GetCurrentUIFocusBodyPart contains the same body.
inline bool CASGridTarget::ConvertUiFocusToBodyPartInline(u32 focus, Character::eBodyPart &part)
{
    switch (focus) {
    case 0xc:
    case 0x1d:
        part = (Character::eBodyPart)0x1c;
        break;
    case 0x20:
        part = (Character::eBodyPart)0x1b;
        break;
    case 0x1e:
        part = (Character::eBodyPart)0x21;
        break;
    case 0x1f:
        part = (Character::eBodyPart)0x1d;
        break;
    case 0x23:
        part = (Character::eBodyPart)0x1e;
        break;
    case 0x25:
        part = (Character::eBodyPart)0x1f;
        break;
    case 0x26:
        part = (Character::eBodyPart)0x20;
        break;
    case 0x28:
        part = (Character::eBodyPart)0x23;
        break;
    case 0x29:
        part = (Character::eBodyPart)0x24;
        break;
    case 0x2a:
        part = (Character::eBodyPart)0x22;
        break;
    default:
        return false;
    }
    return true;
}

bool CASGridTarget::ConvertUiFocusToBodyPart(u32 focus, Character::eBodyPart &part)
{
    return ConvertUiFocusToBodyPartInline(focus, part);
}

inline bool CASGridTarget::ConvertUiFocusToBodyTextureTypeInline(u32 focus, Sim::eTattooLocation &location)
{
    switch (focus) {
    case 0x21:
        location = (Sim::eTattooLocation)3;
        return true;
    }
    return false;
}

bool CASGridTarget::ConvertUiFocusToBodyTextureType(u32 focus, Sim::eTattooLocation &location)
{
    switch (focus) {
    case 0x21:
        location = (Sim::eTattooLocation)3;
        return true;
    }
    return false;
}

inline bool CASGridTarget::IsCharacterMale()
{
    if (mMediator)
        return mMediator->GetEditSimDescription()->GetFlag(0);
    return false;
}

// The grid's title names the body part the grid edits (CAS focus 12 to 42), with its icon;
// "CGR_kissingCode" and "CGR_itemTag" are compared and left empty.
void CASGridTarget::SubGetLocalizable(const char *name, u16 *text, int length)
{
    if (strcmp("CMU_title", name) == 0) {
        switch (mFocus) {
        case 12:
        case 29:
            ewcscpy(text, _globals.GetNewUIString("cas_head_hair", 0));
            Install2DObject("CMU_titleIcon", 0xAA628CAD, 0);
            break;
        case 33:
            if (!CasUtils::UseArchetype() || IsCharacterMale()) {
                ewcscpy(text, _globals.GetNewUIString("cas_body_male_facial_tattoos", 0));
                Install2DObject("CMU_titleIcon", 0xC881326E, 0);
            } else {
                ewcscpy(text, _globals.GetNewUIString("cas_body_makeup", 0));
                Install2DObject("CMU_titleIcon", 0xF174A11A, 0);
            }
            break;
        case 32:
            if (IsCharacterMale()) {
                ewcscpy(text, _globals.GetNewUIString("cas_body_moustache", 0));
                Install2DObject("CMU_titleIcon", 0x5E4C57AB, 0);
            }
            break;
        case 30:
            ewcscpy(text, _globals.GetNewUIString("cas_body_hat", 0));
            Install2DObject("CMU_titleIcon", 0x2209D027, 0);
            break;
        case 31:
            ewcscpy(text, _globals.GetNewUIString("cas_body_glasses", 0));
            Install2DObject("CMU_titleIcon", 0xC9E7A4CC, 0);
            break;
        case 35:
            ewcscpy(text, _globals.GetNewUIString("cas_tops_under", 0));
            Install2DObject("CMU_titleIcon", 0xF35C8D23, 0);
            break;
        case 37:
            if (IsCharacterMale())
                ewcscpy(text, _globals.GetNewUIString("cas_body_pants", 0));
            else
                ewcscpy(text, _globals.GetNewUIString("cas_body_pants_skirts", 0));
            Install2DObject("CMU_titleIcon", 0xF1397628, 0);
            break;
        case 38:
            ewcscpy(text, _globals.GetNewUIString("cas_body_shoes", 0));
            Install2DObject("CMU_titleIcon", 0xE39B4327, 0);
            break;
        case 40:
            ewcscpy(text, _globals.GetNewUIString("cas_acc_arm", 0));
            Install2DObject("CMU_titleIcon", 0x11769DAE, 0);
            break;
        case 41:
            ewcscpy(text, _globals.GetNewUIString("cas_acc_waist", 0));
            Install2DObject("CMU_titleIcon", 0x84CD099E, 0);
            break;
        case 42:
            ewcscpy(text, _globals.GetNewUIString("cas_body_jewelry", 0));
            Install2DObject("CMU_titleIcon", 0xAC09B4A8, 0);
            break;
        }
    } else if (strcmp("CGR_kissingCode", name) == 0) {
    } else if (strcmp("CGR_itemTag", name) == 0) {
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
}

bool CASGridTarget::ConvertCurUIFocusToChangeEvent(int &change)
{
    bool converted = true;
    switch (mFocus) {
    case 12:
    case 29:
        change = 13;
        break;
    case 33:
        change = 26;
        break;
    case 32:
        {
            bool male = false;
            if (mMediator)
                male = mMediator->GetEditSimDescription()->GetFlag(0);
            if (male)
                change = 19;
            else
                converted = false;
            break;
        }
    case 30:
        change = 27;
        break;
    case 31:
        change = 30;
        break;
    case 35:
        change = 0;
        break;
    case 37:
        change = 6;
        break;
    case 38:
        change = 10;
        break;
    case 40:
        change = 32;
        break;
    case 41:
        change = 37;
        break;
    case 42:
        change = 35;
        break;
    default:
        converted = false;
        break;
    }
    return converted;
}

Character::eBodyPart CASGridTarget::GetCurrentUIFocusBodyPart()
{
    Character::eBodyPart part = (Character::eBodyPart)0x28;
    ConvertUiFocusToBodyPartInline(mFocus, part);
    return part;
}

// The highlighted button's current choice: a clothing set's place in the grid, or a tattoo.
int CASGridTarget::ConvertCurUIFocusToCharDescriptionField(CasSimDescription *sim)
{
    Character::eBodyPart part;
    Sim::eTattooLocation location;
    int field;
    if (ConvertUiFocusToBodyPartInline(mFocus, part))
        field = sim->GetClothingSetUIIndex(part);
    else if (ConvertUiFocusToBodyTextureTypeInline(mFocus, location))
        field = sim->GetTattooIndex(location);
    else
        field = 0;
    return field;
}

void CASGridTarget::CreateSelectionShaders()
{
    mSelectionShaders[0] = _shaderman.AddRef(0xCECE5AF2, 0, 0);
    mSelectionShaders[1] = _shaderman.AddRef(0xB9C96A64, 0, 0);
    mSelectionShaders[2] = _shaderman.AddRef(0x20C03BDE, 0, 0);
    mSelectionShaders[3] = _shaderman.AddRef(0x57C70B48, 0, 0);
    mSelectionShaders[4] = _shaderman.AddRef(0xC9A39EEB, 0, 0);
    mSelectionShaders[5] = _shaderman.AddRef(0xBEA4AE7D, 0, 0);
    mSelectionShaders[6] = _shaderman.AddRef(0x27ADFFC7, 0, 0);
    mSelectionShaders[7] = _shaderman.AddRef(0x50AACF51, 0, 0);
    mSelectionShaders[8] = _shaderman.AddRef(0xC015D2C0, 0, 0);
    mSelectionShaders[9] = _shaderman.AddRef(0xB712E256, 0, 0);
    mSelectionShaders[10] = _shaderman.AddRef(0xD7D56BB3, 0, 0);
    mSelectionShaders[11] = _shaderman.AddRef(0xA0D25B25, 0, 0);
    mSelectionShaders[12] = _shaderman.AddRef(0x39DB0A9F, 0, 0);
    mSelectionShaders[13] = _shaderman.AddRef(0x4EDC3A09, 0, 0);
    mSelectionShaders[14] = _shaderman.AddRef(0xD0B8AFAA, 0, 0);
    mSelectionShaders[15] = _shaderman.AddRef(0xA7BF9F3C, 0, 0);
    mLastSelectionShader = _shaderman.AddRef(0x2DF01676, 0, 0);
}

// ~CasListener's body is in its own file; this destructor contains it.
inline CasListener::~CasListener()
{
}

// Leaves the mediator, unloads the grid's screen (0x1d), drops its controller filter and lets
// the selection shaders go.
CASGridTarget::~CASGridTarget()
{
    mMediator->RemoveListener(this);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x1d);
    _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->RemoveFilter(mFilter);
    for (int i = 0; i < 16; i++)
        RELEASE_RESOURCE(mSelectionShaders[i]);
    RELEASE_RESOURCE(mLastSelectionShader);
    UIObjectBaseClean();
}

CASGridTarget::CASGridTarget(CasMediator &mediator)
    : mHighlighted(0), field_0x94(0), mTotalItems(0), mFocus(0), mFilter(0), mLastSelectionShader(0),
      mIndexes(static_cast<const eastl::allocator &>(eastl::allocator())), mFemale(false)
{
    UI_OBJECT_FUNCTORS(CASGridTarget);
    mBankName = "CASGridTarget";
    UIObjectBaseInit();
    memset(mSelectionShaders, 0, sizeof(mSelectionShaders));
    InstallGetVariableCommand("CGR_firstSelect");
    InstallGetVariableCommand("CGR_showKissCode");
    InstallGetVariableCommand("CGR_TotInv");
    InstallGetVariableCommand("CGR_NewInv");
    InstallGetVariableCommand("CGR_UnavInv");
    InstallSetVariableCommand("CGR_Hi");
    InstallSetVariableCommand("CGR_ScrollCB");
    InstallSetVariableCommand("CGR_ShadMax");
    InstallSetVariableCommand("CGR_ShadToItem");
    InstallGetLocalizableCommand("CGR_kissingCode");
    InstallGetLocalizableCommand("CGR_itemTag");
    CreateSelectionShaders();
    Install2DObject("CGR_item00", 0x9F93FF74, 0);
    Install2DObject("CGR_item01", 0x9F93FF74, 0);
    Install2DObject("CGR_item02", 0x9F93FF74, 0);
    Install2DObject("CGR_item03", 0x9F93FF74, 0);
    Install2DObject("CGR_item04", 0x9F93FF74, 0);
    Install2DObject("CGR_item05", 0x9F93FF74, 0);
    Install2DObject("CGR_item06", 0x9F93FF74, 0);
    Install2DObject("CGR_item07", 0x9F93FF74, 0);
    Install2DObject("CGR_item08", 0x9F93FF74, 0);
    Install2DObject("CGR_item09", 0x9F93FF74, 0);
    Install2DObject("CGR_item10", 0x9F93FF74, 0);
    Install2DObject("CGR_item11", 0x9F93FF74, 0);
    Install2DObject("CGR_item12", 0x9F93FF74, 0);
    Install2DObject("CGR_item13", 0x9F93FF74, 0);
    Install2DObject("CGR_item14", 0x9F93FF74, 0);
    Install2DObject("CGR_item15", 0x9F93FF74, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x1d);
    mediator.AddListener(this);
    Initialize();
}
