#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/core/CURTarget.h"

namespace InteractorModule {

// Wii's name. The cursor label is ExitBlueprintMode's on both builds.
void BlueprintInteractor::SetBlueprintModeInteractorChanging()
{
    m_blueprintModeChangeInteractor = 1;
    g_heightFade.SetCeilingForceInvisible(false);
    if (mBlueprintVisRef)
        CURTarget::Instance()->AddVisibilityRef(mBlueprintVisRef, "BlueprintInteractor::ExitBlueprintMode");
    delete s_pBPG;
    s_pBPG = 0;
}

// Wii's body, with SetTilt and SetUp inlined.
// NON_MATCHING: 7 of 69 words, one register: after SetZoom the game reloads the camera into a0
// for the up-vector copy, this build into v1 (and the static's lui moves from v1 to a0 with it).
// Tried: SetUp as the inline, a direct mUp copy, a const reference local, a pointer local in
// the inline, the up vector by value (48 words), per-field copies (13), and the three zeroing
// stores in each order and chained (13).
#ifdef NON_MATCHING
void BlueprintInteractor::ExitBlueprintMode()
{
    if (!mCamera)
        mCamera = CameraManager::GetSingleton()->GetCamera();
    if (mCamera) {
        mCamera->SetMode(m_lastCamMode);
        mCamera->mParams->mMaxZoom = m_lastMaxZoom;
        mCamera->SetTilt(m_lastTilt);
        mCamera->SetZoom(m_lastZoom);
        mCamera->SetUp(m_vUp);
        m_lastBlueprintMode = 0;
        m_blueprintMode = 0;
        m_blueprintModeChangeInteractor = 0;
        if (mBlueprintVisRef)
            CURTarget::Instance()->AddVisibilityRef(mBlueprintVisRef, "BlueprintInteractor::ExitBlueprintMode");
        g_heightFade.SetCeilingForceInvisible(false);
        delete s_pBPG;
        s_pBPG = 0;
    }
}
#endif

// Looks straight down from far up. `keep` is set when the mode comes back after a tool change,
// and leaves the camera settings that were saved when it started.
void BlueprintInteractor::EnterBlueprintMode(bool keep)
{
    if (!mCamera)
        mCamera = CameraManager::GetSingleton()->GetCamera();
    if (mCamera) {
        if (!keep)
            m_lastCamMode = mCamera->GetMode();
        mCamera->SetMode((ESimsCam::CameraMode)3);
        if (!keep)
            m_lastMaxZoom = mCamera->mParams->mMaxZoom;
        mCamera->mParams->mMaxZoom = 40.0f;
        if (!keep)
            m_lastTilt = mCamera->GetTilt();
        mCamera->SetTilt(90.0f);
        if (!keep) {
            m_lastZoom = mCamera->GetZoom();
            mCamera->SetZoom(25.0f);
        }
        if (!keep)
            m_lastRotAng = mCamera->GetRotAng();
        if (!keep)
            m_vUp = mCamera->GetUp();
        mCamera->AlignCameraToWorld();
        SnapPositionToTile(mPos, mPos, (IMSnapType)1);
        m_blueprintMode = 1;
        m_lastBlueprintMode = 1;
        CURTarget::Instance()->DelVisibilityRef(mBlueprintVisRef, "BlueprintInteractor::EnterBlueprintMode");
        g_heightFade.SetCeilingForceInvisible(true);
        delete s_pBPG;
        s_pBPG = 0;
        s_pBPG = new BluePrintGrid;
    }
}

void BlueprintInteractor::CheckAndReapplyBlueprintMode()
{
    if (m_blueprintModeChangeInteractor) {
        EnterBlueprintMode(true);
        m_blueprintModeChangeInteractor = 0;
    }
}

void BlueprintInteractor::BlueprintNotifyQuittingBuildbuy()
{
    if (m_blueprintMode) {
        g_heightFade.SetCeilingForceInvisible(false);
        m_lastBlueprintMode = 0;
        m_blueprintMode = 0;
        m_blueprintModeChangeInteractor = 0;
    }
}

}
