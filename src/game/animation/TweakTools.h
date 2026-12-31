#ifndef GAME_ANIMATION_TWEAKTOOLS_H
#define GAME_ANIMATION_TWEAKTOOLS_H

#include "common/types.h"

// Wii: the debug tweak tools' tuning values, static members that the game reads where they are.
// On PS2 they are initialised data in the same order as the Wii's (PS2 = Wii's address mapped
// by the neighbours that match). Only what decompiled code reads is declared.
// Wii's names, by SimsCameraParameters' constructor and ESimsCam::Reset. The PS2 constructor reads
// 0x49AF38 and 0x49AF3C where the Wii has the two for the pet plaza.
class TerrainCameraTweakTool {
public:
    static f32 kHomeLotSimCamMinZoomForHeightOffset; // 0x49AF28
    static f32 kZoomBasedHeightOffset; // 0x49AF2C
    static f32 kHomeLotSimCamMinZoom; // 0x49AF30  5.0
    static f32 kHomeLotSimCamMaxZoom; // 0x49AF34  20.0
    static f32 kPetPlazaLotPetCamMinZoom; // 0x49AF38
    static f32 kPetPlazaLotPetCamMaxZoom; // 0x49AF3C
    static f32 kHomeLotPetCamMinZoom; // 0x49AF40
    static f32 kHomeLotPetCamMaxZoom; // 0x49AF44
    static f32 kTiltForLandStiffness;    // 0x49AF50
    static f32 kMinimumInterpStiffness;  // 0x49AF54
    static f32 kMinimumCameraHeight;     // 0x49AF58
    static f32 kMinimumTilt;             // 0x49AF60  degrees
    static f32 kMaximumTilt;             // 0x49AF64
};

class WaterCameraTweakTool {
public:
    static f32 s_minShallowWaterTilt; // 0x49AF10
    static f32 s_heightWaterOffset; // 0x49AF1C  Wii's name, by IsSimOnWater
};

class DirectControlTweakTool {
public:
    static f32 kFreeMoveRunVelocity;     // 0x4A78D4  60.8
    static f32 kFreeMoveWalkVelocity;    // 0x4A78D8  28.8
    static f32 kTurnRateInPlace;         // 0x4A78DC  anim state 12's turn rate; our name
    static f32 kTurnRateMoving;          // 0x4A78E0  states 13 and 14's; our name
    static f32 kRoutingSidestepVelocity; // 0x4A78E4  24.0
    // Wii's names. Where in the sidestep clip the Sim starts and stops moving.
    static f32 kSidestepStartMotionTrackPos; // 0x4A78E8
    static f32 kSidestepStopMotionTrackPos;  // 0x4A78EC
    static f32 kCameraZoomVelocityFactor;    // 0x4A78F0  Wii's name, by handleFreeMoveWalkRunAnimation
    static f32 s_simRadius;                  // 0x4A78F4  Wii's name, by CheckCollision
};

class BlendingTweakTool {
public:
    static f32 kExitIdleOverlayBlend; // 0x4A78A0  0.4
    static f32 kDefaultBlendTime;     // 0x4A78A4  0.2; Wii's name, by handleRunStopAnimation
    static f32 kBlendToDefaultIdle;   // 0x4A78A8  Wii's name, by StartDefaultIdle
    static f32 kWalkRunBlendTime;     // 0x4A78AC  0.1
    static f32 kTurnToIdleBlendTime;  // 0x4A78B0  Wii's name, by handleIdleAnimation
    static f32 kIdleToSkillBlendTime; // 0x4A78B4  Wii's name, by startSkill
    static f32 kTurnToTurnBlendTime;  // 0x4A78BC  Wii's names, both by handleTurnAnimation
    static f32 kOtherToTurnBlendTime; // 0x4A78C0
    static f32 kSidestepBlendTime;    // 0x4A78C4  Wii's name, by handleSidestepAnimation
    static f32 kAwarenessBlendTime;   // 0x4A78C8  Wii's name, by StopPassiveInfluenceAnimation
    static f32 kCarryBlendTime;       // 0x4A78CC  Wii's name, by endAutoCarry
    static f32 kFastRemoveBlendTime;  // 0x4A78D0  0.1
};

class AwarenessTweakTool {
public:
    // Wii's names, by the functions that read them.
    // Const: GetFirstNodeRotation's loop stores through a pointer, and the load still leaves the loop.
    static const f32 kAwarenessAngleTurnRate;     // 0x4A7878
    static f32 kAwarenessLookupDelay; // 0x4A787C  5.0
    static f32 kInfluenceTileDistance;            // 0x4A7880
    static f32 kAwarenessMaxAllowableAngle;       // 0x4A7884
    static f32 kAwarenessMaxAllowableLookupAngle; // 0x4A788C
    static f32 kTimeBetweenHungerAnims;           // 0x4A7898
};

class MiscTweakTool {
public:
    static int kReselectIdleCount;       // 0x4A78F8  Wii's name, by selectRandomIdle
    // Wii's names, by selectIdleOverlay: percentages.
    static int kIdleOverlayChance;       // 0x4A78FC
    static int kIdleOverlayOneChance;    // 0x4A7900
    static int kIdleOverlayTwoChance;    // 0x4A7904
    static int kIdleOverlayThreeChance;  // 0x4A7908
    static int kIdleOverlayFourChance;   // 0x4A790C
    static int kIdleOverlayFiveChance;   // 0x4A7910
    static f32 kLowMotiveValue;          // 0x4A7914  -85
    static f32 kImpatientWaitTime;       // 0x4A7918  Wii's name, by handleIdleAnimation
    static f32 kTrackScale;              // 0x4A791C  0.485
    static f32 kSimMoveWalkVelocity;     // 0x4A7928  28.8
    static f32 kSimMoveRunVelocity;      // 0x4A792C  60.8
};

#endif
