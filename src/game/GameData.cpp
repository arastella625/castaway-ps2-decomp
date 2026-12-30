#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EShaderManager.h"
#include "game/EMemoryMeterWin.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "engine/utility/EVibrate.h"
#include "engine/core/EAudio.h"
#include "game/AptViewer.h"
#include "game/ESimsApp.h"
#include "game/UIDB.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/EGameState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/INGTarget.h"
#include "weather/WeatherManager.h"

// Wii's body without the Nintendo licence line it draws below.
void GameData::CopyrightDraw(ERC *erc)
{
    if (mCopyrightAlpha > 0.0f) {
        ERFont *font = _globals.mFont;
        if (font) {
            font->SetColor(_WHITE);
            font->SetSize(12.0f, 1.0f, true);
            font->Select(erc);
            font->DrawDs(erc, _globals.GetNewUIString("copyright_string", 0), EVec2(0.5f, 0.875f),
                         (EFontAlignX)2, (EFontAlignY)0, 0, 1.0f, mCopyrightAlpha, true);
        }
    }
}

// The shader id of the Sims 2 logo for each language. The cases are in the Wii's order, which
// sets the order of the return blocks.
u32 GameData::GetLocalizedSims2Logo() const
{
    switch (_quickdataman.GetCurrentLanguage()) {
    case 6:
        return 0x898E3E18;
    case 2:
        return 0xAFFB5C43;
    case 3:
        return 0x28693725;
    case 5:
        return 0x804D9B43;
    case 10:
        return 0x911F4E51;
    case 9:
        return 0xDD57E420;
    case 15:
        return 0x31E05739;
    case 8:
        return 0xC861C99D;
    case 13:
        return 0xCBEF6A5A;
    case 4:
        return 0xF59078E1;
    case 0:
    case 20:
    default:
        return 0xA5C4DE6B;
    }
}

u32 GameData::GetLocalizedEAMovie() const
{
    switch (_quickdataman.GetCurrentLanguage()) {
    case 2:
        return 0x6FE48C50;
    case 3:
        return 0xBF28C91E;
    case 4:
        return 0x011F35AA;
    case 5:
        return 0xB65F0B68;
    case 6:
        return 0xC3B67B71;
    case 10:
        return 0xE58145BC;
    case 7:
        return 0xD96CAF0C;
    case 8:
        return 0x283B9ECB;
    case 9:
        return 0xC43B6A81;
    case 13:
        return 0xBF28C91E;
    case 15:
        return 0xBF28C91E;
    case 20:
        return 0xBF28C91E;
    case 0:
    default:
        if (_iVideoMode == 1)
            return 0xBF28C91E;
        return 0xD5AEC993;
    }
}

// Wii: the two set the same colour on both platforms.
void GameData::SetBlackGraphicsBackgroundColor() const
{
    _pGfx->SetBackgroundColor(EVec3(0.0f), 0xFF, true);
}

void GameData::SetUglyGraphicsBackgroundColor() const
{
    _pGfx->SetBackgroundColor(EVec3(0.0f), 0xFF, true);
}

void GameData::GamePlayShutdown() const
{
    _globals.mHouse = 0;
    GetNeighborhood()->Unload();
}

void GameData::GamePlayReset()
{
    mAuthorMode = 0;
    mBuildBuyMode = 0;
    field_0x74 = 0;
    _gd.field_0x94 = 0;
    mPlayer.Reset(0);
    GetMemoryMeterWin(this)->Init();
}

// A new game: the default neighbourhood, with plans, lots, goals and weather started over. It
// is saved to the cache at once.
void GameData::LoadDefaultNeighborhood() const
{
    Globs::pNghResFile->CopyDefaultNghToCache(_app.GetNghName());
    GetNeighborhood()->Load(Globs::pNghResFile);
    _gd.LoadPlayerFamilyThumbnails(true);
    PlanManager::GetInstance()->Reset();
    LotManager::InstanceOutOfLine()->Reset();
    GetNeighborhood()->GetGoalAndUnlockData()->ClearGoalsAndUnlocks();
    GetNeighborhood()->mVars[1] = 0;
    GetNeighborhood()->mVars[2] = 0;
    GetWeatherManager()->Reset();
    GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
}

void GameData::LoadSavedNeighborhood() const
{
    GetNeighborhood()->Load(Globs::pNghResFile);
    _gd.LoadPlayerFamilyThumbnails(false);
    GetNeighborhood()->mVars[1] = 0;
}

// The pictures of the Sims in the families that can be changed. With `load` the ones of the
// game's own Sims come from the RelationshipTable; GetThumbnail makes the others.
void GameData::LoadPlayerFamilyThumbnails(bool load)
{
    for (Neighbor **it = GetNeighborhood()->mNeighbors.begin();
         it != GetNeighborhood()->mNeighbors.end(); ++it) {
        if (*it && (*it)->GetSelector()) {
            Family *family = (*it)->GetFamily();
            if (family && family->GetNumber() > 0
                && family->GetNumber() <= NghResFile::GetNumModifiableFamilies()) {
                ERShader *thumbnail = 0;
                if (load) {
                    const RelationshipTable *row = _globals.GetRelationshipTableRow((*it)->GetSelector()->GetGUID());
                    if (row && row->mShaderId) {
                        thumbnail = (ERShader *)_shaderman.AddRef(row->mShaderId, 0, 0);
                        if (thumbnail)
                            (*it)->GetSelector()->SetThumbnail(thumbnail);
                        RESOURCE_DELREF(thumbnail);
                    }
                }
                (*it)->GetSelector()->GetThumbnail(&thumbnail);
                RESOURCE_DELREF(thumbnail);
            }
        }
    }
}

void GameData::UnloadPlayerFamilyThumbnails()
{
    for (Neighbor **it = GetNeighborhood()->mNeighbors.begin();
         it != GetNeighborhood()->mNeighbors.end(); ++it) {
        if (*it && (*it)->GetSelector()) {
            Family *family = (*it)->GetFamily();
            if (family && family->GetNumber() > 0
                && family->GetNumber() <= NghResFile::GetNumModifiableFamilies())
                (*it)->GetSelector()->DestroyThumbnail();
        }
    }
}

// A negative id takes a member of the family being made, family 1 when there is none.
void GameData::ReplaceSimData(int id, bool, int slot, int member)
{
    Neighbor *neighbor;
    if (id < 0) {
        int number = _globals.field_0x470;
        if (number == 0)
            number = 1;
        Family *family = GetNeighborhood()->GetFamily(number);
        int guid = family->GetIndexedMember(member)->GetGUID();
        neighbor = GetNeighborhood()->FindNeighborByGUID(guid);
    } else
        neighbor = GetNeighborhood()->FindNeighborByID(id);
    neighbor->LoadFromCharacter(mCustomChars[slot]);
}

// Simulator global 3 is the selected Sim.
void GameData::SetInitialSimSelectionFromSimulator()
{
    cXObject *object = GetObjectModule()->GetObjectFromID(GetSimulator()->mGlobals[3]);
    if (object && object->IsPerson())
        mInitialSimSelection = object->GetPerson()->GetNeighborID();
}

// 0 for an empty slot, 1 when no slot has a Sim.
// Puts a Create-a-Sim description on a neighbour's selector: copied into the one it has, or a
// new copy if it has none. Only a copy into an existing one sets the neighbour's Sim type.
int GameData::SaveSimDescriptionToNeighbor(Neighbor *neighbor, CasSimDescription &description)
{
    int copied = 1;
    ObjSelector *selector = neighbor->GetSelector();
    if (!selector)
        return 0;
    CasSimDescription *existing = (CasSimDescription *)selector->mSimDescription;
    if (existing) {
        existing->CopyFrom(description);
    } else {
        selector->SetSimDescription(new CasSimDescription(description));
        copied = 0;
    }
    if (existing)
        neighbor->SetSimType((PersistentData::tSimType)existing->GetSimType());
    return copied;
}

int GameData::SaveCreateAFamily(bool newGame, int slot)
{
    if (newGame && slot < (int)NghResFile::GetNumSimsPerFamily()
        && !mCustomChars[slot].IsSimInSlot())
        return 0;
    bool found = false;
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mCustomChars[i].IsSimInSlot()) {
            found = true;
            break;
        }
    }
    if (found) {
        if (newGame)
            return StoreCreateAFamilyDataNewGame(slot);
        return StoreCreateAFamilyDataExistingGame();
    }
    return 1;
}

void GameData::SetFlag(int bit)
{
    mFlags |= 1 << bit;
}

void GameData::ClearFlag(int bit)
{
    mFlags &= ~(1 << bit);
}

void GameData::GotoLiveMode() const
{
    _gd.mDrawGameStates = 0;
    g_pGameStateMan->SetState(EGameStateId(1));
}

void GameData::UseConfigOptions() const
{
    _globals.UseOptionsScreenAdjustXY();
}

void GameData::StageEnd(const char *, const char *next, bool a) const
{
    if (a) {
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        LoadingScreenStateMachine::LoadFinishing();
    }
    StageOutputActualTimes(next);
}

// Mode 0xB opens the inventory of another lot; 0xC and 0xD the food screen, cooking and eating
// by ING_Mode. The rest only set the variables.
int GameData::GotoXamMode(int mode, int lot, int level) const
{
    if (mode < 0 || mode >= 0xe)
        return 0;
    if (mode == 0xb) {
        UIDB::UIDBSetInt("INV_Mode", 1);
        UIDB::UIDBSetInt("INV_LotNumber", lot);
    } else
        UIDB::UIDBSetInt("INV_Mode", 0);
    int food = 0;
    if (mode == 0xc)
        food = 1;
    else if (mode == 0xd)
        food = 2;
    UIDB::UIDBSetInt("ING_Mode", food);
    UIDB::UIDBSetInt("ING_FoodID", lot);
    switch (mode) {
    case 0xc:
    case 0xd:
        INGTarget::SetRefrigeratorLevelOutOfLine(level);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1b);
        break;
    }
    return 1;
}

int GameData::CustomUiMode(int mode) const
{
    switch (mode) {
    case 2:
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xb);
        break;
    case 5:
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xc);
        break;
    case 3:
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x19);
        break;
    }
    return 1;
}

int GameData::SetBuildBuyPlayer(int player)
{
    int old = mBuildBuyPlayer;
    switch (player) {
    case -1:
    case 0:
    case 1:
        mBuildBuyPlayer = player;
        break;
    default:
        mBuildBuyPlayer = -1;
        break;
    }
    return old;
}

// One font for every language here; a resource id.
u32 EGlobal::GetGameFontID() const
{
    return 0x67F664FB;
}

// Every debug line's text is dropped.
void SetUIStatusText(const char *format, ...)
{
}

// Whether any bit is set.
bool GameData::HasFlags() const
{
    return mFlags != 0;
}

void GameData::PlayerEnterHouse()
{
    GameData &gd = _gd;
    int lot = 0;
    _globals.mHouse = 0;
    Family *family = GetNeighborhood()->GetFamily(gd.GetSelectedFamily());
    if (family) {
        if (_globals.mTransitionType == 5)
            lot = _app.GetStartLot();
        else
            lot = family->GetHouseNumber();
    }
    if (lot < 1 || lot > (int)NghResFile::GetNumHouses())
        lot = 1;
    _globals.mTransitionLot = lot;
    GetNeighborhood()->SetNeighborhoodVar(7, lot);

    int id = 0;
    if (_globals.mTransitionType == 4) {
        id = (s16)_globals.GetTransitioningNeighborID();
    } else {
        Player *player = _gd.GetPlayer();
        if (player) {
            Neighbor *neighbor = player->GetPrimaryNeighbor();
            if (neighbor)
                id = neighbor->GetID();
        }
    }
    _gd.SetInitialSimSelection(id);
    _globals.field_0x494 = 1;
}

// Copies a neighbor into a Create-a-Family slot: the family's member number `slot` when there
// is no neighbor id.
void GameData::PrepareSimData(int neighborId, int slot)
{
    Neighbor *neighbor;
    if (neighborId < 0) {
        int number = _globals.field_0x470;
        if (number == 0)
            number = 1;
        FamilyMember *member = GetNeighborhood()->GetFamily(number)->GetIndexedMember(slot);
        neighbor = GetNeighborhood()->FindNeighborByGUID(member->GetGUID());
    } else {
        neighbor = GetNeighborhood()->FindNeighborByID(neighborId);
    }
    if (neighbor) {
        mCustomChars[slot].field_0x24[1] = neighbor->GetID();
        ENeighborhoodCustomChar *character = &mCustomChars[slot];
        if (neighbor->GetSelector()) {
            CasSimDescription *description = (CasSimDescription *)neighbor->GetSelector()->mSimDescription;
            if (description) {
                character->GetCustomSimDescription()->ClearSim(description->GetFlag(0), false, true);
            }
        }
        neighbor->SaveToCharacter(mCustomChars[slot]);
    }
}

// Returns whether the frame may go on: it stops while the player's controller is missing.
bool GameData::SystemPreUpdate()
{
    if (_globals.mVibrate) {
        _globals.mVibrate->IsControllerReady(0);
        _globals.mVibrate->IsControllerReady(1);
    }
    field_0x34 = 0;
    bool ready;
    if (_pCtrlMan->GetPlayerMapped())
        ready = (_pCtrlMan->GetController(0)->GetStatus() & 5) == 5;
    else
        ready = true;
    if (mControllerMissing && ready) {
        if (_globals.mVibrate) {
            _globals.mVibrate->Disable();
            _globals.mVibrate->Enable();
        }
        _gpAptViewer->mAllowControllerReading = 1;
    }
    mControllerMissing = !ready;
    if (ready || HasFlags())
        return true;
    _gpAptViewer->mAllowControllerReading = 0;
    return false;
}

// Name ours: a line of text over the default shader.
void DrawControllerMessage(ERC *erc, const u16 *text); // 0x328110

// Draws the "controller missing" screen in place of the game, with its sound paused. Returns
// whether the game is to draw.
bool GameData::SystemPreDraw(ERC *erc)
{
    bool ready;
    if (_pCtrlMan->GetPlayerMapped())
        ready = (_pCtrlMan->GetController(0)->GetStatus() & 5) == 5;
    else
        ready = true;
    if (ready || HasFlags()) {
        if (field_0x34) {
            _app.mWindow->Select(erc);
            ERShader *shader = *(ERShader **)_globals.field_0x1b4;
            if (shader) {
                shader->Select(erc, 0);
                erc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f), 0.0f);
                _pGfx->Flush();
                return false;
            }
        }
        if (!_gd.mDrawTopmost) {
            if (Globs::pSound)
                Globs::pSound->ResumeSounds();
            if (_pActualAudio)
                _pActualAudio->ResumeMusic();
        }
        return true;
    }
    if (_app.ESimsApp::IsMoviePlaying())
        return false;
    if (_globals.mVibrate)
        _globals.mVibrate->StopAllVibration();
    _app.mWindow->Select(erc);
    DrawControllerMessage(erc, _globals.GetNewUIString("ctrl_0_pulled_ps2", 0));
    if (_gd.mDrawTopmost) {
        if (Globs::pSound)
            Globs::pSound->PauseSounds();
        if (_pActualAudio)
            _pActualAudio->PauseMusic();
    }
    return false;
}

// The display_text_boundaries setting: the edges of the screen that text must keep out of, in
// red.
void GameData::SystemPostDraw(ERC *erc) const
{
    if (_globals.mDisplayTextBoundaries && _globals.mDefaultShader) {
        _globals.mDefaultShader->Select(erc, 0);
        erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, UIObjectBase::SAFE_TOP), EVec2(0.0f, 1.0f),
                  EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
        erc->Rect(EVec2(0.0f, UIObjectBase::SAFE_BOTTOM), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f),
                  EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
        erc->Rect(EVec2(0.0f, UIObjectBase::SAFE_TOP), EVec2(UIObjectBase::SAFE_LEFT, UIObjectBase::SAFE_BOTTOM),
                  EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
        erc->Rect(EVec2(UIObjectBase::SAFE_RIGHT, UIObjectBase::SAFE_TOP), EVec2(1.0f, UIObjectBase::SAFE_BOTTOM),
                  EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
    }
}

// Fills the Create-a-Family slots from a family that exists.
void GameData::PrepCreateAFamilyData(int number)
{
    mFamilyNumber = number;
    if (number <= 0)
        return;
    Family *family = GetNeighborhood()->GetFamily(number);
    if (!family)
        return;
    // The family's name is kept after the sixth slot.
    StringBuffer2 *name = *(StringBuffer2 **)&mCustomChars[6];
    if (name)
        family->GetName(name);
    int i;
    for (i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++) {
        mCustomChars[i].mInSlot = 0;
        mCustomChars[i].field_0x24[0] = 0;
        mCustomChars[i].field_0x24[1] = 0;
        CasSimDescription *description = mCustomChars[i].GetCustomSimDescription();
        description->ClearSim(description->GetFlag(0), false, true);
    }
    int members = family->CountMembers();
    for (i = 0; i < members; i++) {
        ENeighborhoodCustomChar *character = &mCustomChars[i];
        character->SetSimInSlot(true);
        character->field_0x24[0] = family->GetIndexedMember(i)->mGUID;
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(family->GetIndexedMember(i)->mGUID);
        character->field_0x24[1] = neighbor->GetID();
        ObjSelector *selector = GetNeighborhood()->GetNeighborSelector(neighbor->GetID());
        CasSimDescription *description = character->GetCustomSimDescription();
        if (selector->mSimDescription)
            description->CopyFrom(*selector->mSimDescription);
        character->CopyFromNeighborData(neighbor, 0, 2);
        character->CopyFromNeighborData(neighbor, 4, 6);
        character->CopyFromNeighborData(neighbor, 8, 0x11);
        character->CopyFromNeighborData(neighbor, 0x20, 0x23);
        character->CopyFromNeighborData(neighbor, 0x30, 0x30);
        BString2 first(selector->GetUserName(), 0, (u32)-1);
        ewcsncpy(description->firstName, first.c_str(), 0x20);
        description->firstName[0x1f] = 0;
        BString2 last(selector->GetUserLastName(), 0, (u32)-1);
        ewcsncpy(description->lastName, last.c_str(), 0x20);
        description->lastName[0x1f] = 0;
    }
}
