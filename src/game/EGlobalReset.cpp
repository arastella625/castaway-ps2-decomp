#include "common/EGlobal.h"
#include "base/core/EContainerStream.h"
#include "engine/effects/FrameEffectsManager.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/utility/EVibrate.h"
#include "game/AptViewer.h"
#include "game/CameraDirector.h"
#include "game/ECheats.h"
#include "game/EHouse.h"
#include "game/EPictureInPicture.h"
#include "game/ESims3DHead.h"
#include "game/ESpriteRender.h"
#include "game/ESpriteRenderInline.h"
#include "game/GameData.h"
#include "game/ISimsObjectModel.h"
#include "game/UIDB.h"
#include "game/simulator/core/EdithDialogPrimitive.h"
#include "game/simulator/core/SyncAudio.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIAUDIOTarget.h"
#include "game/ui/core/UIAnalog.h"
#include "game/ui/core/UIButtonImages.h"
#include "game/ui/core/UIDBTarget.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIRouter.h"
#include "game/ui/core/UITables.h"
#include "game/ui/targets/s2c/G2DTarget.h"

// Wii: ECheats::Reset and the two destructors below are functions; PS2 inlines them here.
static inline void ResetCheats(ECheats *cheats)
{
    cheats->WriteCheatsFile();
    cheats->EmptyLookupList();
}

inline ECheats::~ECheats()
{
    DisableCheats();
    EmptyLookupList();
    for (int i = 0; i < 64; i++)
        resetHash(i);
}

inline ESpriteRenderMan::~ESpriteRenderMan()
{
    ((TNodeList<ESpriteRender *> *)this)->DeleteAll();
}

inline CameraDirector::~CameraDirector()
{
    mCamera = 0;
    mAnimator.Shutdown();
    mFrameEffects->Shutdown();
    delete mFrameEffects;
    mFrameEffects = 0;
    Reset();
}

// Wii: each singleton's own Shutdown.
#define SHUTDOWN_SINGLETON(type)  \
    if (type::s_pInstance) {      \
        delete type::s_pInstance; \
        type::s_pInstance = 0;    \
    }

void EGlobal::Reset()
{
    mCam = 0;
    RELEASE_REF(*(EResource **)&field_0x194);
    RELEASE_REF(*(EResource **)&mGameQuickdata);
    RELEASE_REF(*(EResource **)&casQuickdata);
    RELEASE_REF(*(EResource **)&mLevelQuickdata);
    RELEASE_REF(*(EResource **)&field_0x1a0[0]);
    RELEASE_REF(*(EResource **)&mSpriteQuickdata);
    RELEASE_REF(*(EResource **)&field_0x1a0[4]);
    RELEASE_REF(*(EResource **)&mDefaultShader);
    RELEASE_REF(*(EResource **)&field_0x1b4[0]);
    RELEASE_REF(*(EResource **)&mFont);
    RELEASE_REF(*(EResource **)&field_0x1bc[0]);
    if (_datasetman.GetRef(0x5012E600))
        _datasetman.EResourceManager::DelRef(0x5012E600u, 1);
    RELEASE_REF(ISimsObjectModel::m_pWhiteShader);
    if (mCheats) {
        ResetCheats(mCheats);
        delete mCheats;
        mCheats = 0;
    }
    if (mVibrate) {
        if (mVibrate->IsPadReady(0))
            mVibrate->TurnOff(0);
        if (mVibrate->IsPadReady(1))
            mVibrate->TurnOff(1);
        mVibrate->Disable();
        delete mVibrate;
        mVibrate = 0;
    }
    delete mPictureInPicture;
    mPictureInPicture = 0;
    delete mHouse;
    mHouse = 0;
    delete mSpriteRenderMan;
    mSpriteRenderMan = 0;
    delete mOptionsRecon;
    mOptionsRecon = 0;
    delete mCameraDirector;
    mCameraDirector = 0;
    ESims3DHead::ResetShaders();
    field_0x47c = 0;
    field_0x480 = 0;
    delete mEdithDialog;
    mEdithDialog = 0;
    delete mG2D;
    mG2D = 0;
    delete mAnalog;
    mAnalog = 0;
    delete mAudioTarget;
    mAudioTarget = 0;
    delete mDatabaseTarget;
    mDatabaseTarget = 0;
    delete mQuickdataTarget;
    mQuickdataTarget = 0;
    delete mRouter;
    mRouter = 0;
    delete _gd.field_0x58;
    _gd.field_0x58 = 0;
    delete _gd.field_0x64;
    _gd.field_0x64 = 0;
    delete _gd.field_0x68;
    _gd.field_0x68 = 0;
    CURTarget::Shutdown();
    UIButtonImages::Shutdown();
    UIDB::UIDBShutdown();
    SHUTDOWN_SINGLETON(SyncAudio);
    SHUTDOWN_SINGLETON(UIAMBIENT);
    SHUTDOWN_SINGLETON(UIUserDrawCBTable);
    SHUTDOWN_SINGLETON(UIAUDIO);
    SHUTDOWN_SINGLETON(UI3D);
    SHUTDOWN_SINGLETON(UI2D);
    SHUTDOWN_SINGLETON(UIDrawTable);
    SHUTDOWN_SINGLETON(UIUpdateTable);
    SHUTDOWN_SINGLETON(SetVariableCommandTable);
    SHUTDOWN_SINGLETON(GetVariableCommandTable);
    if (mAptViewer) {
        delete mAptViewer;
        mAptViewer = 0;
    }
}
