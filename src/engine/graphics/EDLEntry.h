#ifndef ENGINE_GRAPHICS_EDLENTRY_H
#define ENGINE_GRAPHICS_EDLENTRY_H

#include "common/EVec2.h"
#include "common/EVec4.h"
#include "common/TRect.h"

// The commands ERC records, named after the method that writes each. The numbers are the PS2's.
enum EDLCommand {
    EDL_TriStrip = 0x00,
    EDL_SpriteList = 0x05,
    EDL_DisplayList = 0x06,
    EDL_Connect = 0x07, // goes on at another block of entries
    EDL_Terminate = 0x08,
    EDL_Viewport = 0x09,
    EDL_Scissor = 0x0B,
    EDL_ModelMatrixList = 0x0C,
    EDL_ViewMatrix = 0x0D,
    EDL_ProjectionMatrix = 0x0E,
    EDL_WindowMatrix = 0x0F,
    EDL_TextureMatrix = 0x10,
    EDL_Texture = 0x11,
    EDL_EnableGeometryModes = 0x12,
    EDL_DisableGeometryModes = 0x13,
    EDL_SetGeometryModes = 0x14,
    EDL_EnableRasterModes = 0x15,
    EDL_DisableRasterModes = 0x16,
    EDL_SetRasterModes = 0x17,
    EDL_Lights = 0x18,
    EDL_LineList = 0x1A,
    EDL_LineStrip = 0x1B,
    EDL_SaveState = 0x1C,
    EDL_RestoreState = 0x1D,
    EDL_CallbackArguments = 0x1E,
    EDL_Callback = 0x1F,
    EDL_Rect = 0x21,
    EDL_ModelMatrixIds = 0x22,
    EDL_Material = 0x23,
    EDL_RecalcMatrices = 0x25,
    EDL_Debug = 0x26,
    EDL_SetMipMap = 0x27,
    EDL_GeometrySetup = 0x28,
    EDL_DirectRect = 0x29,
    EDL_TriStripArrays = 0x2A,
    EDL_ZTest = 0x2B,
    EDL_AlphaTest = 0x2C,
    EDL_RenderSurface = 0x2D,
    EDL_Vertex = 0x2E,
    EDL_TriIndexed = 0x2F,
    EDL_SaveImageData = 0x30,
    EDL_PointListArrays = 0x31,
    EDL_SpriteListArrays = 0x32,
    EDL_SetCombineMode = 0x33,
    EDL_SetBlendMode = 0x34,
    EDL_Noop = 0x35,
    EDL_ClipRect = 0x36,
    EDL_MovieFrame = 0x37,
    EDL_TriStripShortArrays = 0x38,
    EDL_RectList = 0x3A,
    EDL_RectListRot = 0x3B,
    EDL_ParticleList = 0x3C,
    EDL_ParticleListRot = 0x3D,
    EDL_LineStreakList = 0x3E,
    EDL_SetAlpha = 0x3F,
    EDL_CopyScreenToTexture = 0x40,
    EDL_Stencil = 0x41
};

// Wii: EDLEntry, one command of a display list. A longer command goes on over the next entries,
// as the structs below do.
struct EDLEntry {
    u8 mCommand; // 0x0
    u8 mArg1;    // 0x1
    union {      // 0x2
        u16 mCount;
        struct {
            u8 mArg2;
            u8 mArg3;
        } mArgs;
    };
    union { // 0x4
        u32 mValue;
        void *mData;
        f32 mFloat;
        u8 mBytes[4];
    };
};

struct EDLClipRect : public EDLEntry {
    TRect<f32> mRect; // 0x8
};

struct EDLArrays : public EDLEntry {
    const void *mPositions; // 0x08
    const void *mUvs;       // 0x0C
    const void *mColors;    // 0x10
    const void *mNormals;   // 0x14
    const void *mMatrixIds; // 0x18
    int mId;                // 0x1C
};

struct EDLRect : public EDLEntry {
    EVec2 mPos;   // 0x08
    EVec2 mSize;  // 0x10
    EVec2 mUv0;   // 0x18
    EVec2 mUv1;   // 0x20
    EVec4 mColor; // 0x28
    f32 mDepth;   // 0x38
};

struct EDLDirectRect : public EDLEntry {
    EVec2 mPos;   // 0x08
    EVec2 mSize;  // 0x10
    EVec4 mColor; // 0x18
    f32 mDepth;   // 0x28
};

struct EDLRectList : public EDLEntry {
    EVec4 mColor; // 0x08
    f32 mDepth;   // 0x18
};

struct EDLLineStreaks : public EDLEntry {
    EVec4 mColors[2]; // 0x08
};

struct EDLCopyScreen : public EDLEntry {
    int mZ;   // 0x08
    int mY;   // 0x0C
    int mW;   // 0x10
    int mX;   // 0x14
    int mToX; // 0x18
    int mToY; // 0x1C
};

#endif
