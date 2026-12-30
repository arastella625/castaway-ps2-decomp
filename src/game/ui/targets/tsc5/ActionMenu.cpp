#include "game/ui/targets/tsc5/ActionMenuInline.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "engine/utility/EController.h"
#include "game/level/EResource.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/GrabManipulator.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/s2c/G2DTarget.h"

// GenericSimCall 0x11. Only a count of 1 to 9,998 is kept; Update shows it with imuShowCount
// when it changes.
void ActionMenu::SetupHarvestCount(int count)
{
    if ((u32)(count - 1) < 9998)
        mHarvestCount = count;
}

// The interaction menu movie's backdrop, through imuSetBackdrop with "1" or "0".
void ActionMenu::SetBackdrop(bool on)
{
    _gpAptViewer->NewCallFunction("imuSetBackdrop", 0, 0, 1, on ? "1" : "0");
}

// An array, not a literal, so that strcpy is called (see TutorialGUIManager.cpp).
static const char sRowPrefix[] = "IMU_";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sLoaded[] = "loaded";

inline void ActionMenu::InitMenuStackInline()
{
    mMenuStack[0] = &mRoot;
    mSelectedItem[0] = 0;
    for (u32 i = 1; i < 8; i++) {
        mMenuStack[i] = 0;
        mSelectedItem[i] = 0;
    }
    mMenuDepth = 0;
    field_0x88 = 0;
    field_0x8c = 0;
}

void ActionMenu::InitMenuStack()
{
    InitMenuStackInline();
}

// Wii: UIObjectBase::InstallGetLocalizableCommand, inlined on PS2. Called with the name
// evaluated first, it loads the name before the mEnabled test as the game does.
static inline int InstallLocalizable(UIObjectBase *object, const char *name)
{
    if (object->mEnabled)
        return object->mGetLocalizableTable->InstallCommand(name, object->mGetLocalizableFunctor);
    return 0;
}

void ActionMenu::InstallGetLocalizationItems()
{
    char name[16];
    char number[16];
    int row = 0;
    for (int i = 0; i < 12; i++) {
        strcpy(name, sRowPrefix);
        Sprintf(number, "%0.2d", row++);
        strcat(name, number);
        strcpy((char *)mAptStrings[i], name);
        InstallLocalizable(this, (const char *)mAptStrings[i]);
    }
}

void ActionMenu::UpdateGetLocalizationItems(int count)
{
    char name[16];
    char number[16];
    int row = count - 6;
    if (row < 0)
        row = 0;
    for (int i = 0; i < 12; i++) {
        strcpy(name, sRowPrefix);
        Sprintf(number, "%0.2d", row++);
        strcat(name, number);
        strcpy((char *)mAptStrings[i], name);
    }
}

inline void ActionMenu::VisibilityCallfunctionInline(bool show, int a, int b, int c, bool refresh)
{
    char first[16];
    char second[16];
    char third[16];
    if (show) {
        Sprintf(first, "%d", a);
        // Each pointer named where it is first used: the game makes each address once, into
        // a saved register, just before its Sprintf.
        char *p2 = second;
        Sprintf(p2, "%d", b);
        char *p3 = third;
        Sprintf(p3, "%d", c);
        if (refresh) {
            _gpAptViewer->NewCallFunction("imuRefresh", 0, 0, 3, first, "0", "0");
        } else {
            _gpAptViewer->NewCallFunction("imuShow", 0, 0, 3, p2, p3, first);
            if (a > 2) {
                field_0x8c = 1;
                UpdateGetLocalizationItems(1);
                UpdateIcon();
                _gpAptViewer->NewCallFunction("imuRefresh", 0, 0, 3, first, "1", "0");
            }
        }
    } else {
        _gpAptViewer->NewCallFunction("imuHide", 0, 0, 0);
    }
    SetBackdrop(false);
}

void ActionMenu::VisibilityCallfunction(bool show, int a, int b, int c, bool refresh)
{
    VisibilityCallfunctionInline(show, a, b, c, refresh);
}

void ActionMenu::DoRefresh(int a, int b)
{
    char first[16];
    char second[16];
    char third[16];
    Sprintf(first, "%d", field_0x88);
    char *p2 = second;
    Sprintf(p2, "%d", a);
    char *p3 = third;
    Sprintf(p3, "%d", b);
    _gpAptViewer->NewCallFunction("imuRefresh", 0, 0, 3, first, p2, p3);
    field_0x164 = 0;
}

void ActionMenu::DoHide()
{
    if (mShown) {
        VisibilityCallfunctionInline(false, 1, 0, 0, false);
        field_0x164 = 0;
        PopControllerButtonFilter();
        Install2DObject("IMU_icon", 0x9F93FF74, 0);
    }
}

// The menu's own filter at priority 100: the commands 6, 5, 0x2F to 0x32 and 0xE, and 0xF
// when asked. The Wii adds 6, 0x3F and 0xE.
void ActionMenu::PushControllerButtonFilter(bool a)
{
    if (mControllerFilter == 0) {
        EController *controller = _gpAptViewer->GetPlayersController();
        if (controller) {
            mControllerFilter = controller->AddFilter(0, "ActionMenu", 100);
            controller->AddCmdToFilter(mControllerFilter, 6);
            controller->AddCmdToFilter(mControllerFilter, 5);
            controller->AddCmdToFilter(mControllerFilter, 0x2F);
            controller->AddCmdToFilter(mControllerFilter, 0x30);
            controller->AddCmdToFilter(mControllerFilter, 0x31);
            controller->AddCmdToFilter(mControllerFilter, 0x32);
            controller->AddCmdToFilter(mControllerFilter, 0xE);
            if (a)
                controller->AddCmdToFilter(mControllerFilter, 0xF);
        }
    }
}

ActionMenu::MenuItem::MenuItem()
{
    mObject = 0;
    mAptString = 0;
    mIconShader = 0;
    mIcon = 0;
    mDisabled = 0;
    mSubMenu = 0;
    mNext = 0;
}

ActionMenu::MenuItem::~MenuItem()
{
    ClearMenu();
}

// Wii: CUCS2ToUTF8.
void CUCS2ToUTF8(const u16 *text, u32 size, char *utf8); // 0x2E1018

// Takes the entry's text; after a slash, only what follows it shows. The Apt string is the
// whole name.
void ActionMenu::MenuItem::Setup(cXObject *object, const Interaction *action, const BString2 &name,
                                 u32 icon, ERShader *shader, bool a)
{
    mObject = object;
    if (action)
        (Interaction &)mInteraction = *action;
    mText = name;
    int size = mText.length() + 1;
    mAptString = SimsAptMalloc(size * 4);
    CUCS2ToUTF8(mText.c_str(), size, (char *)mAptString);
    const u16 *slash = ewcsstr(mText.c_str(), (const u16 *)"/\0");
    if (slash && ewcslen(slash) > 1)
        mText.assign(slash + 1);
    mIconShader = icon;
    if (shader)
        ((EResource *)shader)->AddRef();
    if (mIcon)
        mIcon->DelRef();
    mIcon = (EResource *)shader;
    mDisabled = a;
}

void ActionMenu::MenuItem::AddSubItem(MenuItem *item)
{
    if (mSubMenu == 0) {
        mSubMenu = item;
        return;
    }
    MenuItem *last = mSubMenu;
    while (last->GetNext())
        last = last->GetNext();
    last->AddItem(item);
}

ActionMenu::MenuItem *ActionMenu::MenuItem::GetNthItem(int n)
{
    MenuItem *item = this;
    while (n) {
        n--;
        item = item->mNext;
    }
    return item;
}

int ActionMenu::MenuItem::IsObjectInMenu(cXObject *object)
{
    if (mObject == object)
        return 1;
    if (mNext && mNext->IsObjectInMenu(object))
        return 1;
    if (mSubMenu && mSubMenu->IsObjectInMenu(object))
        return 1;
    return 0;
}

void ActionMenu::MenuItem::ClearMenu()
{
    if (mAptString) {
        SimsAptFreeFunc(mAptString);
        mAptString = 0;
    }
    if (mNext) {
        MenuItem *next = mNext;
        next->Destroy();
        operator delete(next);
        mNext = 0;
    }
    if (mSubMenu) {
        MenuItem *sub = mSubMenu;
        sub->Destroy();
        operator delete(sub);
        mSubMenu = 0;
    }
    if (mIcon) {
        mIcon->DelRef();
        mIcon = 0;
    }
}

ActionMenu::MenuItem *ActionMenu::MenuItem::GetNext()
{
    return mNext;
}

ActionMenu::MenuItem *ActionMenu::MenuItem::GetSubMenu()
{
    return mSubMenu;
}

int ActionMenu::MenuItem::GetMenuItemCount()
{
    int count = 1;
    for (MenuItem *item = mNext; item; item = item->mNext)
        count++;
    return count;
}

// Wii's loop counts up; PS2 counts the same twelve down.
ActionMenu::~ActionMenu()
{
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x43);
    PopControllerButtonFilter();
    UIObjectBaseClean();
    for (int i = 0; i < 12; i++) {
        if (mAptStrings[i]) {
            SimsAptFreeFunc(mAptStrings[i]);
            mAptStrings[i] = 0;
        }
    }
}

void ActionMenu::PopControllerButtonFilter()
{
    if (mControllerFilter != 0) {
        EController *controller = _gpAptViewer->GetPlayersController();
        if (controller) {
            controller->RemoveFilter(mControllerFilter);
            mControllerFilter = 0;
        }
    }
}

void ActionMenu::CloseMenu(bool a)
{
    CloseMenuInline(a);
}

// Wii's body less IMU_IsWideScreen, and the arrows' answers are no longer kept.
int ActionMenu::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("IMU_DirectControl", name)) {
        strcpy(result, mDirectControl ? sOne : sZero);
    } else if (varcmp("IMU_draw_one", name)) {
        strcpy(result, mDrawOne ? sOne : sZero);
    } else if (varcmp("IMU_show_arrow_left", name)) {
        strcpy(result, mArrowLeft && mDirectControl ? sOne : sZero);
    } else if (varcmp("IMU_show_arrow_right", name)) {
        strcpy(result, mArrowRight && mDirectControl ? sOne : sZero);
    } else if (varcmp("IMU_exists", name)) {
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

// Wii: UIObjectBase::Install2DObject(const char *, ERShader *, int), the overload beside the
// shader-id one in UIObjectBase.h, inlined on PS2. A stand-in here until UIObjectBase.h has it;
// written out by hand, UpdateIcon loses the shared "IMU_icon" address and differs by 5 words.
static inline int Install2DShader(UIObjectBase *self, const char *name, ERShader *shader, int a)
{
    if (self->mEnabled && self->m2D)
        return self->m2D->InstallEntry(name, shader, self->mBankName, a);
    return 0;
}

// Shows the selected item's icon: its shader id if it has one, else its shader resource, else
// clears an icon that is up.
void ActionMenu::UpdateIcon()
{
    int index = GetSelectedItemIndex();
    MenuItem *item = GetCurrentSubMenu()->GetNthItem(index);
    field_0x1a4 = item->mObject;
    if (item->mIconShader) {
        Install2DObject("IMU_icon", item->mIconShader, 0);
        mIconShown = 1;
    } else if (item->mIcon) {
        Install2DShader(this, "IMU_icon", (ERShader *)item->mIcon, 0);
        mIconShown = 1;
    } else if (mIconShown) {
        Install2DObject("IMU_icon", 0x9F93FF74, 0);
        mIconShown = 0;
    }
}

// Ends the menu. An item chosen while no interactor of type 3 is up goes to the pie menu;
// with `a` the menu waits closed, in direct control the movie's list is cleared, and
// otherwise the menu hides.
void ActionMenu::TerminateMenu(bool a)
{
    MenuItem *item = GetCurrentSubMenu();
    if (item && !item->mSubMenu
        && !InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 3)) {
        FlashPiMenu *pie = _gd.mPlayer.GetPiMenu();
        if (pie)
            pie->ChooseAction(0, (Interaction *)&item->mInteraction, true);
    }
    mRoot.ClearMenu();
    InitMenuStack();
    field_0x16c = 0;
    if (a) {
        mDrawOne = 0;
        field_0x1a4 = 0;
        mShown = 0;
        field_0x16c = 1;
    } else if (mDirectControl) {
        _gpAptViewer->NewCallFunction("imuClearList", 0, 0, 0);
        mDrawOne = 0;
        field_0x1c4 = 1;
        field_0x1a4 = 0;
        mArrowLeft = 0;
        mArrowRight = 0;
        field_0x164 = 1;
        mShown = 0;
        PopControllerButtonFilter();
    } else {
        DoHide();
    }
}

// One submenu back, to the row it was opened from; from the root, the menu ends and the
// simulator hears of the cancel. A submenu whose object is gone ends the menu as well.
void ActionMenu::BackOutMenu()
{
    if (GetCurrentSubMenu() == 0)
        return;
    field_0x88 = GetCurrentSubMenu()->GetMenuItemCount();
    if (mMenuDepth == 0) {
        FlashPiMenu *pie = _gd.mPlayer.GetPiMenu();
        if (pie)
            pie->BackedOutOfMenu();
        field_0x8c = 0;
        TerminateMenu(false);
        GetSimulator()->NotifySimOfCancel();
    } else {
        int firstRow = mFirstRow[mMenuDepth];
        mMenuDepth--;
        field_0x8c = mSelectedItem[mMenuDepth];
        MenuItem *menu = GetCurrentSubMenu();
        if (menu) {
            field_0x88 = menu->GetMenuItemCount();
            if (field_0x88) {
                MenuItem *item = menu->GetNthItem(field_0x8c);
                bool gone = true;
                if (item && item->mObject && GetObjectModule()->IsValidObject(item->mObject)) {
                    UpdateIcon();
                    gone = false;
                }
                if (gone)
                    TerminateMenu(false);
            }
        }
        DoRefresh(field_0x8c, firstRow);
        UpdateGetLocalizationItems(field_0x8c);
        UpdateIcon();
    }
}

cXObject *ActionMenu::GetSelectedObject()
{
    return field_0x1a4;
}

// Wii: FillInMenu, inlined on PS2. Counts the open submenu's entries and shows the selected
// one's icon; the menu ends when that entry's object is gone.
inline int ActionMenu::FillInMenu()
{
    MenuItem *menu = GetCurrentSubMenu();
    if (!menu)
        return 0;
    field_0x88 = menu->GetMenuItemCount();
    if (!field_0x88)
        return 0;
    MenuItem *item = menu->GetNthItem(field_0x8c);
    bool gone = true;
    if (item && item->mObject && GetObjectModule()->IsValidObject(item->mObject)) {
        UpdateIcon();
        gone = false;
    }
    if (gone) {
        TerminateMenu(false);
        return 0;
    }
    return 1;
}

int ActionMenu::ShowMenu(bool a)
{
    if (GetCurrentSubMenu() == 0)
        return 0;
    field_0x88 = GetCurrentSubMenu()->GetMenuItemCount();
    field_0x8c = 0;
    SortSelectedSimToBottom(&mRoot, 0);
    if (!FillInMenu())
        return 0;
    int x = 0x140;
    bool filterMore = false;
    int y = 0xFE;
    InteractorModule::InteractorManager *manager =
        InteractorModule::InteractorManager::GetSingleton();
    int initialized = manager->IsInitialized();
    mDirectControl = 0;
    if (initialized) {
        if (!manager->GetPlayerInteractor(0, 0)) {
            CURTarget::Instance()->GetPosition(x, y);
            filterMore = true;
        } else {
            mDirectControl = 1;
        }
    }
    VisibilityCallfunction(true, field_0x88, x, y, a);
    mShown = 1;
    field_0x164 = 0;
    PushControllerButtonFilter(filterMore);
    UpdateGetLocalizationItems(0);
    return 1;
}

// Takes the selected entry: one with a submenu opens it, any other is grabbed or goes to the
// pie menu, and the menu ends.
void ActionMenu::AcceptMenu()
{
    MenuItem *menu = GetCurrentSubMenu();
    if (!menu)
        return;
    MenuItem *item = menu->GetNthItem(GetSelectedItemIndex());
    if (!item || item->IsDisabled())
        return;
    if (!item->mSubMenu) {
        InteractorModule::GrabManipulator *grab = (InteractorModule::GrabManipulator *)
            InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 3);
        if (grab) {
            grab->TryGrabbingWorldObjectFromId(item->mObject->GetID());
        } else {
            FlashPiMenu *pie = _gd.mPlayer.GetPiMenu();
            if (pie)
                pie->ChooseAction(item->mObject, (Interaction *)&item->mInteraction, true);
        }
        _gpAptViewer->NewCallFunction("imuRefresh", 0, 0, 3, "1", "0", "0");
        TerminateMenu(false);
    } else {
        mMenuDepth++;
        mMenuStack[mMenuDepth] = item;
        mSelectedItem[mMenuDepth] = field_0x8c;
        mFirstRow[mMenuDepth] = mFirstShown;
        field_0x88 = GetCurrentSubMenu()->GetMenuItemCount();
        field_0x8c = 0;
        FillInMenu();
        DoRefresh(0, 0);
        UpdateGetLocalizationItems(field_0x8c);
        UpdateIcon();
    }
}

// Wii: EController::GetCmdRepeat, GetCmdPressed's twin for a held button that repeats; a real
// function there, inlined on PS2.
static inline int GetCmdRepeat(EController *controller, u32 cmd, u32 handle)
{
    u32 repeat = controller->GetBtnRepeatMask(handle);
    return controller->GetCmdResult(cmd, repeat, controller->GetBtnDownMask(handle), false);
}

// The Wii adds the remote's pointer and tilt.
void ActionMenu::Update()
{
    if (_globals.mG2D->IsG2DSpawned())
        return;
    if (mCloseRequested) {
        if (!mShown) {
            mCloseRequested = 0;
        } else if (field_0x164) {
            TerminateMenu(false);
            mCloseRequested = 0;
        }
    }
    if (field_0x164) {
        EController *controller = _gpAptViewer->GetPlayersController();
        if (controller) {
            if (GetCmdRepeat(controller, 0x33, mControllerFilter)) {
                if (mDrawOne && mDirectControl) {
                    _gd.GetPlayerPiMenu()->SwitchToExpandedMenu();
                    mDrawOne = 0;
                } else {
                    _gpAptViewer->NewCallFunction("imuInput", 0, 0, 1, "up");
                }
            } else if (GetCmdRepeat(controller, 0x34, mControllerFilter)) {
                _gpAptViewer->NewCallFunction("imuInput", 0, 0, 1, "down");
            } else if (GetCmdRepeat(controller, 0x35, mControllerFilter)) {
                if (mDirectControl) {
                    _gd.GetPlayerPiMenu()->SwitchToPreviousObject();
                    mDrawOne = 0;
                }
            } else if (GetCmdRepeat(controller, 0x36, mControllerFilter)) {
                if (mDirectControl) {
                    _gd.GetPlayerPiMenu()->SwitchToNextObject();
                    mDrawOne = 0;
                }
            }
            if (controller->GetCmdPressed(5, mControllerFilter))
                _gpAptViewer->NewCallFunction("imuInput", 0, 0, 1, "select");
            else if (controller->GetCmdPressed(6, mControllerFilter))
                _gpAptViewer->NewCallFunction("imuInput", 0, 0, 1, "cancel");
        }
    }
    if (mDirectControl) {
        cXPerson *person = _globals.mPlayerPerson;
        if (person) {
            bool busy = person->CountActions(true) > 0;
            bool carrying = false;
            if (person->IsCarrying() || person->IsCarryingDCObject()) {
                s16 id = person->GetObjectSlotOutOfLine(0)->mObjectID;
                if (id) {
                    ISimInstance *instance =
                        GetObjectModule()->GetObjectFromID(id)->GetISimInstance();
                    if (instance && instance->HasInteractions())
                        carrying = true;
                }
            }
            if (field_0x1c4 && !busy && !carrying) {
                _gpAptViewer->NewCallFunction("imuBlank", 0, 0, 0);
                Install2DObject("IMU_icon", 0x9F93FF74, 0);
                field_0x1c4 = 0;
            }
        }
    }
    if (mHarvestCount && mHarvestCount != mShownCount) {
        _gpAptViewer->NewCallFunction("imuShowCount", 0, 0, 0);
        mCountTimer = 4.0f;
        mShownCount = mHarvestCount;
        UIAUDIO::Instance()->PlaySound(0x5E91B4E5);
    }
    if (mCountTimer > 0.0f) {
        mCountTimer -= _dt;
        if (mCountTimer <= 0.0f || (mCountTimer > 0.0f && !field_0x164 && !mShown)) {
            _gpAptViewer->NewCallFunction("imuHideCount", 0, 0, 0);
            mCountTimer = 0.0f;
            mHarvestCount = 0;
            mShownCount = 0;
        }
    }
}

// The movie's answers. The Wii adds IMU_Scroll and a rumble on the highlight.
void ActionMenu::SetVariable(const char *name, const char *value)
{
    if (varcmp("IMU_Choice", name)) {
        if (!_globals.mG2D->IsG2DSpawned() && field_0x164) {
            int choice = AtoI(value);
            if (choice < 0) {
                BackOutMenu();
            } else {
                mFirstShown = choice;
                if (field_0x88) {
                    if ((u32)choice >= (u32)field_0x88)
                        mFirstShown = 0;
                    MenuItem *menu = GetCurrentSubMenu();
                    if (menu && (u32)field_0x8c < (u32)menu->GetMenuItemCount()) {
                        MenuItem *item = menu->GetNthItem(field_0x8c);
                        field_0x1c8 = item->mText;
                    }
                    AcceptMenu();
                }
            }
        }
    } else if (varcmp("IMU_Highlight", name)) {
        if (!_globals.mG2D->IsG2DSpawned() && field_0x164) {
            int row = AtoI(value);
            if ((u32)row < (u32)field_0x88) {
                field_0x8c = row;
                MenuItem *menu = GetCurrentSubMenu();
                if (menu && (u32)field_0x8c < (u32)menu->GetMenuItemCount()) {
                    MenuItem *item = menu->GetNthItem(field_0x8c);
                    field_0x1c8 = item->mText;
                }
                UpdateGetLocalizationItems(field_0x8c);
                UpdateIcon();
            }
        }
    } else if (varcmp("IMU_ShowCallback", name)) {
        field_0x164 = 1;
        field_0x1b0 = 1;
    } else if (varcmp("IMU_HideCallback", name)) {
        mShown = 0;
        field_0x1b0 = 0;
        field_0x1a4 = 0;
    } else if (varcmp("IMU_RefreshCallback", name)) {
        field_0x164 = 1;
    } else if (varcmp("IMU_loaded", name)) {
        field_0x1b4 = 1;
    }
}

int ActionMenu::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (varcmp("IMU_title", name)) {
        BString2 title;
        MenuItem *item = GetCurrentSubMenu();
        bool busy = false;
        if (_globals.mPlayerPerson && _globals.mPlayerPerson->CountActions(true) > 0)
            busy = true;
        if (item && !busy) {
            item = item->GetNthItem(field_0x8c);
            if (item && item->mObject) {
                if (GetObjectModule()->IsValidObject(item->mObject)) {
                    if (item->mObject->GetSelector()->GetIsPerson())
                        title = item->mObject->GetSelector()->GetUserName();
                    else
                        title = item->mObject->GetObjectCatalogShortName();
                } else {
                    mRoot.ClearMenu();
                    InitMenuStackInline();
                    title = field_0x1c8;
                }
            }
        } else {
            title = field_0x1c8;
        }
        ewcscpy(text, title.c_str());
        field_0x1c8 = title;
    } else if (varcmp("IMU_MoreText", name)) {
        ewcscpy(text, _globals.GetNewUIString("more", 0));
    } else if (varcmp("IMU_count", name)) {
        char number[32];
        Sprintf(number, "%d", mHarvestCount);
        BString2 count;
        if (mHarvestCount > 0) {
            count.assignDebug(number);
            ewcscpy(text, count.c_str());
        }
    } else if (strncmp("IMU_", name, 4) == 0) {
        int row = AtoI(name + 4);
        MenuItem *menu = GetCurrentSubMenu();
        if (menu && (u32)row < (u32)menu->GetMenuItemCount())
            ewcscpy(text, menu->GetNthItem(row)->mText.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * 2);
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Wii's name. The player's own Sim goes to the end of its list, submenus first.
void ActionMenu::SortSelectedSimToBottom(MenuItem *item, MenuItem *parent)
{
    if (!_globals.mPlayerPerson)
        return;
    cXObject *self = _globals.mPlayerPerson->GetObject();
    if (item->mSubMenu)
        SortSelectedSimToBottom(item->mSubMenu, item);
    bool found = false;
    MenuItem *previous = 0;
    MenuItem *current = item;
    while (current->mNext && !found) {
        if (current->mObject == self) {
            found = true;
        } else {
            previous = current;
            current = current->mNext;
        }
    }
    if (found && current->mNext) {
        if (previous)
            previous->mNext = current->mNext;
        else if (parent->mSubMenu == current)
            parent->mSubMenu = current->mNext;
        else if (parent->mNext == current)
            parent->mNext = current->mNext;
        MenuItem *last = current;
        while (last->mNext)
            last = last->mNext;
        last->mNext = current;
        current->mNext = 0;
    }
}

ActionMenu::ActionMenu()
    : field_0x88(0), field_0x8c(0), mMenuDepth(0), mIconShown(0), mFirstShown(0),
      mControllerFilter(0), mShown(0), field_0x164(0), mCloseRequested(0), field_0x16c(0),
      field_0x170(0), field_0x1a4(0), mDrawOne(0), mDirectControl(0), field_0x1b0(0),
      field_0x1b4(false), mArrowRight(0), mArrowLeft(0), field_0x1c0(0), field_0x1c4(0),
      mHarvestCount(0), mShownCount(0), mCountTimer(0.0f)
{
    UI_OBJECT_FUNCTORS(ActionMenu);
    mBankName = "ActionMenu";
    UIObjectBaseInit();
    InitMenuStack();
    InstallGetVariableCommand("IMU_exists");
    InstallGetVariableCommand("IMU_DirectControl");
    InstallGetVariableCommand("IMU_draw_one");
    InstallGetVariableCommand("IMU_show_arrow_right");
    InstallGetVariableCommand("IMU_show_arrow_left");
    InstallSetVariableCommand("IMU_Choice");
    InstallSetVariableCommand("IMU_Highlight");
    InstallSetVariableCommand("IMU_ShowCallback");
    InstallSetVariableCommand("IMU_RefreshCallback");
    InstallSetVariableCommand("IMU_HideCallback");
    InstallGetLocalizableCommand("IMU_title");
    InstallGetLocalizableCommand("IMU_MoreText");
    InstallGetLocalizableCommand("IMU_count");
    for (int i = 0; i < 12; i++)
        mAptStrings[i] = SimsAptMalloc(8);
    InstallGetLocalizationItems();
    Install2DObject("IMU_icon", 0x9F93FF74, 0);
    InstallAudio("IMU_SndOpen", 0xCD34ABDC);
    InstallAudio("IMU_SndClose", 0x76D81C2A);
    InstallAudio("IMU_SndSelect", 0x374BDCEA);
    InstallAudio("IMU_SndNavigate", 0x64AC15);
    InstallAudio("IMU_SndBounds", 0x3804219F);
    InstallAudio("IMU_SndCancel", 0x2AAFF358);
    InstallAudio("IMU_SndRefresh", 0x374BDCEA);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x43);
}
