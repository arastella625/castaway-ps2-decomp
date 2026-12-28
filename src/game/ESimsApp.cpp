#include "game/ESimsApp.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/GameData.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/StateMachine.h"
#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/UIAUDIO.h"

// Wii: PlayerCheats, which watches the controller for cheat codes. Only what is called.
class PlayerCheats {
public:
    void Capture(class EController *controller); // 0x2FEBB8
};
extern PlayerCheats g_playerCheats; // 0x5118B8

// Both volatile by Update, which keeps their accesses out of the branches' delay slots.
extern volatile int g_backgroundSaveInProgress; // 0x49FDF0, Wii's name; a byte there
extern volatile int gUpdateCount;               // 0x49A700, counts the calls of Update. Name ours.

// The game's sounds stop while a movie plays; the screens' don't.
void ESimsApp::UpdateAudio() const
{
    if (!mMoviePlaying && Globs::pSound)
        Globs::pSound->Update();
    UIAUDIO::Instance()->Update();
    UIAMBIENT::Instance()->Update();
    _pActualAudio->Update();
}

inline void ESimsApp::UpdateCheats() const
{
    if (_pCtrlMan) {
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (controller && controller->GetBtnPressedMask(0xFFFFFFFF))
            g_playerCheats.Capture(controller);
    }
}

inline void ESimsApp::UpdateApt() const
{
    if (gbUpdateUI) {
        _globals.mAptViewer->NewReadController(0, false, 0, true);
        _globals.mAptViewer->UpdateAll();
    }
}

inline void ESimsApp::UpdateGame() const
{
    if (!g_backgroundSaveInProgress)
        StateMachineManager::UpdateMachines(_dt);
    _gd.CopyrightUpdate(_dt);
}

void ESimsApp::Update()
{
    gUpdateCount++;
    UpdateCheats();
    UpdateApt();
    UpdateGame();
    UpdateAudio();
    UpdateShaders(0.0f);
    UpdateDraw();
}

const char *ESimsApp::GetAppName()
{
    return "The Sims Castaway";
}

const char *ESimsApp::GetBuildVersion()
{
    return "PS2 The Sims 2 Console Build B.08.09.0";
}

void ESimsApp::SetNghName(const char *name) const
{
    if (strstr(name, ".ngh") || strstr(name, ".NGH")) {
        if (strlen(name) > 4) {
            strncpy(m_nameOfNgh, name, sizeof(m_nameOfNgh));
            m_nameOfNgh[0xf] = 0;
            _globals.field_0x164 = 0;
            if (stricmp("Island02.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 10;
            else if (stricmp("Island03.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 20;
        }
    }
}

void ESimsApp::SetStartLot(int lot) const
{
    m_startLot = lot;
}
