#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"

// Runs the game camera, then puts back the director the globals had before.
void CameraManager::Update() const
{
    CameraDirector *director = _globals.field_0x190;
    if (mCamera) {
        _globals.SetCameraDirector(_globals.mCameraDirector);
        mCamera->Update();
        _globals.mCameraAngle = mCamera->GetRotAng();
    }
    _globals.SetCameraDirector(director);
}

void CameraManager::SetCamera(ESimsCam *camera)
{
    mCamera = camera;
}
