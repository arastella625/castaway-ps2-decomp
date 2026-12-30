#include "game/ESpriteRenderInline.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"

extern "C" void *memset(void *to, int value, unsigned int size);
extern "C" void *memcpy(void *to, const void *from, unsigned int size);

// What ERC::ParticleListInfo takes: how the particles after it are drawn. Only what a sprite sets;
// the names are ours.
struct EGEParticleListInfo {
    f32 mCorner[4];     // 0x00
    EVec4 field_0x10;   // 0x10
    f32 field_0x20[2];  // 0x20
    f32 mWidth;         // 0x28
    f32 mHeight;        // 0x2c
    EVec4 mColor0;      // 0x30  the corners' colours
    EVec4 mColor1;      // 0x40
    EVec4 mColor2;      // 0x50
    EVec4 mColor3;      // 0x60
    EVec4 field_0x70;   // 0x70
    u32 pad_0x80[8];    // 0x80
};
STATIC_ASSERT(EGEParticleListInfo_size, sizeof(EGEParticleListInfo) == 0xa0);

struct SpriteParticle {
    EVec4 mPos;       // 0x00
    f32 mAngle;       // 0x10
    f32 field_0x14;   // 0x14
    u32 pad_0x18[2];  // 0x18
};

// Wii: EVec4's operator+.
inline EVec4 Sum(const EVec4 &a, const EVec4 &b)
{
    return EVec4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

inline void SetColor(EVec4 &color, f32 r, f32 g, f32 b, f32 a)
{
    color.x = r;
    color.y = g;
    color.z = b;
    color.w = a;
}

// Draws one rectangle facing the camera, as a single particle an eighth of a turn round.
int ESpriteRender::SetUpRect(ERC *rc, const EVec3 &pos, f32 width, f32 height,
                             const SpriteData &data) const
{
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (!window)
        return 0;
    EVec3 half = Sum(Scale(*(EVec4 *)window->mCamera.m[0], width),
                     Scale(*(EVec4 *)window->mCamera.m[1], height));
    const EVec4 &color = data.mColor;
    EVec4 first(pos.x + half.x, pos.y + half.y, pos.z + half.z, 0.0f);
    EVec4 second(pos.x - half.x, pos.y - half.y, pos.z - half.z, 0.0f);

    rc->ModelMatrices(&window->mLookAt, 1);
    rc->ViewMatrix(&window->mLookAt, 2, 0.0f);
    EGEParticleListInfo info;
    memset(&info, 0, sizeof(info));
    info.mCorner[0] = -1.0f;
    info.mCorner[2] = -1.0f;
    info.field_0x20[0] = 1.0f;
    info.field_0x10.x = 1.0f;
    info.mWidth = width;
    info.mHeight = height;
    f32 r = color.x;
    f32 g = color.y;
    f32 b = color.z;
    f32 a = color.w;
    SetColor(info.mColor0, r, g, b, a);
    SetColor(info.mColor1, r, g, b, a);
    SetColor(info.mColor2, r, g, b, a);
    SetColor(info.mColor3, r, g, b, a);
    info.field_0x70.x = 1.0f;
    info.field_0x70.y = 1.0f;
    info.field_0x70.z = 1.0f;
    info.field_0x70.w = 0.0f;
    rc->ParticleListInfo(&info);
    SpriteParticle particle;
    particle.mPos.x = (first.x + second.x) * 0.5f;
    particle.mPos.y = (first.y + second.y) * 0.5f;
    particle.mPos.z = (first.z + second.z) * 0.5f;
    particle.mPos.w = 0.0f;
    particle.mAngle = 0.785398163f;
    particle.field_0x14 = 0.0f;
    void *to = (void *)rc->ParticleListBegin(1, 1);
    if (to) {
        memcpy(to, &particle, sizeof(particle));
        rc->ParticleListEnd(1);
    }
    rc->ViewMatrix(&window->mLookAt, 0, 0.0f);
    return 1;
}

// Two rectangles side by side: a number's digits.
int ESpriteRender::SetUpDoubleRect(ERC *rc, const EVec3 &pos, f32 width, f32 height,
                                   ERShader *left, ERShader *right, const SpriteData &data)
{
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (!window)
        return 0;
    EVec3 half = Sum(Scale(*(EVec4 *)window->mCamera.m[0], width),
                     Scale(*(EVec4 *)window->mCamera.m[1], height));
    EVec3 offset(0.0f);
    offset = Scale(*(EVec4 *)window->mCamera.m[0], -mBalloon.mSize.x);

    left->Select(rc, 0);
    const EVec4 &color = data.mColor;
    EVec4 first(pos.x + half.x + offset.x, pos.y + half.y + offset.y, pos.z + half.z + offset.z, 0.0f);
    EVec4 second(pos.x - half.x + offset.x, pos.y - half.y + offset.y, pos.z - half.z + offset.z, 0.0f);
    rc->ModelMatrices(&window->mLookAt, 1);
    rc->ViewMatrix(&window->mLookAt, 2, 0.0f);
    EGEParticleListInfo info;
    memset(&info, 0, sizeof(info));
    info.mCorner[0] = -1.0f;
    info.mCorner[2] = -1.0f;
    info.field_0x20[0] = 1.0f;
    info.field_0x10.x = 1.0f;
    info.mWidth = width;
    info.mHeight = height;
    f32 r = color.x;
    f32 g = color.y;
    f32 b = color.z;
    f32 a = color.w;
    SetColor(info.mColor0, r, g, b, a);
    SetColor(info.mColor1, r, g, b, a);
    SetColor(info.mColor2, r, g, b, a);
    SetColor(info.mColor3, r, g, b, a);
    info.field_0x70.x = 1.0f;
    info.field_0x70.y = 1.0f;
    info.field_0x70.z = 1.0f;
    info.field_0x70.w = 0.0f;
    rc->ParticleListInfo(&info);
    SpriteParticle particle;
    particle.mPos.x = (first.x + second.x) * 0.5f;
    particle.mPos.y = (first.y + second.y) * 0.5f;
    particle.mPos.z = (first.z + second.z) * 0.5f;
    particle.mPos.w = 0.0f;
    particle.mAngle = 0.785398163f;
    particle.field_0x14 = 0.0f;
    memcpy((void *)rc->ParticleListBegin(1, 1), &particle, sizeof(particle));
    rc->ParticleListEnd(1);
    rc->ViewMatrix(&window->mLookAt, 0, 0.0f);

    right->Select(rc, 0);
    first.x -= offset.x * 2.0f;
    first.y -= offset.y * 2.0f;
    first.z -= offset.z * 2.0f;
    second.x -= offset.x * 2.0f;
    second.y -= offset.y * 2.0f;
    second.z -= offset.z * 2.0f;
    rc->ModelMatrices(&window->mLookAt, 1);
    rc->ViewMatrix(&window->mLookAt, 2, 0.0f);
    rc->ParticleListInfo(&info);
    particle.mPos.x = (first.x + second.x) * 0.5f;
    particle.mPos.y = (first.y + second.y) * 0.5f;
    particle.mPos.z = (first.z + second.z) * 0.5f;
    particle.mPos.w = 0.0f;
    particle.mAngle = 0.785398163f;
    particle.field_0x14 = 0.0f;
    memcpy((void *)rc->ParticleListBegin(1, 1), &particle, sizeof(particle));
    rc->ParticleListEnd(1);
    rc->ViewMatrix(&window->mLookAt, 0, 0.0f);
    return 1;
}
