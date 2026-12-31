#include "common/EBoundSphere.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EInstance.h"
#include "engine/graphics/ERenderSurface.h"
#include "game/ScreenshotWriter.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/ELightGrid.h"
#include "game/level/ERLevel.h"

// Wii: ShadowPlane, a light's view of the ground: what turns a point into a place on the shadow's
// texture. Field names ours, from ShadowCalculatePlane.
struct ShadowPlane {
    EVec3 mCenter; // 0x00  the shadow's middle, negated
    EVec3 mPlane;  // 0x0c  the normal, so scaled that the plane is where the product is 1
    EVec3 mNormal; // 0x18  towards the light
    EVec3 mUp;     // 0x24
    EMat4 mMatrix; // 0x30
};

// Wii: __ml__5EVec3CFRC5EVec3, the dot product.
static inline f32 Dot(const EVec3 &a, const EVec3 &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Wii: __as__5EVec4FRC5EVec3. w stays.
static inline void SetXYZ(EVec4 &row, const EVec3 &v)
{
    row.x = v.x;
    row.y = v.y;
    row.z = v.z;
}

// Wii: Normalize__5EVec4Fv.
static inline void Normalize(EVec4 &v)
{
    f32 length = fastsqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    if (length != 0.0f)
        v *= 1.0f / length;
}

// Wii: EMat4's operator* and an assignment.
static inline void MultiplyBy(EMat4 &mat, const EMat4 &by)
{
    EMat4 product;
    product.Mult4x4(mat, by);
    mat = product;
}

// Wii's name. The texture covers width by height at `distance` along the direction.
void ShadowCalculatePlane(ShadowPlane *plane, f32 width, f32 height, EVec3 &light, EVec3 &direction, EVec3 &up,
                          f32 distance)
{
    plane->mCenter = light + direction * distance;
    plane->mNormal = direction * -1.0f;
    plane->mPlane = plane->mNormal * (1.0f / Dot(plane->mCenter, plane->mNormal));
    plane->mCenter *= -1.0f;
    plane->mUp = up;

    // Everything onto the plane, along the line to the light.
    EMat4 project;
    f32 a = plane->mPlane.x;
    f32 b = plane->mPlane.y;
    f32 c = plane->mPlane.z;
    f32 x = light.x;
    f32 y = light.y;
    f32 z = light.z;
    f32 d = 1.0f - (a * x + b * y + c * z);
    project[0][0] = a * x + d;
    project[1][0] = b * x;
    project[2][0] = c * x;
    project[3][0] = -x;
    project[0][1] = a * y;
    project[1][1] = b * y + d;
    project[2][1] = c * y;
    project[3][1] = -y;
    project[0][2] = a * z;
    project[1][2] = b * z;
    project[2][2] = c * z + d;
    project[3][2] = -z;
    project[0][3] = a;
    project[1][3] = b;
    project[2][3] = c;
    project[3][3] = d - 1.0f;
    plane->mMatrix = project;

    EMat4 translate;
    translate.Translate(plane->mCenter);
    EVec4 origin(0.0f, 0.0f, 0.0f, 1.0f);
    EMat4 rotate;
    rotate.Id();
    SetXYZ(rotate[0], Cross(plane->mNormal, plane->mUp));
    Normalize(rotate[0]);
    SetXYZ(rotate[1], plane->mUp);
    SetXYZ(rotate[2], plane->mNormal);
    rotate[3] = origin;
    rotate.Transpose();
    MultiplyBy(plane->mMatrix, translate);
    MultiplyBy(plane->mMatrix, rotate);

    EMat4 scale;
    scale.Id();
    scale[0][0] = 1.0f / width;
    scale[1][1] = 1.0f / height;
    MultiplyBy(plane->mMatrix, scale);
    // The texture's middle is at a half.
    EVec4 middle(0.5f, 0.5f, 1.0f, 0.0f);
    translate.Translate(middle);
    MultiplyBy(plane->mMatrix, translate);
}

// Wii's name. How far in front of the eye a plane has to be for the sphere to fill it.
static inline f32 ShadowFindProjPlane(const EBoundSphere &sphere, const EVec3 &eye, f32 size)
{
    f32 distance = Mag(sphere.mCenter - eye);
    f32 sine = sphere.mRadius / distance;
    return size * (distance * fastsqrtf(1.0f - sine * sine)) / (2.0f * sphere.mRadius);
}

// The Wii calls EVec3's operator/, the cross product, with (1, 0, 0), and Normalize on the answer.
// PS2 leaves out the products with a zero, so the two are written out here. Names ours.
static inline EVec3 CrossX(const EVec3 &v, const EVec3 &)
{
    return EVec3(0.0f, v.z, -v.y);
}

static inline void NormalizeYZ(EVec3 &v)
{
    f32 length = fastsqrtf(v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        v.y *= scale;
        v.z *= scale;
    }
}

void ERLevel::ShadowSetup(EVec3 eye, EBoundSphere sphere, ERC *erc)
{
    EVec3 direction;
    direction = sphere.mCenter - eye;
    Normalize(direction);
    f32 distance = ShadowFindProjPlane(sphere, eye, 1.9f);
    {
        EMat4 projection;
        projection.Id();
        projection[0][0] = distance;
        projection[1][1] = distance;
        projection[2][3] = -1.0f;
        projection[3][3] = 0.0f;
        projection[2][2] = -1.0000001f;
        projection[3][2] = -2.0000002f;
        ((E3DWindow *)mShadowWindow)->mNear = 1.0f;
        ((E3DWindow *)mShadowWindow)->field_0x2f4 = 1.0f;
        ((E3DWindow *)mShadowWindow)->mFar = 16777216.0f;
        ((E3DWindow *)mShadowWindow)->mProjection = projection;
    }
    ((E3DWindow *)mShadowWindow)->ProjectionMatrixChanged();
    EVec3 up;
    {
        EVec3 right(1.0f, 0.0f, 0.0f);
        EVec3 across = CrossX(direction, right);
        NormalizeYZ(across);
        up = Cross(direction, across);
    }
    Normalize(up);
    EMat4 look;
    look.LookAt(eye, sphere.mCenter, up);
    ((E3DWindow *)mShadowWindow)->SetLookAt(look);
    ((ELevelDrawData *)mDrawData)->mSentViewMatrix = &((ELevelDrawData *)mDrawData)->mViewMatrix;
    ShadowPlane plane;
    ShadowCalculatePlane(&plane, -2.0f, -2.0f, eye, direction, up, distance);
    *(EMat4 *)mShadowMatrix = plane.mMatrix;
}

#ifdef NON_MATCHING
// Parked: 12 of 330 words differ, all in one block, `direction.z -= 0.4f` and the sum of squares
// after it. The game loads z, x and y before the constant; here the constant comes second. Tried:
// a named constant, a reference, += of the negative, a helper, x, y and z in locals in every order,
// Set and a new EVec3 (those do load first, but swap x and y or the registers).
inline void ERLevel::PreDrawShadows(const EBoundSphere &sphere)
{
    EVec3 direction(0.0f, 0.0f, 1.0f);
    int strongest = ((ELightGrid *)mLightGrid)->GetRoomData(0).GetStrongestDirectionalLightIndexInline();
    if (strongest >= 0)
        direction = ((ELightGrid *)mLightGrid)->GetRoomData(0).mDirectional[strongest].mPos;
    direction.z -= 0.4f;
    Normalize(direction);
    mShadowEye = sphere.mCenter - direction * 1000.0f;
    mShadowFarPlane = 1000000.0f;
    ShadowSetup(mShadowEye, sphere, ((ELevelDrawData *)mDrawData)->mRC);
    ((E3DWindow *)mShadowWindow)->EWindow::SetRenderSurface(gScreenshotWriter.mShadowSurface, 5);
    ((E3DWindow *)mShadowWindow)->E3DWindow::Select(((ELevelDrawData *)mDrawData)->mRC);
    // Not the outermost pixels.
    f32 width = gScreenshotWriter.mShadowSurface->GetXSize() - 2.0f;
    f32 height = gScreenshotWriter.mShadowSurface->GetYSize() - 2.0f;
    TRect<f32> inside(1.0f, 1.0f, width, height);
    ((ELevelDrawData *)mDrawData)->mRC->Scissor(&inside);
    ((ELevelDrawData *)mDrawData)->mRC->Stencil(0, 1, 1);
}

bool ERLevel::DrawShadowMask(EBaseInstance *instance, bool fromShadowCenter)
{
    if (instance->GetInstanceFlags() & 0x200000)
        return false;
    EBoundSphere sphere;
    if (fromShadowCenter) {
        instance->GetBoundSphere(sphere);
        static_cast<EInstance *>(instance)->GetShadowCenter(sphere.mCenter);
    } else {
        EBound3 box = *instance->GetBounds();
        box.CalcBoundSphere(sphere);
    }
    int visible = !((ELevelDrawData *)mDrawData)->mWindow->Test(sphere);
    if (visible & 1) {
        PreDrawShadows(sphere);
        instance->DrawShadow(*(ELevelDrawData *)mDrawData);
        ((ELevelDrawData *)mDrawData)->mRC->Stencil(0, 0, 0);
        ((ELevelDrawData *)mDrawData)->mWindow->Select(((ELevelDrawData *)mDrawData)->mRC);
        ((ELevelDrawData *)mDrawData)->mRC->SetAlpha(1.0f);
        return true;
    }
    return false;
}
#endif
