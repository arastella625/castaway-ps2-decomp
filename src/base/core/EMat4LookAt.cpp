#include "common/EVec3.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "common/EVecMath.h"

// The three points LookAtPos takes, taken back out of a matrix.
void EMat4::GetLookAtPos(EVec3 &eye, EVec3 &at, EVec3 &up)
{
    eye = *(EVec3 *)m[3];
    EVec3 &back = *(EVec3 *)m[2];
    EVec3 &right = *(EVec3 *)m[0];
    at = eye - back;
    up = EVec4(back.y * right.z - back.z * right.y, back.z * right.x - back.x * right.z,
 back.x * right.y - back.y * right.x, 1.0f);
}

// Each column on its own, so a matrix that holds only a rotation and a scale loses the scale.
EMat4 &EMat4::Normalize()
{
    for (int i = 0; i < 3; i++) {
        EVec3 column(m[0][i], m[1][i], m[2][i]);
        ::Normalize(column);
        m[0][i] = column.x;
        m[1][i] = column.y;
        m[2][i] = column.z;
    }
    return *this;
}

// Only for a matrix whose last column is 0, 0, 0, 1. False, and nothing written, when it has no
// inverse.
bool EMat4::Invert(const EMat4 &s)
{
    f32 det = s.m[0][0] * s.m[1][1] * s.m[2][2] - s.m[0][0] * s.m[2][1] * s.m[1][2]
        - s.m[1][0] * s.m[0][1] * s.m[2][2] + s.m[1][0] * s.m[2][1] * s.m[0][2]
        + s.m[2][0] * s.m[0][1] * s.m[1][2] - s.m[2][0] * s.m[1][1] * s.m[0][2];
    if (det == 0.0f)
        return false;
    f32 inv = 1.0f / det;
    m[0][0] = (s.m[1][1] * s.m[2][2] - s.m[2][1] * s.m[1][2]) * inv;
    // Where the Wii negates a difference, the game has the two sides swapped and the second
    // worked out first.
    f32 taken01 = s.m[0][1] * s.m[2][2];
    f32 from01 = s.m[2][1] * s.m[0][2];
    m[0][1] = (from01 - taken01) * inv;
    m[0][2] = (s.m[0][1] * s.m[1][2] - s.m[1][1] * s.m[0][2]) * inv;
    m[0][3] = 0.0f;
    m[1][0] = (-s.m[1][0] * s.m[2][2] + s.m[2][0] * s.m[1][2]) * inv;
    m[1][1] = (s.m[0][0] * s.m[2][2] - s.m[2][0] * s.m[0][2]) * inv;
    f32 taken12 = s.m[0][0] * s.m[1][2];
    f32 from12 = s.m[1][0] * s.m[0][2];
    m[1][2] = (from12 - taken12) * inv;
    m[1][3] = 0.0f;
    m[2][0] = -(-s.m[1][0] * s.m[2][1] + s.m[2][0] * s.m[1][1]) * inv;
    m[2][1] = (-s.m[0][0] * s.m[2][1] + s.m[2][0] * s.m[0][1]) * inv;
    m[2][2] = -(-s.m[0][0] * s.m[1][1] + s.m[1][0] * s.m[0][1]) * inv;
    m[2][3] = 0.0f;
    m[3][0] = (-s.m[1][0] * s.m[2][1] * s.m[3][2] + s.m[1][0] * s.m[2][2] * s.m[3][1]
        + s.m[2][0] * s.m[1][1] * s.m[3][2] - s.m[2][0] * s.m[1][2] * s.m[3][1]
        - s.m[3][0] * s.m[1][1] * s.m[2][2] + s.m[3][0] * s.m[2][1] * s.m[1][2]) * inv;
    m[3][1] = (s.m[0][0] * s.m[2][1] * s.m[3][2] - s.m[0][0] * s.m[2][2] * s.m[3][1]
        - s.m[2][0] * s.m[0][1] * s.m[3][2] + s.m[2][0] * s.m[0][2] * s.m[3][1]
        + s.m[3][0] * s.m[0][1] * s.m[2][2] - s.m[3][0] * s.m[2][1] * s.m[0][2]) * inv;
    f32 taken32 = s.m[0][0] * s.m[1][1] * s.m[3][2]
        - s.m[0][0] * s.m[1][2] * s.m[3][1] - s.m[1][0] * s.m[0][1] * s.m[3][2]
        + s.m[1][0] * s.m[0][2] * s.m[3][1] + s.m[3][0] * s.m[0][1] * s.m[1][2];
    f32 from32 = s.m[3][0] * s.m[1][1] * s.m[0][2];
    m[3][2] = (from32 - taken32) * inv;
    m[3][3] = 1.0f;
    return true;
}

// Float by float, where EVec3's implicit operator= would copy the words.
static inline void SetXYZ(EVec3 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// Where something at eye sits when it faces at. The rows are its right, its up and its back.
EMat4 &EMat4::LookAtPos(const EVec3 &eye, const EVec3 &at, const EVec3 &up)
{
    EVec3 back = eye - at;
    ::Normalize(back);
    EVec3 right = Cross(up, back);
    ::Normalize(right);
    EVec3 newUp = Cross(back, right);
    ::Normalize(newUp);
    SetXYZ((*this)[0], right);
    m[0][3] = 0.0f;
    SetXYZ((*this)[1], newUp);
    m[1][3] = 0.0f;
    SetXYZ((*this)[2], back);
    m[2][3] = 0.0f;
    SetXYZ((*this)[3], eye);
    m[3][3] = 1.0f;
    return *this;
}

// The turn that takes one unit vector to another, or a fraction of it.
EMat4 &EMat4::LookAtDirect(const EVec3 &from, const EVec3 &to, f32 amount)
{
    f32 angle = acosf(from.x * to.x + from.y * to.y + from.z * to.z);
    EVec3 axis = Cross(from, to);
    f32 mag = Mag(axis);
    if (mag == 0.0f)
        axis.Set(0.0f, 1.0f, 0.0f);
    else
        axis *= 1.0f / mag;
    Rotate(axis, amount * angle);
    return *this;
}
