#ifndef GAME_INTERACTOR_BLUEPRINTINTERACTOR_H
#define GAME_INTERACTOR_BLUEPRINTINTERACTOR_H

#pragma interface

#include "common/types.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

namespace InteractorModule {

// Wii: BlueprintInteractor, between Interactor and RayManipulator: RayManipulator's Wii
// constructor calls its constructor, which calls Interactor's and clears its one field. Its
// Wii vtable overrides only the destructor. The build tools' commands read the static mode
// flag (FloorPainter::OnCommandRepeated, where the Wii reads m_blueprintMode).
class BlueprintInteractor : public Interactor {
public:
    int mBlueprintVisRef;  // 0x6c  Wii +0x6C; SetBlueprintModeInteractorChanging adds the cursor ref

    BlueprintInteractor() : mBlueprintVisRef(0) {}
    virtual ~BlueprintInteractor() {}

    // Wii's names. 0x17B868 passes the label "BlueprintInteractor::ExitBlueprintMode" on both
    // builds, but the Wii calls it SetBlueprintModeInteractorChanging at the same places
    // (ObjectManipulator::OnStop, FloorPainter::OnStop).
    void SetBlueprintModeInteractorChanging(); // 0x17B868
    void ExitBlueprintMode();                  // 0x16D6F8
    void EnterBlueprintMode(bool a);           // 0x16D560
    // Wii's names, by their bodies (0x17B8E8 and 0x17B920 are unnamed in the name list).
    void CheckAndReapplyBlueprintMode();       // 0x17B8E8
    static void BlueprintNotifyQuittingBuildbuy(); // 0x17B920

    static int m_blueprintMode; // 0x49208C  Wii byte
    static int m_lastBlueprintMode;             // 0x492090  Wii byte
    // The camera as it was before blueprint mode, which ExitBlueprintMode puts back.
    static f32 m_lastTilt;                      // 0x492098
    static f32 m_lastMaxZoom;                   // 0x49209C
    static ESimsCam::CameraMode m_lastCamMode;  // 0x4920A0
    static f32 m_lastZoom;                      // 0x4920A4
    static f32 m_lastRotAng;                    // 0x4920A8
    static EVec3 m_vUp;                         // 0x50AC48
    static int m_blueprintModeChangeInteractor; // 0x492094  Wii byte
};

}

#endif
