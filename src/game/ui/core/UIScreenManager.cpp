#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "game/ui/core/WidgetScreenFormat.h"

// Always false. The records of the group the screen suspended come back when it goes.
bool UIScreenManager::UnloadUIScreen(UIScreenID id)
{
    char name[0x80];
    bool notLoaded = true;
    if (IsScreenManaged(id)) {
        UIScreenRecord *record = &mRecords[FindRecordIndexByID(id)];
        if (record && record->mState != 3) {
            GetScreenFlashName(name, record->mID);
            _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "RemoveScreen", name);
            notLoaded = false;
            record->mState = 3;
            if (record->mParam) {
                for (int i = 0; i < 24; i++) {
                    UIScreenRecord *other = &mRecords[i];
                    if (other->mGroup == record->mParam) {
                        if (other->mState != 3) {
                            GetScreenFlashName(name, other->mID);
                            _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "RestoreScreen", name);
                            other->mState = 1;
                        }
                        other->mGroup = 0;
                    }
                }
                record->mParam = 0;
            }
        }
    }
    if (notLoaded && !IsUIScreenMarkedForUnloading(id)) {
        bool found = false;
        for (int i = 0; i < 8 && !found; i++) {
            if (mQueue[i] == id) {
                found = true;
                PopQueue(i);
            }
        }
    }
    return false;
}

UIScreenManager::~UIScreenManager()
{
    UIObjectBaseClean();
}

bool UIScreenManager::IsScreenManaged(UIScreenID id)
{
    return FindRecordIndexByID(id) != -1;
}

bool UIScreenManager::AddScreen(UIScreenID id, int param)
{
    bool result = false;
    UIScreenRecord *record = 0;
    for (int i = 0; !record && i < 24; i++) {
        if (mRecords[i].mState == 0)
            record = &mRecords[i];
    }
    if (record) {
        record->mID = id;
        record->mParam = param;
        record->mState = 1;
        result = true;
    }
    return result;
}

int UIScreenManager::FindRecordIndexByID(UIScreenID id) const
{
    return FindRecordIndexByIDInline(id);
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sBogus[] = "BOGUS";

// GetScreenFlashName's body: SetHandlesInput and SetVariable inline it.
inline bool UIScreenManager::GetScreenFlashNameInline(char *name, UIScreenID id)
{
    bool result = false;
    const UIScreenData *data = FindDataByID(id);
    if (data) {
        if (data->mLayout == 0) {
            if (data->mFlashName) {
                strcpy(name, data->mFlashName);
                result = true;
            } else {
                strcpy(name, sBogus);
            }
        } else {
            const char **layout = data->mLayout;
            bool end = false;
            do {
                if (strcmp(*layout, "<scid>") == 0) {
                    strcpy(name, *++layout);
                    result = true;
                } else if (strcmp(*layout, "</scr>") == 0) {
                    end = true;
                }
                layout++;
            } while (!result && !end);
        }
    }
    return result;
}

bool UIScreenManager::GetScreenFlashName(char *name, UIScreenID id)
{
    return GetScreenFlashNameInline(name, id);
}

bool UIScreenManager::IsUIScreenUnloaded(UIScreenID id)
{
    bool result = false;
    if (FindRecordIndexByIDInline(id) == -1)
        result = true;
    return result;
}

bool UIScreenManager::IsUIScreenMarkedForUnloading(UIScreenID id)
{
    bool result = false;
    int index = FindRecordIndexByIDInline(id);
    if (index != -1) {
        UIScreenRecord *record = &mRecords[index];
        if (record)
            result = record->mState == 3;
    }
    return result;
}

void UIScreenManager::PopQueue(int index)
{
    for (int i = index; i < 7; i++)
        mQueue[i] = mQueue[i + 1];
    mQueue[7] = UISCREEN_NONE;
}

// BUG: the test reads mQueue[8], past the queue, before it checks the index.
void UIScreenManager::Update()
{
    int i = 0;
    while (mQueue[i] != UISCREEN_NONE && i < 8) {
        if (!IsScreenManagedInline(mQueue[i])) {
            LoadUIScreen(mQueue[i]);
            PopQueue(i);
        } else {
            i++;
        }
    }
}

// Tells Flash to suspend every screen in state 1, marking them 2 with a new group number.
// The loop runs down on PS2 (the index is not used), up on the Wii.
int UIScreenManager::SuspendAllActiveScreens()
{
    int result = 0;
    m_groupNumber++;
    for (int i = 0; i < 24; i++) {
        if (mRecords[i].mState == 1) {
            char name[32];
            mRecords[i].mState = 2;
            mRecords[i].mGroup = m_groupNumber;
            GetScreenFlashName(name, mRecords[i].mID);
            _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "SuspendScreen", name);
            result = m_groupNumber;
        }
    }
    return result;
}

// As SuspendAllActiveScreens, for the screens in a list.
int UIScreenManager::SuspendScreenList(const UIScreenID *screens)
{
    int result = 0;
    m_groupNumber++;
    for (int i = 0; i < 24; i++) {
        if (mRecords[i].mState == 1) {
            bool found = false;
            bool end = false;
            int j = 0;
            do {
                if (screens[j] >= UISCREEN_END)
                    end = true;
                if (screens[j] == mRecords[i].mID)
                    found = true;
                j++;
            } while (!found && !end);
            if (found) {
                char name[32];
                mRecords[i].mState = 2;
                mRecords[i].mGroup = m_groupNumber;
                GetScreenFlashName(name, mRecords[i].mID);
                _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 2, "SuspendScreen", name);
                result = m_groupNumber;
            }
        }
    }
    return result;
}

bool UIScreenManager::SetHandlesInput(UIScreenID id, bool handles)
{
    char name[0x40] = { 0 };
    GetScreenFlashNameInline(name, id);
    const char *const args[] = { "SetHandlesInput", name, handles ? "1" : "0" };
    _gpAptViewer->NewCallFunction2("cmdProc", 0, 0, 3, args);
    return true;
}

// FindRecordIndexByIDInline with two returns, which only SetVariable needs: -1 gets a register
// of its own there, and the other callers want the assignment.
static inline int FindRecord(const UIScreenManager *manager, UIScreenID id)
{
    int index = -1;
    bool found = false;
    do {
        index++;
        if (manager->mRecords[index].mID == id)
            found = true;
    } while (!found && index < 23);
    if (!found)
        return -1;
    return index;
}

// Flash says that a screen has gone: its record is freed.
void UIScreenManager::SetVariable(const char *name, const char *value)
{
    if (strcmp("USM_screen_unloaded", name) == 0) {
        bool found = false;
        bool end = false;
        int i = 0;
        char flashName[0x80];
        const UIScreenData *data;
        do {
            data = &UIScreenDataTable[i];
            i++;
            if (data->mID == UISCREEN_END) {
                end = true;
            } else {
                GetScreenFlashNameInline(flashName, data->mID);
                if (strcmp(flashName, value) == 0)
                    found = true;
            }
        } while (!found && !end);
        if (found) {
            int index = FindRecord(this, data->mID);
            if (index != -1) {
                UIScreenRecord *record = &mRecords[index];
                record->mID = UISCREEN_NONE;
                record->mState = 0;
                record->mGroup = 0;
                record->mParam = 0;
            }
        }
    }
}

UIScreenManager::UIScreenManager()
{
    UI_OBJECT_FUNCTORS(UIScreenManager);
    mBankName = "UIScreenManager";
    UIObjectBaseInit();
    InstallSetVariableCommand("USM_screen_unloaded");
    Install2DObject("USM_maskAdd", 0x20B8427D, 0);
    Install2DObject("USM_maskSub", 0x20B8427D, 0);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4b);
    int i;
    for (i = 0; i < 24; i++) {
        mRecords[i].mID = UISCREEN_NONE;
        mRecords[i].mState = 0;
        mRecords[i].mGroup = 0;
        mRecords[i].mParam = 0;
    }
    for (i = 0; i < 8; i++)
        mQueue[i] = UISCREEN_NONE;
}

// Loads the screen now if Flash doesn't have it, first suspending the screens its entry in the
// table says; otherwise puts it in the queue.
bool UIScreenManager::LoadUIScreen(UIScreenID id)
{
    bool result = false;
    int group = 0;
    if (!IsScreenManaged(id)) {
        const UIScreenData *data = FindDataByID(id);
        if (!data)
            return false;
        if (data->field_0x4 == 1) {
            group = SuspendAllActiveScreens();
        } else if (data->field_0x4 == 3) {
            const UIScreenID screens[] = { (UIScreenID)0x3a, (UIScreenID)0x3e, (UIScreenID)0x3c,
                                           (UIScreenID)0x3b, (UIScreenID)0x3d, (UIScreenID)0x42,
                                           (UIScreenID)0x41, (UIScreenID)0x29, (UIScreenID)0x43,
                                           UISCREEN_END };
            group = SuspendScreenList(screens);
        } else if (data->field_0x4 == 6) {
            const UIScreenID screens[] = { (UIScreenID)0x1b, (UIScreenID)0x22, (UIScreenID)0x21,
                                           UISCREEN_END };
            group = SuspendScreenList(screens);
        } else if (data->field_0x4 == 4) {
            // Every screen but 0x43.
            UIScreenID screens[84];
            u32 i = 1;
            int count = 0;
            for (; i < UISCREEN_END; i++) {
                if (i != 0x43) {
                    screens[count] = (UIScreenID)i;
                    count++;
                }
            }
            screens[count] = UISCREEN_END;
            group = SuspendScreenList(screens);
        } else if (data->field_0x4 == 5) {
            // Every screen but 0x23, 0x24 and 0x47.
            UIScreenID screens[84];
            u32 i = 1;
            int count = 0;
            for (; i < UISCREEN_END; i++) {
                if (i < 0x23 || (i > 0x24 && i != 0x47)) {
                    screens[count] = (UIScreenID)i;
                    count++;
                }
            }
            screens[count] = UISCREEN_END;
            group = SuspendScreenList(screens);
        } else if (data->field_0x4 == 7) {
            const UIScreenID screens[] = { (UIScreenID)0x2e, (UIScreenID)0x3f, UISCREEN_END };
            group = SuspendScreenList(screens);
        }
        if (data->mLayout == 0) {
            _gpAptViewer->NewCallFunction("cmdProc", 0, 0, 3, "LoadCustomScreen", data->mFlashName, "0");
        } else {
            WidgetScreenFormat layout;
            layout.LaunchWidgetScreenLayout(data->mLayout);
        }
        SetHandlesInput(id, data->mHandlesInput);
        result = true;
        AddScreen(id, group);
    } else {
        bool done = false;
        for (int i = 0; i < 8 && !done; i++) {
            if (mQueue[i] == UISCREEN_NONE) {
                done = true;
                mQueue[i] = id;
            } else if (mQueue[i] == id) {
                done = true;
            }
        }
    }
    return result;
}
