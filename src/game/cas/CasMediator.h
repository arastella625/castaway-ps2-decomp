#ifndef GAME_CAS_CASMEDIATOR_H
#define GAME_CAS_CASMEDIATOR_H

#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "game/cas/CasEvent.h"

class CAFTarget;
class CASTargetTSC6;
class CasListener;
class CasScene;
class CasSimDescription;
class CasSimRenderer;
class CasSimState;
class ERC;

// Wii: CasMediator, which passes Create-a-Sim events between the listeners. The PS2 offsets are
// the Wii's less 4, the vptr being last here. PS2 vtable 0x4ACBD8: the destructor only.
class CasMediator {
public:
    eastl::vector<CasListener *, eastl::allocator> mListeners; // 0x00
    CasSimState *mEditSimState; // 0x10  GetEditSimDescription asks it
    CasSimRenderer *mSimRenderer; // 0x14  Wii: GetSimRenderer
    CasScene *mScene;           // 0x18  counted: SetScene and the destructor release it
    CASTargetTSC6 *mNavTarget;  // 0x1c  Wii: GetNavTarget and SetNavTarget(CASTargetTSC6 *)
    CAFTarget *mCAFTarget;      // 0x20  Wii GetCAFTarget, inlined on PS2 (CasSceneDefault::PlayClosingSequence)
    u32 mControllerFilterIds[2]; // 0x24  SetControllerFilterId
    int mCasMode;               // 0x2c  3 is the mirror; 9 makes EnterCASEditMode open screen 6
    // vtable pointer              0x30

    CasMediator();          // 0x124CE0
    virtual ~CasMediator(); // 0x142BC8

    void AddListener(CasListener *listener);         // 0x142C80
    void RemoveListener(CasListener *listener);      // 0x142D38
    void RemoveAllListeners();                       // 0x124D80
    void PostEvent(const CasEvent &event) const;     // 0x142DD8
    inline void PostEventInline(const CasEvent &event) const;
    void SetScene(CasScene *scene);                  // 0x142E60
    void SetControllerFilterId(u32 id, u32 index);   // 0x142EC8
    void SetCasMode(int mode);                       // 0x142F10

    int GetCasMode() const { return mCasMode; }
    CasScene *GetScene() { return mScene; }
    u32 GetControllerFilterId(u32 index) const { return mControllerFilterIds[index]; }
    CAFTarget *GetCAFTarget() { return mCAFTarget; }
    void SetCAFTarget(CAFTarget *target) { mCAFTarget = target; }
    CASTargetTSC6 *GetNavTarget() { return mNavTarget; }
    void SetNavTarget(CASTargetTSC6 *target) { mNavTarget = target; }
    inline CasSimDescription *GetEditSimDescriptionInline(); // in CasMediatorInline.h
    CasSimDescription *GetEditSimDescription(); // 0x142EE8, 0 when no Sim is being edited
    CasSimState *GetSimState() { return mEditSimState; } // Wii's name
    // Wii: SetSimState and SetSimRenderer, inlined on PS2 (CAFTarget::UpdateSelectorMode).
    void SetSimState(CasSimState *state) { mEditSimState = state; }
    inline void DrawSim(ERC *erc); // Wii's name; in CasMediatorInline.h
    void SetSimRenderer(CasSimRenderer *renderer) { mSimRenderer = renderer; }
};

#endif
