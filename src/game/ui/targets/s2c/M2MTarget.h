#ifndef GAME_UI_TARGETS_S2C_M2MTARGET_H
#define GAME_UI_TARGETS_S2C_M2MTARGET_H

#pragma interface

#include "common/types.h"
#include "game/SimsMemCardWrap.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// What M2MTarget owns at +0x124 and deletes through its vtable. The vptr is at +8, so it has
// two words of its own first; Wii creates it elsewhere and its type is not known. Name ours.
class M2MOwnedObject {
public:
    u32 field_0x0;
    u32 field_0x4;
    // vptr 0x08
    virtual ~M2MOwnedObject();
    virtual int GetResult() = 0; // Wii's name (SaveGameTarget's); PollLoadSaveTarget acts on it
};

#ifndef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copy
inline M2MOwnedObject::~M2MOwnedObject() {}
#endif

// Wii: M2MTarget, the memory card save and load screen in s2c ("M2M"). PS2 vtable 0x4CE3F8:
// the destructor (0x2A6EE8) stores it at +0x84, and the UIDialog second base's (0x4CE3C8) at
// 0x88 + 0x90. Draw is UIObjectBase's. MemCardSaveLoad (destructor 0x2C3AD8) stores the same
// two vptrs, so it derives from this class. The fields are Wii's less 0x28 up to the string
// array and less 0x10 from +0x1A0 (Wii's UIDialog is 0xA0 bytes, PS2's 0x94). Names ours.
class M2MTarget : public UIObjectBase, public UIDialog {
public:
    MemoryDevicePort_t mPort;    // 0x11c  Wii 0x144
    M2MOwnedObject *field_0x124; // 0x124  Wii 0x14C, deleted by UnloadDialog and the destructor
    int field_0x128;             // 0x128  Wii 0x150: DialogClosedCallback's case 1 returns to
                                 //        the failure destination
    int field_0x12c;             // 0x12c  Wii 0x154, the state OnSaveLoadFailed goes back to
    UIReflow mReflow;            // 0x130  Wii 0x158
    bool mLoaded;                // 0x148  Wii 0x170, set by M2M_loaded
    BString2 field_0x14c;        // 0x14c  Wii 0x174
    BString2 field_0x150[8];     // 0x150  Wii 0x178, one destructor loop
    bool mItemSelected[10];      // 0x170  Wii 0x198: the list items Flash was told are selected
    int field_0x198;               // 0x198  Wii 0x1A8, M2M_swf_boxHeight1 (32 more; -1 when negative)
    int field_0x19c;               // 0x19c  Wii 0x1AC, M2M_swf_boxHeight3
    int field_0x1a0;             // 0x1a0  Wii 0x1B0: the dialog is unloaded unless it is 5
    int field_0x1a4;             // 0x1a4  Wii 0x1B4: field_0x1a0 as UpdateWidgetState last saw it
    u32 mFilter;                 // 0x1a8  Wii 0x1B8, the button filter PopButtonFilters pops
    bool mCardInSlot[2];         // 0x1ac  Wii 0x1BC, bytes there
    bool field_0x1b4;            // 0x1b4  Wii 0x1BE, a byte there; set when OnCancel leaves
                                 //        the device list
    int mNumItems;               // 0x1b8  Wii 0x1C0
    int mSelection;              // 0x1bc  Wii 0x1C4, the list item the X button picks
    int mNextState;              // 0x1c0  Wii 0x1C8, where the screen goes after a failure
    // PS2 only; the constructor sets them from UIDB's "MEM_source".
    bool field_0x1c4;            // 0x1c4  the source is 2
    bool field_0x1c8;            // 0x1c8  the source is 8 or 10

    M2MTarget();                                                   // 0x2A6230
    virtual ~M2MTarget();                                          // 0x2A6EE8
    virtual void SetVariable(const char *name, const char *value); // 0x2A7538
    virtual int GetVariable(const char *name);                     // 0x2A7188, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A7328, a u16 *
    virtual void Update();                                         // 0x2A7698

    virtual void SelectionCallback(int selection); // 0x2A7A08
    virtual void ZeroInputCallback();            // 0x2BD5C8, empty
    virtual void DialogClosedCallback();         // 0x2BD5D0

    void OnCancel();                 // 0x2BD600
    int IsItemEnabled(int item);     // 0x2BDA00
    // Wii's names, all inlined on PS2.
    inline bool IsItemEnabledDeviceSelect(int item);
    inline bool IsItemEnabledSaveGameSelect(int item) const;
    inline void ReflowButtonSelection();
    inline void HideDialogInline();
    inline void HideWidgetInline();
    inline void ReturnFailureDestinationInline();
    void UpdateSelection(int step);  // 0x2A91F0, -1 for up and 1 for down
    void GetItemTextDeviceSelect(int item, u16 *text);   // 0x2A84F8
    void GetItemTextSaveGameSelect(int item, u16 *text); // 0x2A8628
    void OnSlotSelectItemSelected(int item, MemoryDevicePort_t &port) const; // 0x2BD798
    void OnSaveLoadFailed(bool retry); // 0x2BD698
    int GetDevice() const;           // 0x2BD7E0, a MemoryDevice_t on Wii
    void ReturnFailureDestination(); // 0x2BD8C8
    void HideWidget();               // 0x2BD978
    void UnloadDialog();             // 0x2BDB98
    void PopButtonFilters();         // 0x2BDC80
    void PushButtonFilters();        // 0x2BDC50
    void PollLoadSaveTarget();       // 0x2BD508
    void OnSaveLoadSucceed();        // 0x2A7CB0
    void StartLoadedGame();          // 0x2BD888
    void CalcNumItems();             // 0x2BDAF8
    void FillWidget();               // 0x2A8C40, Wii's name
    void SetupWidgetLayout();        // 0x2A8DE0, Wii's name
    // Wii's names.
    enum NoSpaceType { };
    void UpdateWidgetState();        // 0x2A8900
    void OnWidgetStateChanged(int state); // 0x2A9400
    void SpawnContinueNoMemCardDialog();        // 0x2A8088
    void SpawnNoSpaceDialog(NoSpaceType type);  // 0x2A7DB0
    void SpawnConfirmStartNewGameDialog();      // 0x2A7FA0
    void SpawnSaveBeforeQuitCASDialog();        // 0x2A8210
    void SpawnSaveBeforeQuitGameDialog();       // 0x2A8310
    void SpawnNoSaveBeforeQuitDialog();         // 0x2A8410
    void PrepareLoadGame();          // 0x2A97D0
    void PrepareNewGame();           // 0x2BDC40
    bool DoesMemoryDeviceExist() const; // 0x2BD7F0
    // Wii's name, inlined on PS2.
    inline int OnGetNumItems(const MemoryDevicePort_t &port) const;
};

#endif
