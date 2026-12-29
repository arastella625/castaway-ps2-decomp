#include "game/ui/targets/tsc6/LSMTarget.h"
#include "engine/graphics/ERShader.h"
#include "game/AptParagraph.h"
#include "game/ESimsApp.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/UIDB.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Interaction.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/utility/Random.h"
#include "game/statemachine/StateMachineFlow.h"
#include "common/StringFunctions.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// The game's copy is CELTarget's and TIRTarget's (0x4D4990); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

static inline bool IsValidLotInline(int lot)
{
    if (lot >= 0 && lot < 27)
        return true;
    return false;
}

// LSM_exists tells the movie the target is loaded, with a sound.
int LSMTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("LSM_exists", name)) {
        UIAUDIO::Instance()->PlaySound(0xFEF93D04);
        strcpy(value, sLoaded);
    }
    strlen(value);
    return (int)value;
}

// The name of the lot under the cursor and the travel time to it.
// Puts the cursor back in the middle of the screen and frees the lot data.
LSMTarget::~LSMTarget()
{
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "NGHTarget::~NGHTarget");
    CURTarget::Instance()->SetPosition(0x140, 0xe0);
    for (int i = 0; i < 27; i++)
        delete mLotData[i];
    _globals.mAptViewer->PopAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4f);
    UIObjectBaseClean();
}

int LSMTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("LSM_island_name", name)) {
        if (IsValidLot(mLot))
            ewcscpy(text, GetLotName(mLot));
    } else if (UIObjectBase::varcmp("LSM_travel_time", name)) {
        if (IsValidLot(mLot)) {
            BString2 message;
            MakeTravelTimeMsg(message);
            ewcscpy(text, message.c_str());
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// The middle of the 640 x 448 stage, and the cursor shown in its normal state.
void LSMTarget::ResetCursor()
{
    SetCursor(0x140, 0xe0);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "LSMTarget::ResetCursor");
    CURTarget::Instance()->SetCursorState(0);
}

void LSMTarget::SetCursor(u32 x, u32 y)
{
    mTracker.SetCursor(x, y);
    mTracker.Reset();
    mCursor = EVec2((f32)x, (f32)y);
}

// The first visible lot, not in state 6, whose rectangle less a 10-pixel margin holds the
// cursor, or -1.
int LSMTarget::GetLotAtCursor(EVec2 &cursor)
{
    int found = -1;
    int i = 0;
    do {
        if (mLotData[i]->mVisible && mLotData[i]->mState != 6) {
            int x = (int)cursor.x - mMapX;
            int y = (int)cursor.y - mMapY;
            if (x >= m_LotRectTable[i].mLeft + 10 && x <= m_LotRectTable[i].mRight - 10
                && y >= m_LotRectTable[i].mTop + 10 && y <= m_LotRectTable[i].mBottom - 10)
                found = i;
        }
        i++;
    } while (i < 27 && found == -1);
    return found;
}

// Lots count from 0, houses from 1.
const u16 *LSMTarget::GetLotName(int lot)
{
    const char *house = GetHouseNameText(lot + 1);
    ELocString name = _globals.HouseNameText(house);
    return name;
}

int LSMTarget::IsValidLot(int lot)
{
    return lot >= 0 && lot < 27;
}

inline int LSMTarget::DoesIslandHaveVisibleLotInline(int island)
{
    int first = 0;
    int last;
    switch (island) {
    case 0:
        last = 5;
        break;
    case 1:
        first = 6;
        last = 15;
        break;
    case 2:
        first = 16;
        last = 26;
        break;
    default:
        return 0;
    }
    int found = 0;
    for (int i = first; i <= last && !found; i++) {
        if (mLotData[i]->mVisible)
            found = 1;
    }
    return found;
}

int LSMTarget::DoesIslandHaveVisibleLot(int island)
{
    return DoesIslandHaveVisibleLotInline(island);
}

int LSMTarget::GetIslandFromLot(int lot)
{
    if (lot > 5)
        return lot >= 16 ? 2 : 1;
    return 0;
}

void LSMTarget::GetLotCenterPoint(int lot, int &x, int &y)
{
    x = (m_LotRectTable[lot].mLeft + m_LotRectTable[lot].mRight) / 2;
    y = (m_LotRectTable[lot].mTop + m_LotRectTable[lot].mBottom) / 2;
}

// Shows the visible lots, and the icon of each whose kind is set.
void LSMTarget::UpdateAllLotVisibility()
{
    mReflow.OpenReflowBlock();
    for (int i = 0; i < 27; i++) {
        LotRecord *lot = mLotData[i];
        mReflow.Reflow_Id(field_0x110.GetString(i));
        mReflow.Reflow_Visibility(lot->mVisible);
        mReflow.Reflow_Id(field_0x118.GetString(i));
        if (lot->mVisible && lot->mKind) {
            mReflow.Reflow_Visibility(true);
            if (lot->mKind == 2)
                Install2DObject(field_0x118.GetString(i), 0x76C9D28C, 0);
            else
                Install2DObject(field_0x118.GetString(i), 0xEFC08336, 0);
        } else {
            mReflow.Reflow_Visibility(false);
        }
    }
    mReflow.SubmitReflowBlock();
}

EVec2 LSMTarget::GetTextSize(u16 *text, EVec2 origin, EVec2 bounds, f32 fontSize)
{
    MEASURE_TEXT(text, origin, bounds, fontSize)
}

// Each lot's shader ids by state, 6 being off the island on screen. Names ours.
extern u32 sLotShadersOff[27];        // 0x49A290
extern u32 sLotShadersPlain[27];      // 0x49A300
extern u32 sLotShadersKnown[27];      // 0x49A370
extern u32 sLotShadersHere[27];       // 0x49A3E0
extern u32 sLotShadersHereKnown[27];  // 0x49A450

void LSMTarget::UpdateAllLotShaders()
{
    for (int i = 0; i < 27; i++) {
        LotRecord *lot = mLotData[i];
        if ((mIsland == 0 && i > 5) || (mIsland == 1 && (i > 15 || i < 6)) || (mIsland == 2 && i < 16)) {
            if (lot->mState != 6) {
                lot->mState = 6;
                Install2DObject(field_0x110.GetString(i), sLotShadersOff[i], 0);
            }
        } else if (lot->mVisible) {
            if (lot->mHere) {
                if (lot->mKnown) {
                    if (lot->mState != 5) {
                        lot->mState = 5;
                        Install2DObject(field_0x110.GetString(i), sLotShadersHereKnown[i], 0);
                    }
                } else if (lot->mState != 4) {
                    lot->mState = 4;
                    Install2DObject(field_0x110.GetString(i), sLotShadersHere[i], 0);
                }
            } else if (lot->mKnown) {
                if (lot->mState != 3) {
                    lot->mState = 3;
                    Install2DObject(field_0x110.GetString(i), sLotShadersKnown[i], 0);
                }
            } else if (lot->mState != 2) {
                lot->mState = 2;
                Install2DObject(field_0x110.GetString(i), sLotShadersPlain[i], 0);
            }
        }
    }
}

// The island's name at the top of the map, with an arrow on each side that has an island to
// go to.
void LSMTarget::SetupIslandText()
{
    char action[256];
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("LSM_hud_text_container");
    mReflow.Reflow_Visibility(true);
    Sprintf(action, "SetText,qd:PDAStrings::island_name_%d", mIsland);
    mReflow.Reflow_Id("LSM_island_gadget");
    mReflow.Reflow_Action(action);
    mReflow.Reflow_Action("SetAlign,center");
    if (DoesIslandHaveVisibleLotInline(mIsland - 1))
        mReflow.Reflow_Action("ShowArrowWithButton,Left");
    else
        mReflow.Reflow_Action("HideArrowWithButton,Left");
    if (DoesIslandHaveVisibleLotInline(mIsland + 1))
        mReflow.Reflow_Action("ShowArrowWithButton,Right");
    else
        mReflow.Reflow_Action("HideArrowWithButton,Right");
    mReflow.SubmitReflowBlock();
    mShownLot = mLot;
}

// "<hours>.<minutes> hours away" to the lot under the cursor, or that the Sim is too tired.
void LSMTarget::MakeTravelTimeMsg(BString2 &text)
{
    s16 steps = 0;
    f32 hours = 0.0f;
    bool tooTired = true;
    if (IsValidLotInline(mLot)) {
        tooTired = !LotManager::InstanceOutOfLine()->CanSimGetToLotOutOfLine(
            mSim, mFromLot + 1, mLot + 1, steps, hours, 0);
    }
    if (!tooTired) {
        char number[256];
        s16 minutes = (s16)(hours * 60.0f) % 60;
        Sprintf(number, "%d", (s16)hours);
        text.assignDebug(number);
        text.append(_globals.GetPDAString("hours_dot"));
        Sprintf(number, "%d ", minutes);
        BString2 string;
        string.assignDebug(number);
        text.append(string, 0, 0xffffffff);
        text.append(_globals.GetPDAString("hours_away"));
    } else {
        text.assign(_globals.GetPDAString("not_enough_energy"));
    }
}

// Wii: EGlobal::SetTransitioningNeighborID, whose s16 argument decides the load.
static inline void SetTransitioningNeighborID(s16 id)
{
    _globals.mTransitioningNeighbor = id;
}

// The map opens on the lot the Sim is on. A lot shows once it has been visited; its record says
// whether it holds a tiki, or the home tiki, and whether the Sim has the energy to get there.
LSMTarget::LSMTarget()
    : mFilter(0), field_0x110("LSM_%s", 27, 1), field_0x118("LSM_tiki%s", 27, 1), mMapX(0), mMapY(0),
      mTicks(0), mLegend(0), mNextIsland(0), mScrolling(false), mGadgetTween(false),
      mGadgetBkgTween(false), mShownLot(-1), mGadgetLot(-2), mGadgetOpen(true), mGadgetWidth(0),
      mGadgetIdle(0), mTracker(0x14, 0x26c, 0x14, 0x1ac), mLotChecked(false), mDeadZone(0.1f)
{
    UI_OBJECT_FUNCTORS(LSMTarget);
    mBankName = "LSMTarget";
    UIObjectBaseInit();
    mTracker.SetEdgeFuzziness(8);
    mCurrentLot = UIDB::UIDBGetInt("INV_LotNumber");
    _app.SetStartLot(mCurrentLot);
    _globals.mPreviousLot = mCurrentLot;
    _globals.mTransitionType = 2;
    mFromLot = mLot = mCurrentLot = mCurrentLot - 1;
    mSim = UIDB::UIDBGetInt("CAS_neighborID");
    SetTransitioningNeighborID(mSim);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4b);
    InstallGetVariableCommand("LSM_exists");
    InstallSetVariableCommand("LSM_select");
    InstallSetVariableCommand("LSM_cancel");
    InstallSetVariableCommand("LSM_left");
    InstallSetVariableCommand("LSM_right");
    InstallSetVariableCommand("LSM_legend");
    InstallSetVariableCommand("LSM_tween_callback");
    InstallSetVariableCommand("LSM_info_gadget_open_bkg_callback");
    InstallSetVariableCommand("LSM_info_gadget_close_bkg_callback");
    InstallSetVariableCommand("LSM_info_gadget_open_callback");
    InstallSetVariableCommand("LSM_info_gadget_close_callback");
    InstallGetLocalizableCommand("LSM_island_name");
    InstallGetLocalizableCommand("LSM_travel_time");
    Install2DObject("LSM_water", 0xEEF68A0C, 0);
    Install2DObject("LSM_water2", 0xEEF68A0C, 0);
    Install2DObject("LSM_plumbbob", 0x156F49D4, 0);
    ERShader *head = 0;
    GetNeighborhood()->FindNeighborByID(mSim)->mSelector->GetThumbnail(&head);
    Install2DObject("LSM_head_shdr", head, 0);
    if (head) {
        head->DelRef();
        head = 0;
    }
    Install2DObject("LSM_legend_unlit_tiki_shdr", 0xEFC08336, 0);
    Install2DObject("LSM_legend_lit_tiki_shdr", 0x76C9D28C, 0);
    Install2DObject("LSM_legend_plumbbob", 0x156F49D4, 0);
    mFilter = _globals.mAptViewer->PushAptButtonFilter(mBankName);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)5);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)6);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0xd);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0xe);
    ResetCursor();
    LotManager *lots = LotManager::InstanceOutOfLine();
    if (_globals.mEnableAllLotsOnMap)
        lots->UnlockEverythingOutOfLine();
    for (int i = 0; i < 27; i++) {
        mLotData[i] = new LotRecord;
        LotRecord *record = mLotData[i];
        s16 lot = i + 1;
        // The flag is stored as it comes: the Wii's function returns a bool, Lot.h's an int.
        *(int *)&record->mVisible = lots->HasLotBeenVisitedOutOfLine(lot);
        if (lot == lots->WhereIsHomeTikiOutOfLine())
            record->mKind = 2;
        else if (lots->DoesLotHaveTiki(lot))
            record->mKind = 1;
        s16 steps = 0;
        f32 hours = 0.0f;
        record->mHere = !lots->CanSimGetToLotOutOfLine(mSim, mFromLot + 1, lot, steps, hours, 0);
        if (_globals.mEnableAllLotsOnMap)
            record->mHere = false;
        if (i == mFromLot) {
            record->field_0xc = true;
            record->mVisible = true;
            record->mHere = false;
        }
    }
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4f);
    UpdateAllLotVisibility();
    UpdateAllLotShaders();
    mNextIsland = mIsland = GetIslandFromLot(mCurrentLot);
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("LSM");
    mReflow.Reflow_Visibility(true);
    mReflow.Reflow_Id("LSM_plumbbob");
    int x = 0;
    int y = 0;
    GetLotCenterPoint(mCurrentLot, x, y);
    mReflow.Reflow_X(x - 0x10);
    mReflow.Reflow_Y(y - 0x10);
    mReflow.Reflow_Id("LSM_map_container");
    mMapX = m_islandCenterPointTable[mIsland].mX;
    mMapY = m_islandCenterPointTable[mIsland].mY;
    mReflow.Reflow_X(mMapX);
    mReflow.Reflow_Y(mMapY);
    mReflow.SubmitReflowBlock();
    SetupIslandText();
}

// Choosing a lot sets the trip going; the callbacks are the movie reporting a tween done.
void LSMTarget::SetVariable(const char *name, const char *)
{
    if (StateMachineFlow::IsFlowRequestPending())
        return;
    if (varcmp("LSM_select", name)) {
        if (mLegend)
            return;
        if (IsValidLot(mLot) && !mLotData[mLot]->mHere) {
            u8 ways[27];
            s16 steps = 0;
            f32 hours = 0.0f;
            LotManager::InstanceOutOfLine()->CanSimGetToLotOutOfLine(mSim, mFromLot + 1, mLot + 1, steps, hours, ways);
            int way = 0;
            for (int i = 0; i < 27 && ways[i]; i++)
                way = ways[i];
            Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(mSim);
            if (!neighbor)
                return;
            int lot = mLot + 1;
            if (_app.GetStartLot() != lot) {
                _app.SetStartLot(lot);
                _globals.mTransitionType = 4;
                neighbor->SetNeighborPersonData(0x2e, way);
            }
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)9);
            UIAUDIO::Instance()->PlaySound(0x374BDCEA);
        } else {
            UIAUDIO::Instance()->PlaySound(0x3804219F);
        }
    } else if (varcmp("LSM_cancel", name)) {
        if (mLegend)
            return;
        UIAUDIO::Instance()->PlaySound(0x2AAFF358);
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)9);
    } else if (varcmp("LSM_left", name)) {
        if (mLegend || mScrolling)
            return;
        mNextIsland--;
        if (mNextIsland < 0) {
            mNextIsland = 0;
        } else {
            mReflow.OpenReflowBlock();
            mReflow.Reflow_Id("LSM_island_gadget");
            mReflow.Reflow_Action("PressArrow,Left");
            mReflow.SubmitReflowBlock();
        }
    } else if (varcmp("LSM_right", name)) {
        if (mLegend || mScrolling)
            return;
        mNextIsland++;
        if (mNextIsland >= 3) {
            mNextIsland = 2;
        } else {
            mReflow.OpenReflowBlock();
            mReflow.Reflow_Id("LSM_island_gadget");
            mReflow.Reflow_Action("PressArrow,Right");
            mReflow.SubmitReflowBlock();
        }
        if (!DoesIslandHaveVisibleLot(mNextIsland)) {
            mNextIsland--;
            UIAUDIO::Instance()->PlaySound(0x3804219F);
        }
    } else if (varcmp("LSM_legend", name)) {
        switch (mLegend) {
        case 0:
            mLegend = 1;
            mReflow.ResetVisibility("LSM_legend_container", true);
            mReflow.ResetVisibility("LSM_relocate", false);
            CURTarget::Instance()->DelVisibilityRef(mCursorRef, "LSMTarget::LSM_legend");
            break;
        case 1:
            mLegend = 0;
            mReflow.ResetVisibility("LSM_legend_container", false);
            mReflow.ResetVisibility("LSM_relocate", true);
            CURTarget::Instance()->AddVisibilityRef(mCursorRef, "LSMTarget::LSM_legend");
            break;
        }
        UIAUDIO::Instance()->PlaySound(0x64AC15);
    } else if (varcmp("LSM_tween_callback", name)) {
        mScrolling = false;
        SetupIslandText();
    } else if (varcmp("LSM_info_gadget_open_callback", name)) {
        mGadgetTween = false;
        mGadgetOpen = true;
    } else if (varcmp("LSM_info_gadget_open_bkg_callback", name)) {
        mGadgetBkgTween = false;
    } else if (varcmp("LSM_info_gadget_close_callback", name)) {
        mGadgetTween = false;
    } else if (varcmp("LSM_info_gadget_close_bkg_callback", name)) {
        mGadgetBkgTween = false;
    }
}

// Scrolls to the next island, moves the cursor and marks the lot under it, blinks the plumb bob
// and the home tiki, and fits the info gadget to its text.
void LSMTarget::Update()
{
    mTicks++;
    if (mTicks < 8)
        return;
    if (!mScrolling) {
        if (mIsland != mNextIsland && mNextIsland < 3) {
            mReflow.OpenTweenBlock("LSM_map_container", m_scrollTimeTable[mIsland % 3][mNextIsland % 3] * 2, 1,
                "LSM_tween_callback");
            mMapX = m_islandCenterPointTable[mNextIsland].mX;
            mMapY = m_islandCenterPointTable[mNextIsland].mY;
            mReflow.Tween_X(mMapX);
            mReflow.Tween_Y(mMapY);
            mReflow.SubmitTweenBlock();
            mScrolling = true;
            mIsland = mNextIsland;
            UpdateAllLotShaders();
            CURTarget::Instance()->SetCursorState(0);
            CURTarget::Instance()->SetCursorHighlight(false);
        }
        if (mLegend == 0) {
            LotRecord *record; // one for both lots
            bool changed = false;
            ReadStick();
            EVec2 out;
            mTracker.Update(EVec2(mStick), mCursor, out, false);
            mCurrentLot = GetLotAtCursor(mCursor);
            if (mLot != mCurrentLot || !mLotChecked) {
                mLotChecked = true;
                if (IsValidLot(mLot)) {
                    record = mLotData[mLot];
                    record->mKnown = false;
                    changed = true;
                    CURTarget::Instance()->SetCursorState(0);
                    CURTarget::Instance()->SetCursorHighlight(false);
                }
                if (IsValidLot(mCurrentLot)) {
                    record = mLotData[mCurrentLot];
                    record->mKnown = true;
                    record->field_0xc = true;
                    changed = true;
                    if (record->mHere) {
                        CURTarget::Instance()->SetCursorState(0xc);
                        CURTarget::Instance()->SetCursorHighlight(true);
                    } else {
                        CURTarget::Instance()->SetCursorState(0);
                        CURTarget::Instance()->SetCursorHighlight(true);
                    }
                }
                if (changed)
                    UpdateAllLotShaders();
                mLot = mCurrentLot;
                SetupIslandText();
            }
        }
    }
    if ((mTicks & 3) == 0) {
        int tiki = (int)(GetNextRandomNumber() & 0xff) % 4;
        if (tiki == field_0x1b4) {
            tiki++;
            tiki %= 4;
        }
        int bob = (mTicks >> 3) % 4;
        if (mLegend == 0) {
            Install2DObject("LSM_plumbbob", m_plumbbobShaderTable[bob], 0);
            bool found = false;
            for (int i = 0; i < 27 && !found; i++) {
                if (mLotData[i]->mVisible && mLotData[i]->mKind && mLotData[i]->mKind == 2) {
                    Install2DObject(field_0x118.GetString(i), m_litTikiShaderTable[tiki], 0);
                    found = true;
                }
            }
        } else {
            Install2DObject("LSM_legend_plumbbob", m_plumbbobShaderTable[bob], 0);
            Install2DObject("LSM_legend_lit_tiki_shdr", m_litTikiShaderTable[tiki], 0);
        }
    }
    if (!mGadgetTween && !mGadgetBkgTween && mShownLot != mGadgetLot) {
        if (IsValidLot(mShownLot)) {
            BString2 message;
            MakeTravelTimeMsg(message);
            EVec2 time = GetTextSize((u16 *)message.c_str(), EVec2(0.0f, 0.0f), EVec2(640.0f, 448.0f), 12.0f);
            u16 *lotName = (u16 *)GetLotName(mLot);
            EVec2 name = GetTextSize(lotName, EVec2(0.0f, 0.0f), EVec2(640.0f, 448.0f), 12.0f);
            int width = name.x > time.x ? (int)name.x : (int)time.x;
            if (mGadgetOpen && width == mGadgetWidth) {
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id("LSM_island_name");
                mReflow.Reflow_FontSizeOverride(12);
                mReflow.Reflow_Visibility(true);
                mReflow.Reflow_Id("LSM_travel_time");
                mReflow.Reflow_FontSizeOverride(12);
                mReflow.Reflow_Visibility(true);
                mReflow.SubmitReflowBlock();
                mGadgetLot = mShownLot;
            } else {
                if (mGadgetWidth == 0) {
                    char action[1024];
                    mReflow.OpenReflowBlock();
                    mReflow.Reflow_Id("LSM_info_gadget_bkg");
                    Sprintf(action, "Resize, %d, %d", width + 0x6c, 0x3e);
                    mReflow.Reflow_Action(action);
                    mReflow.Reflow_Id("LSM_info_gadget");
                    Sprintf(action, "Resize, %d, %d", width + 0x60, 0x32);
                    mReflow.Reflow_Action(action);
                    mReflow.SubmitReflowBlock();
                } else {
                    mReflow.OpenTweenBlock("LSM_info_gadget_bkg", 100, 1, "LSM_info_gadget_open_bkg_callback");
                    mReflow.Tween_W(width + 0x6c);
                    mReflow.SubmitTweenBlock();
                    mGadgetBkgTween = true;
                    mReflow.OpenTweenBlock("LSM_info_gadget", 100, 1, "LSM_info_gadget_open_callback");
                    mReflow.Tween_W(width + 0x60);
                    mReflow.SubmitTweenBlock();
                    mGadgetTween = true;
                }
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id("LSM_island_name");
                mReflow.Reflow_Visibility(false);
                mReflow.Reflow_Id("LSM_travel_time");
                mReflow.Reflow_Visibility(false);
                mReflow.SubmitReflowBlock();
                mGadgetWidth = width;
            }
            mGadgetIdle = 0;
        } else if (mGadgetOpen) {
            mGadgetIdle++;
            if (mGadgetIdle > 6) {
                mReflow.OpenReflowBlock();
                mReflow.Reflow_Id("LSM_island_name");
                mReflow.Reflow_Visibility(false);
                mReflow.Reflow_Id("LSM_travel_time");
                mReflow.Reflow_Visibility(false);
                mReflow.SubmitReflowBlock();
                mGadgetLot = mShownLot;
                mReflow.OpenTweenBlock("LSM_info_gadget_bkg", 125, 0, "LSM_info_gadget_close_bkg_callback");
                mReflow.Tween_W(14);
                mReflow.SubmitTweenBlock();
                mGadgetBkgTween = true;
                mReflow.OpenTweenBlock("LSM_info_gadget", 125, 0, "LSM_info_gadget_close_callback");
                mReflow.Tween_W(2);
                mReflow.SubmitTweenBlock();
                mGadgetTween = true;
                mGadgetOpen = false;
            }
        }
    }
    if (mTicks < 300 && mTicks % 30 == 4) {
        char frame[32];
        mReflow.OpenReflowBlock();
        mReflow.Reflow_Id("LSM_swf");
        int mood = UIDB::UIDBGetInt("MoodMeter");
        Sprintf(frame, "a%d", mood);
        mReflow.Reflow_SwfAnimation(frame);
        mReflow.SubmitReflowBlock();
    }
}

f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8, so that it is a call

bool LSMTarget::ReadStick()
{
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (!controller)
        return false;
    controller->AddCmdToFilter(0, 0xF0000);
    f32 x = controller->GetStick(0, 0, 0xffffffff);
    f32 y = controller->GetStick(0, 1, 0xffffffff);
    if (CallFabsf(x) <= mDeadZone)
        x = 0.0f;
    if (CallFabsf(y) <= mDeadZone)
        y = 0.0f;
    mStick.x = x;
    mStick.y = y;
    return true;
}
