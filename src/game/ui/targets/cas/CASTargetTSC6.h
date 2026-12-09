#ifndef GAME_UI_TARGETS_CAS_CASTARGETTSC6_H
#define GAME_UI_TARGETS_CAS_CASTARGETTSC6_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/cas/CasMediator.h"

class CasSimState;

// Wii: CASTargetTSC6, the Create-a-Sim main UI target ("cmu" in its Flash calls). PS2 vtable
// 0x4C8038, which the destructor (0x285F10) stores at +0x84; its CasListener vtable
// 0x4C7FD0 goes to +0x8C and overrides only the destructor (the slots are CasListener's own).
// The slots after Draw are the Wii's order. The Wii keeps the CasListener at 0xA4 and the
// mediator pointer below at 0xD4; from 0x3FC Wii's fields are PS2's plus 0x28. Names ours.
class CASTargetTSC6 : public UIObjectBase, public CasListener {
public:
    // Wii: CASTargetTSC6::CASUIScreenState, what one Flash screen shows; the target keeps a
    // stack of them. 0x3C bytes on PS2, from the copy RefreshFlashUIScreen makes of its
    // argument. Names ours.
    struct CASUIScreenState {
        int field_0x0;
        char mScreenName[0xc]; // 0x04  the first argument of cmuRefresh
        int mScreen;           // 0x10  the second, as a number
        u8 pad_0x14[0x28];
    };

    // Wii: CASTargetTSC6::eScreenName, which CAS screen; only the values used are known.
    enum eScreenName { SCREEN_MAIN = 1, SCREEN_PET_MAIN = 6 };

    // 0x88 CasListener (the mediator at 0x88, its vptr at 0x8c)
    u8 pad_0x90[0x28];
    CasMediator *field_0xb8; // 0xb8  Wii 0xD4: IsViewingMirror asks it for the mode
    u8 pad_0xbc[0x2d8];
    class CASArchetypeTarget *field_0x394; // 0x394  Wii 0x3BC: the archetype grid's target
    u8 pad_0x398[0x3c];
    CASUIScreenState mCurrentState; // 0x3d4  Wii 0x3FC

    virtual ~CASTargetTSC6();                                      // 0x285F10
    virtual void SetVariable(const char *name, const char *value); // 0x286990
    virtual int GetVariable(const char *name);                     // 0x288628
    virtual int GetLocalizable(const char *name);                  // 0x288B20
    virtual void Update();                                         // 0x28BEA0
    virtual void Draw(ERC *rc);                                    // 0x294770
    virtual void Init(bool a);                                     // 0x286328
    virtual bool IsShutdown();                                     // 0x2866A0
    virtual CASTargetTSC6 *GetCASTarget();                         // 0x2928A8
    virtual void GotoInitialScreen();                              // 0x294850
    virtual int GetCurrentUIFocus() const;                         // 0x2928B0
    virtual bool IsViewingMirror() const;                          // 0x294878
    virtual void HideFlashUIScreen();                              // 0x293E70
    virtual void RefreshCurrentScreen();                           // 0x293EA0
    virtual void AddBonusClothingItem(int item);                   // 0x28D7C0
    virtual void StartupMediator(bool a);                          // 0x28C398
    virtual void ShutdownMediator();                               // 0x28C4B0
    virtual void ChangeMediator(int mode, CasSimState *state);     // 0x28C5D8
    virtual void BroadcastNewFocus();                              // 0x2949A0
    virtual int ConvertUIFocusToEventFocus(int focus) const;       // 0x292978

    void RefreshFlashUIScreen(CASUIScreenState state);    // 0x293F20
    int GetCurrentUIFocus(CASUIScreenState state) const;  // 0x28BFE8
    void OverlayNewFlashScreen(eScreenName screen, u32 a); // 0x28B1B0
    void EnterCASEditMode(CasSimState *state);             // 0x294890
    void OverlayArchetypeScreen();                         // 0x2944B8
    // Copies the keyboard's two name strings into the edited Sim's description; the last
    // name also becomes the family name.
    void SaveName();                                       // 0x2946C0
};

#endif
