#ifndef COMMON_TRECT_H
#define COMMON_TRECT_H

#include "common/types.h"

// Wii: TRect<unsigned short>, built by __ct__9TRect<Us>Fiiii. The field names are ours:
// the values passed by SimBodyPart::GetLayoutMapRect read as two corners in a texture.
template <class T>
struct TRect {
    T left, top, right, bottom;

    // Wii: __ct__8TRect<f>Fv, empty. EWindow::SetRenderSurface's rectangle is filled by a call.
    TRect() {}
    TRect(int left_, int top_, int right_, int bottom_)
        : left(left_), top(top_), right(right_), bottom(bottom_) {}
    // Wii: __ct__8TRect<f>Fffff (StartScreenVars::Startup).
    TRect(f32 left_, f32 top_, f32 right_, f32 bottom_)
        : left(left_), top(top_), right(right_), bottom(bottom_) {}
    // Wii: __ct__9TRect<Us>FRC9TRect<Us>, which calls operator=. A copy through it goes field
    // by field: EPictureInPicture::GetPIPRect returns its rectangle that way.
    TRect(const TRect &other) { *this = other; }
    // Wii: __as__9TRect<Us>FRC9TRect<Us>. The PS2 build inlines it as four separate copies,
    // where the compiler's own assignment would move all eight bytes at once.
    TRect &operator=(const TRect &other)
    {
        left = other.left;
        top = other.top;
        right = other.right;
        bottom = other.bottom;
        return *this;
    }
    // EWindow::Select has this one, a flag set when no side differs.
    bool operator==(const TRect &other) const
    {
        return left == other.left && top == other.top && right == other.right &&
               bottom == other.bottom;
    }
    // EWindow::SetOutputCoordinates: inlined on both builds, a flag set when any side differs.
    bool operator!=(const TRect &other) const
    {
        return !(left == other.left && top == other.top && right == other.right &&
                 bottom == other.bottom);
    }
    // Wii: Width__9TRect<Us>CFv and Height; inlined on PS2 (SkinCompositor::BlendTexture).
    T Width() const { return right - left; }
    T Height() const { return bottom - top; }
};
STATIC_ASSERT(TRect_u16_size, sizeof(TRect<u16>) == 0x8);

#endif
