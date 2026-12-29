#ifndef GAME_UI_CORE_UISCREENMANAGER_H
#define GAME_UI_CORE_UISCREENMANAGER_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: UIScreenID, which Flash screen. Only the values the code compares are named; 0x54 ends
// the screen data table. The names are ours.
enum UIScreenID { UISCREEN_NONE = 0, UISCREEN_END = 0x54 };

// Wii: one record of UIScreenManager, a screen that is loaded or loading. 16 bytes on PS2;
// Wii adds the group number (UIScreenManager::m_groupNumber) at +0x10. Names ours.
struct UIScreenRecord {
    UIScreenID mID; // 0x00
    int mState;     // 0x04  0 free, 1 added by AddScreen, 2 loading, 3 marked for unloading
    int mGroup;     // 0x08  UIScreenManager::m_groupNumber when the screen was suspended
    int mParam;     // 0x0c  AddScreen's second argument
};

// Wii: one entry of UIScreenManager::UIScreenDataTable, what is known about a screen: 20
// bytes, ending with the ID 0x54. A screen has either a widget layout, whose "<scid>" value is
// its Flash name, or the Flash name itself. Names ours.
struct UIScreenData {
    UIScreenID mID;        // 0x00
    int field_0x4;         // 0x04
    bool mHandlesInput;    // 0x08  SetHandlesInput's argument when it loads
    const char **mLayout;  // 0x0c  a widget screen layout (see WidgetScreenFormat)
    const char *mFlashName; // 0x10
};

// Wii: UIScreenManager, the UI target that loads and unloads Flash screens. The fields from
// +0x88 are PS2's. PS2 vtable 0x4C5468: the destructor (0x27EC80) stores it at +0x84.
class UIScreenManager : public UIObjectBase {
public:
    UIScreenRecord mRecords[24]; // 0x88
    UIScreenID mQueue[8];        // 0x208  screens waiting to load; PopQueue removes one

    static UIScreenData UIScreenDataTable[]; // 0x492958
    // Wii: m_groupNumber, counted up by each SuspendAllActiveScreens.
    static int m_groupNumber; // 0x492F34

    // Wii keeps FindDataByID as a function; PS2 inlines it. Indexing the table, not walking a
    // pointer, keeps the game's branch-likely assignment (GetScreenFlashName).
    const UIScreenData *FindDataByID(UIScreenID id) const
    {
        const UIScreenData *found = 0;
        int i = 0;
        do {
            if (UIScreenDataTable[i].mID == id)
                found = &UIScreenDataTable[i];
            i++;
        } while (!found && UIScreenDataTable[i].mID != UISCREEN_END);
        return found;
    }

    bool IsScreenManaged(UIScreenID id);                   // 0x27EDB8
    // The same test, which Update inlines (Wii calls IsScreenManaged there).
    bool IsScreenManagedInline(UIScreenID id)
    {
        bool managed = false;
        if (FindRecordIndexByID(id) != -1)
            managed = true;
        return managed;
    }
    bool AddScreen(UIScreenID id, int param);              // 0x27EED8
    int FindRecordIndexByID(UIScreenID id) const;          // 0x27EF40, -1 when not found
    // The same body, which the game inlines in the functions after FindRecordIndexByID's
    // (IsUIScreenUnloaded, IsUIScreenMarkedForUnloading) while IsScreenManaged calls it.
    // `if (!found) index = -1;` keeps the -1 in its own register where it is inlined; a
    // ternary folds into the caller's compare (3 words off in IsUIScreenUnloaded).
    int FindRecordIndexByIDInline(UIScreenID id) const
    {
        int index = -1;
        bool found = false;
        do {
            index++;
            if (mRecords[index].mID == id)
                found = true;
        } while (!found && index < 23);
        if (!found)
            index = -1;
        return index;
    }
    int SuspendAllActiveScreens();                         // 0x27EDE0, the new group or 0
    int SuspendScreenList(const UIScreenID *screens);      // 0x277568, the list ends with 0x54
    bool GetScreenFlashName(char *name, UIScreenID id);    // 0x27EF90, "BOGUS" when unnamed
    bool GetScreenFlashNameInline(char *name, UIScreenID id);
    // Wii: SetHandlesInput, tells the screen's Flash movie whether it takes input (Apt call
    // with three strings). The names list calls 0x2776C8 GetScreenFlashName, which PS2
    // inlines into it.
    bool SetHandlesInput(UIScreenID id, bool handles);    // 0x2776C8
    bool IsUIScreenUnloaded(UIScreenID id);                // 0x27F0C0
    bool IsUIScreenMarkedForUnloading(UIScreenID id);      // 0x27F110
    void PopQueue(int index);                              // 0x27F238
    bool LoadUIScreen(UIScreenID id);                      // 0x277070, the return type is a guess
    // The targets' destructors call it first. Wii returns a flag (1 unless it unloaded).
    bool UnloadUIScreen(UIScreenID id);                    // 0x277398

    UIScreenManager(); // 0x276B38
    virtual ~UIScreenManager();                                    // 0x27EC80
    virtual void SetVariable(const char *name, const char *value); // 0x2778A0
    // Loads the queued screens that are not loaded yet, in order.
    virtual void Update();                                         // 0x27F180
};

#endif
