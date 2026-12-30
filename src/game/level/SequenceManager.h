#ifndef GAME_LEVEL_SEQUENCEMANAGER_H
#define GAME_LEVEL_SEQUENCEMANAGER_H

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/ui/core/CommandTable.h"
#include "game/cas/Fader.h"
#include "game/SimCache.h"
#include "game/level/EMidLotInstance.h"
#include "game/ui/targets/tsc6/EndGameCreditsManager.h"

// Wii: SequenceManager, which plays the scripted sequences (the end credits among them) with
// their background models. One instance, made on first use: GetSingleton allocates 0x4B8
// bytes (the Wii 0x4A4). The fields are from StartSequence and EndCredits, which match the
// Wii's order of work; the Wii puts a Fader at +0x10 and a CachedSimRenderManager at +0x20.
class SequenceManager {
public:
    // Wii: SequenceManager::eSequenceType; 2 also loads the catamaran model.
    typedef int eSequenceType;

    enum { kCatamaranSequence = 2, kRadioRescueSequence = 3 }; // names ours
    enum { kNumSlides = 7, kNumBackgrounds = 2, kNumSims = CachedSimRenderManager::kNumSims };
    // Wii: eAssetIndex, the place of each resource in a model's table of three.
    enum eAssetIndex { kAssetCharacter, kAssetModel, kAssetAnim };
    // Wii: eCommonModels, the props every slide shares.
    enum eCommonModels { kNumCommonModels = 7 };
    // Wii: eDialogNavOptions, what a yes does. DialogYesNoSelectionCallback acts only on 1.
    enum eDialogNavOptions { kDialogNavSequenceOver = 1 }; // name ours

    eSequenceType mSequenceType; // 0x00  StartSequence does nothing unless it is 0
    f32 mSlideTime;              // 0x04  UpdateSequence adds the frame's seconds. Name ours
    int mCatamaranSlide;         // 0x08  Name ours
    int mRadioSlide;             // 0x0c  Name ours
    Fader mFader;                // 0x10  Wii +0x10; StartSequence activates it
    CachedSimRenderManager mRenderManager; // 0x20  Wii +0x20
    UIDialog mDialog;            // 0x54  Wii +0x40
    int field_0xe8;              // 0xe8  Wii +0xE0: the dialog callback acts only when it is 1
    EndGameCreditsManager mCredits; // 0xec  Wii +0xE4
    u8 pad_0x178[4];
    // One of each for the two background caches. Names ours.
    EResource *mBackgroundModels[kNumBackgrounds];     // 0x17c Wii +0x190
    EResource *mBackgroundCharacters[kNumBackgrounds]; // 0x184 Wii +0x198
    EResource *mBackgroundAnims[kNumBackgrounds];      // 0x18c Wii +0x1A0
    MidLotObject mBackgroundObjects[kNumBackgrounds];  // 0x194 Wii +0x1A8
    EMidLotInstance *mBackgrounds[kNumBackgrounds];    // 0x20c Wii +0x220
    int mBackgroundCache;        // 0x214 Wii +0x228: which of two background caches is current
    bool mNeedBackground;        // 0x218 Wii +0x22C: LoadBackgroundModel clears it. Name ours
    bool mBackgroundLoading[kNumBackgrounds]; // 0x21c Wii +0x22D. Name ours
    EResource *mCatamaranModel;     // 0x224
    EResource *mCatamaranCharacter; // 0x228
    EResource *mCatamaranAnim;      // 0x22c
    MidLotObject mCatamaranObject;  // 0x230
    EMidLotInstance *mCatamaran;    // 0x26c Wii +0x278. Name ours
    bool mNeedCatamaran;            // 0x270 Wii +0x27C
    bool mCatamaranLoading;         // 0x274 Wii +0x27D
    EResource *mCommonModels[kNumCommonModels];     // 0x278
    EResource *mCommonCharacters[kNumCommonModels]; // 0x294
    EResource *mCommonAnims[kNumCommonModels];      // 0x2b0
    MidLotObject mCommonObjects[kNumCommonModels];  // 0x2cc
    EMidLotInstance *mCommon[kNumCommonModels];     // 0x470 Wii +0x478
    bool mNeedCommon;                               // 0x48c Wii +0x494
    bool mCommonLoading[kNumCommonModels];          // 0x490
    u32 mButtonFilter;           // 0x4ac Wii +0x49C; the controller filter the sequence holds
    int field_0x4b0;             // 0x4b0 Wii +0x4A0, a byte: UpdateSequenceManager does nothing while set
    bool mStaticCamera;          // 0x4b4 Wii +0x4A1: the camera is in mode 5. Name ours

    SequenceManager();             // 0x18E018
    static SequenceManager *GetSingleton();
    void StartSequence(eSequenceType type);
    void EndCredits();
    // Called by StartSequence at the Wii's places for these names.
    void LoadBackgroundModel(u32 a);   // 0x18F440
    void LoadCatamaranModel();         // 0x18F930
    void ReleaseAllBackgroundModels(); // 0x198008
    void LoadAllCommonModels();        // 0x198638
    void SwapBackgroundCache();
    void UpdateSequenceManager(f32 seconds);              // 0x18E370
    void UpdateSequence(eSequenceType type, f32 seconds); // 0x197788
    void AdvanceSequence(eSequenceType type);             // 0x197818
    void AdvanceCatamaranSequence();                      // 0x18E588
    void AdvanceRadioRescueSequence();                    // 0x18E918
    void SetUpCameraForCurrentStage();                    // 0x1978E0
    f32 GetCurrentSlideDuration();                        // 0x197998
    EVec3 GetCurrentSlideCameraLookAt();                  // 0x18EBE8
    EVec3 GetCurrentSlideCameraPos();                     // 0x18ECD8
    void PositionsSimsForCurrent();                       // 0x1979F8
    void PositionsSimsForCatamaranSequence();             // 0x197AA0
    void PositionsSimsForRadioSequence();                 // 0x197BC8
    void AnimateSimsForCurrent();                         // 0x197CC8
    void AnimateSimsForCatamaranSequence();               // 0x197D18
    void AnimateSimsForRadioSequence();                   // 0x197D98
    void GetSimOrientationForBoneRendering(u32 sim, EMat4 &mat); // 0x197A48
    void DialogYesNoSelectionCallback(int selection);     // 0x197EB8
    void SetupInitialSequenceStage();                     // 0x18FE50
    void CheckStartFade(f32 seconds);                     // 0x198350
    u32 GetCatBackgroundResourceID(u32 slide, eAssetIndex asset);   // 0x1981C8
    u32 GetRadioBackgroundResourceID(u32 slide, eAssetIndex asset); // 0x198280
    u32 GetCommonModelResourceID(eCommonModels model, eAssetIndex asset); // 0x198978
    bool IsBackgroundModelLoaded(u32 cache);              // 0x18F2C0
    void ReleaseBackgroundModel(u32 cache);               // 0x18F718
    void PositionBackgroundModel(u32 cache);              // 0x198100
    void UpdateBackgroundObjectForCurrentSlide();         // 0x1980A0
    bool IsCatamaranModelLoaded();                        // 0x18F810
    void ReleaseCatamaranModel();                         // 0x198400
    void PositionCatamaranForNewSlide();                  // 0x1984D8
    bool IsCommonModelLoaded(eCommonModels model);        // 0x18FA50
    void LoadCommonModel(eCommonModels model);            // 0x18FBB0
    void ReleaseCommonModel(eCommonModels model);         // 0x18FD58
    void SetCommonModelShaderState(eCommonModels model);  // 0x198698
    void PositionCommonModelsForNewSlide();               // 0x1986D8
    bool AreCommonModelsLoaded();                         // 0x1985C8  Wii's names, all four
    void UpdateCommonModels();                            // 0x1987E8
    void RenderCommonModels(class ERC *erc);              // 0x1988D8
    void RenderSequence(class ERC *erc);                  // 0x18EDC8
    // Asks a yes/no question; without a callback the answer goes to DialogYesNoSelectionCallback.
    void SpawnYesNoDialog(eDialogNavOptions nav, const u16 *text, const u16 *title, int selected,
                          CBFunctor1<int> *callback);     // 0x18F048
    // Wii keeps it as a function; PS2 inlines it.
    const EVec3 &GetCurrentOffset()
    {
        if (mSequenceType == kCatamaranSequence && mCatamaranSlide == 2)
            return kCatamaranOffset;
        return kDefaultOffset;
    }
    // Wii keeps it as a function; PS2 inlines it. 0 past the last slide.
    u32 GetNextSlideBackground(eAssetIndex asset)
    {
        u32 slide;
        switch (mSequenceType) {
        case kCatamaranSequence:
            slide = mCatamaranSlide + 1;
            if (slide < kNumSlides + 1)
                return GetCatBackgroundResourceID(slide, asset);
            return 0;
        case kRadioRescueSequence:
            slide = mRadioSlide + 1;
            if (slide < kNumSlides + 1)
                return GetRadioBackgroundResourceID(slide, asset);
            return 0;
        }
        return 0;
    }
    void SetBackgroundShaderState(u32 cache); // 0x198060
    void SetCatmaranShaderState();            // 0x1984A0  the game's spelling

    static SequenceManager *s_pSequenceManager; // 0x4922A0
    // Wii's names for the tables. Every slide's places get the current offset added.
    static const f32 kCatDuration[];                 // 0x4B1C88  seconds
    static const f32 kRadioDuration[];               // 0x4B1E70
    static const EVec3 kDefaultStageCameraLookAt;    // 0x50BB00
    static const EVec3 kDefaultStageCameraPos;       // 0x50BB10
    static const EVec3 kDefaultOffset;               // 0x50BB30
    static const EVec3 kCatamaranOffset;             // 0x50BB40
    static const EVec3 kCatSequenceSimLocs[kNumSlides][kNumSims];   // 0x50BB50
    static const EVec3 kCatCameraLookAt[kNumSlides];                // 0x50BD48
    static const EVec3 kCatCameraPos[kNumSlides];                   // 0x50BDA0
    static const EVec3 kCatamaranLocator;                           // 0x50BDF8
    static const EVec3 kRadioSequenceSimLocs[kNumSlides][kNumSims]; // 0x50BE08
    static const EVec3 kRadioCameraLookAt[kNumSlides];              // 0x50C000
    static const EVec3 kRadioCameraPos[kNumSlides];                 // 0x50C058
    static const char *kCatSequenceSimAnimations[kNumSlides][kNumSims];   // 0x492150
    static const char *kRadioSequenceSimAnimations[kNumSlides][kNumSims]; // 0x4921F8
    static const u32 kCatSamples[kNumSlides];   // 0x4B1E50  Wii's names: a slide's sound
    static const u32 kRadioSamples[kNumSlides]; // 0x4B1F10
    static const u16 kNoTitle[];                // 0x4B1B00  empty. Name ours
    // Resource ids by slide (or prop) and eAssetIndex, three words each, 16 bytes apart on PS2.
    // Names ours; the Wii has them unnamed, 12 bytes apart.
    static const u32 kCatBackground0[];        // 0x4B1DE0
    static const u32 kCatBackground1[];        // 0x4B1DF0
    static const u32 kCatBackground2[];        // 0x4B1E00
    static const u32 kCatBackground3[];        // 0x4B1E10
    static const u32 kCatBackground4[];        // 0x4B1E20
    static const u32 kCatBackground5[];        // 0x4B1E30
    static const u32 kCatBackground6[];        // 0x4B1E40
    static const u32 kRadioBackground0[];      // 0x4B1EA0
    static const u32 kRadioBackground1[];      // 0x4B1EB0
    static const u32 kRadioBackground2[];      // 0x4B1EC0
    static const u32 kRadioBackground3[];      // 0x4B1ED0
    static const u32 kRadioBackground4[];      // 0x4B1EE0
    static const u32 kRadioBackground5[];      // 0x4B1EF0
    static const u32 kRadioBackground6[];      // 0x4B1F00
    static const u32 kCommonModel0[];          // 0x4B1F30
    static const u32 kCommonModel1[];          // 0x4B1F40
    static const u32 kCommonModel2[];          // 0x4B1F50
    static const u32 kCommonModel3[];          // 0x4B1F60
    static const u32 kCommonModel4[];          // 0x4B1F70
    static const u32 kCommonModel5[];          // 0x4B1F80
    static const u32 kCommonModel6[];          // 0x4B1F90
};

#endif
