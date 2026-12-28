#include "common/EGlobal.h"
#include "common/EString.h"
#include "game/ISimsObjectModel.h"

extern "C" void *memset(void *dest, int value, unsigned int size); // 0x47C480
// The game calls strcpy for these literals, where the compiler would copy the bytes in place; an
// inline function between keeps the call. Name ours.
static inline void CopyString(char *to, const char *from)
{
    strcpy(to, from);
}

extern const u16 *const _pEmptyString; // 0x4DC028

// The order of the stores is the Wii's. The game state starts at 0, and the string at 0x478
// is a member with a constructor there; the header keeps it as padding.
EGlobal::EGlobal() : mGameStateId(0)
{
    ((EString *)&field_0x474[4])->SetToNull();
    _emptyString.entry = (const ELocEntry *)&_pEmptyString;
    mCam = 0;
    mPlayerPerson = 0;
    field_0x170[0] = 0;
    field_0x170[1] = 0;
    mHouse = 0;
    field_0x164 = 0;
    *(int *)field_0x194 = 0;
    mGameQuickdata = 0;
    *(int *)field_0x1a0 = 0;
    mDefaultShader = 0;
    *(int *)field_0x1b4 = 0;
    mFont = 0;
    *(int *)field_0x1bc = 0;
    mSpriteRenderMan = 0;
    mPictureInPicture = 0;
    mVibrate = 0;
    mCheats = 0;
    mCameraDirector = 0;
    *(int *)&field_0x4a8[12] = 0;
    mFastForwardEnable = 1;
    mPlayerCheats = 0;
    mOptionsRecon = 0;
    *(int *)&field_0x1a0[4] = 0;
    mSpriteQuickdata = 0;
    casQuickdata = 0;
    mLevelQuickdata = 0;
    *(int *)field_0x1fc = 0;
    mTransitionType = 0;
    mPreviousLot = 0;
    mHutTransparency = 0;
    memset(mEORCheats, 0, 600);
    CopyString((char *)mEORCheats, "cdrom0:\\SLUS_212.65;1");
    CopyString((char *)mEORCheats + 0x20, "1.00");
    CopyString((char *)mEORCheats + 0x28, "NTSC");
    CopyString((char *)mEORCheats + 0x30, "NICHDD");
    CopyString((char *)&mCheatVersion, "1.05");
    mOverrideNghTutorialStage = 255;
    mOverrideNghTutorialHouse = 255;
    mEnableDisplayAnimNames = false;
    mEnableAnimPreloadChecks = false;
    mDontCheckSavegameVersion = false;
    mEnable3dWallFade = true;
    mDisplayPerformanceMetrics = false;
    mDisplayTextBoundaries = false;
    mDisplayMotiveValues = false;
    mDisableEdithDialogs = false;
    mEnableModalDialogTimeout = false;
    mDisableObjectHighlighting = false;
    mEnableAllLotsOnMap = false;
    mEnableCharacterDiagnostics = false;
    mEnableUnevenTerrain = true;
    mEnableIK = false;
    mDisableAdditionalRaycasting = false;
    mEnableMidlotFadeFlags = false;
    mMuxWin32EmulatesXboxButtons = false;
    mMuxWin32EmulatesNgcButtons = false;
    mMuxWin32EmulatesPs2AsiaButtons = false;
    mEnableFlashBoundingBoxes = false;
    mEnableFlashDebugMessages = false;
    mEnableAptDebugger = false;
    mEnableHddSupport = true;
    mSkipToLot = 255;
    mWantsAndFearsLogAutocapture = false;
    mEnableFreeItems = false;
    mShowSelectorNames = false;
    mEnableClothingCatalog = false;
    field_0x414 = 0;
    mIgnoreDamage = false;
    *(int *)field_0x418 = 0;
    *(int *)field_0x420 = 0;
    mEnableNewMainMenu = false;
    mEnableBuildPastFireCode = false;
    mSkipAssertWaitForButton = false;
    mDefaultVibrationOff = false;
    mSequenceLots = false;
    *(f32 *)&mSequenceLotsMinSec = 60.0f;
    *(f32 *)&mSequenceLotsMaxSec = 540.0f;
    mSequenceLotsFF = false;
    mForceAutoSkinChange = false;
    mShowMissingAssets = false;
    mEnableOverride = true;
    mEnableAllInteractors = false;
    mDisablePetWantsBalloons = false;
    mEnablePlayerSelectablePets = false;
    mEnableDefaultAsMale = false;
    mEnableSimNpcEditing = false;
    mEnableCasIconEditing = false;
    mEnableCasExtraDebugInfo = false;
    mDisableShowerCurtain = false;
    useGameStateTextures = 0;
    mEnableCasTweakUI = false;
    mEnableCas = false;
    mDisableSlideShow = false;
    mEnableSound = true;
    mForceSyncHeadRevisionQdata = true;
    mSkipStartupMovies = false;
    mSkipIntroMovie = true;
    mSkipMaxisLogo = false;
    mSkipStartScreen = false;
    mSkipLotIntro = false;
    mJuiceDisable = false;
    mDisablePassiveInfluence = false;
    mDisablePIMFJH = false;
    mDisablePIAllButMFJH = false;
    mMotiveDeltaLogging = false;
    mShowFireCodeValues = false;
    *(int *)field_0x474 = 0;
    field_0x47c = 0;
    field_0x480 = 0;
    field_0x488 = 1;
    field_0x48c = 0;
    mTransitionLot = 0;
    mTransitionID = 0;
    field_0x494 = 0;
    *(int *)&field_0x498[4] = 0;
    ISimsObjectModel::m_pWhiteShader = 0;
    *(int *)field_0x498 = 0;
    mListenFlag = 1;
    field_0x4a0 = 0;
    *(int *)&field_0x4a8[4] = 0;
    *(int *)&field_0x4a8[8] = 0;
    mAptViewer = 0;
    *(int *)&field_0x1d4[4] = 0;
    *(int *)&field_0x1d4[8] = 0;
    mRouter = 0;
    *(int *)field_0x1e4 = 0;
    *(int *)&field_0x1e4[4] = 0;
    mG2D = 0;
    *(int *)field_0x1f4 = 0;
    field_0x470 = 0;
    mCasMode = 0;
    field_0x4b8 = 0;
    mTransitioningNeighbor = 0;
    field_0x4c4 = 0;
    pad_0x4bc = 0;
    field_0x4c0 = 0;
}
