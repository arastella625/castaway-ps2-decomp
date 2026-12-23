#include "game/level/SequenceManager.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIAUDIO.h"

// The two functions with a jump table each, in the game's order, so the file holds nothing else
// (see rebuild/README.md). Each call shows the next slide: who is in it, and its sound. Past the
// last one the sequence is over and a dialog asks what next.
void SequenceManager::AdvanceCatamaranSequence()
{
    switch (mCatamaranSlide) {
    case 0:
        mCatamaranSlide = 1;
        SetupInitialSequenceStage();
        if (mCatamaran)
            mCatamaran->mAnim.Controller()->SetTrackAnim((eTrackFlags)1, 0xCE3B10F7, 0, 0.0f, 0);
        mRenderManager.SetSimRenderToggle(0, true);
        PositionCatamaranForNewSlide();
        UIAUDIO::Instance()->PlaySound(kCatSamples[1]);
        break;
    case 1:
        mCatamaranSlide = 2;
        PositionCatamaranForNewSlide();
        if (mCatamaran)
            mCatamaran->mAnim.Controller()->SetTrackAnim((eTrackFlags)1, 0xA0D5849E, 0, 0.0f, 0);
        mRenderManager.SetSimRenderToggle(0, true);
        mRenderManager.SetSimRenderToggle(1, true);
        mRenderManager.SetSimRenderToggle(2, true);
        mRenderManager.SetSimRenderToggle(3, true);
        mRenderManager.SetSimRenderToggle(4, true);
        mRenderManager.SetSimRenderToggle(5, true);
        UIAUDIO::Instance()->PlaySound(kCatSamples[2]);
        break;
    case 2:
        mCatamaranSlide = 3;
        UIAUDIO::Instance()->PlaySound(kCatSamples[3]);
        break;
    case 3:
        mCatamaranSlide = 4;
        mRenderManager.SetSimRenderToggle(0, true);
        mRenderManager.SetSimRenderToggle(1, true);
        mRenderManager.SetSimRenderToggle(2, true);
        mRenderManager.SetSimRenderToggle(3, true);
        mRenderManager.SetSimRenderToggle(4, true);
        mRenderManager.SetSimRenderToggle(5, true);
        UIAUDIO::Instance()->PlaySound(kCatSamples[4]);
        break;
    case 4:
        mCatamaranSlide = 5;
        mRenderManager.SetSimRenderToggle(0, true);
        UIAUDIO::Instance()->PlaySound(kCatSamples[5]);
        break;
    case 5:
        mCatamaranSlide = 6;
        mRenderManager.SetSimRenderToggle(0, true);
        PositionCommonModelsForNewSlide();
        UIAUDIO::Instance()->PlaySound(kCatSamples[6]);
        break;
    case 6:
    default:
        mSequenceType = 0;
        SpawnYesNoDialog(kDialogNavSequenceOver, _globals.GetNewUIString("the_end_boat", 0), kNoTitle, 1, 0);
        break;
    }
}

void SequenceManager::AdvanceRadioRescueSequence()
{
    switch (mRadioSlide) {
    case 0:
        mRadioSlide = 1;
        SetupInitialSequenceStage();
        UIAUDIO::Instance()->PlaySound(kRadioSamples[1]);
        break;
    case 1:
        mRadioSlide = 2;
        UIAUDIO::Instance()->PlaySound(kRadioSamples[2]);
        break;
    case 2:
        mRadioSlide = 3;
        mRenderManager.SetSimRenderToggle(0, true);
        UIAUDIO::Instance()->PlaySound(kRadioSamples[3]);
        break;
    case 3:
        mRadioSlide = 4;
        mRenderManager.SetSimRenderToggle(0, true);
        mRenderManager.SetSimRenderToggle(1, true);
        mRenderManager.SetSimRenderToggle(2, true);
        mRenderManager.SetSimRenderToggle(3, true);
        mRenderManager.SetSimRenderToggle(4, true);
        mRenderManager.SetSimRenderToggle(5, true);
        UIAUDIO::Instance()->PlaySound(kRadioSamples[4]);
        break;
    case 4:
        mRadioSlide = 5;
        mRenderManager.SetSimRenderToggle(0, true);
        UIAUDIO::Instance()->PlaySound(kRadioSamples[5]);
        break;
    case 5:
        mRadioSlide = 6;
        mRenderManager.SetSimRenderToggle(0, true);
        PositionCommonModelsForNewSlide();
        UIAUDIO::Instance()->PlaySound(kRadioSamples[6]);
        break;
    case 6:
    default:
        mSequenceType = 0;
        SpawnYesNoDialog(kDialogNavSequenceOver, _globals.GetNewUIString("the_end_radio", 0), kNoTitle, 1, 0);
        break;
    }
}
