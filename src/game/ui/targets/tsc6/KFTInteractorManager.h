#ifndef GAME_UI_TARGETS_TSC6_KFTINTERACTORMANAGER_H
#define GAME_UI_TARGETS_TSC6_KFTINTERACTORMANAGER_H

#include "common/types.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/UIDialog.h"
#include "game/ui/core/HelpDialog.h"

class BBHTarget;
struct BBHPriceInfo;
class KFTRecord;
class KFTTarget;

// Wii: KFTInteractorManager, the crafting screen's placement mode, embedded in KFTTarget. While
// it runs the screen is hidden, the build/buy HUD shows the plan's price and icon, and a place
// manipulator carries the thing being made. PS2 offsets are the Wii's less 0x14.
class KFTInteractorManager {
public:
    UIDialog mDialog;         // 0x00
    HelpDialog mHelpDialog;   // 0x94
    u32 pad_0x134;
    KFTRecord *mRecord;       // 0x138  Wii +0x14C, what is being placed
    KFTTarget *mTarget;       // 0x13c  Wii +0x150
    BBHTarget *mBBH;          // 0x140  Wii +0x154
    f32 mExitTimer;           // 0x144  Wii +0x158, set to a second when the thing is placed

    KFTInteractorManager();  // 0x2F2418
    ~KFTInteractorManager(); // 0x2FA3F0
    void Initialize(); // 0x2FA470, creates its BBHTarget
    // Wii's third parameter is the enum eKFTIMToolMode: 1 places a hut, anything else an object.
    void EnterToolMode(KFTTarget *target, KFTRecord *record, int mode); // 0x2FA4B8
    void Update();     // 0x2FA558
    void EnterPlaceMode();                 // 0x2F2668
    void EnterHutPlacementMode(int plan);  // 0x2F2848
    // Back to the crafting screen; true charges the Sim for the plan and refreshes the list.
    void ExitInteractionMode(bool placed); // 0x2F2560
    int PlaceModeCallback(const InteractorModule::Interactor::CallbackData *data);    // 0x2F2AB8
    inline void UpdateBBHStateInline(BBHPriceInfo *price, u32 shader, int mode, bool sellingPig);
    static void static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data);    // 0x2FA5E8
    static void static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2FA618
    int HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData *data); // 0x2FA648
};

#endif
