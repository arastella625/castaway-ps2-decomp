#include "base/core/EStream.h"
#include "common/EVec3.h"
#include "common/FastSqrt.h"

extern "C" {
f32 sinf(f32 x);
f32 cosf(f32 x);
f32 atan2f(f32 y, f32 x);
// By another name, because GCC turns a call to fabsf into abs.s and the game calls the function.
f32 CallFabsf(f32 x) __asm__("fabsf");
}

static inline f32 Length(const EVec3 &v)
{
    return fastsqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

EMat4 &EMat4::Fill(f32 v)
{
    m[0][0] = v;
    m[0][1] = v;
    m[0][2] = v;
    m[0][3] = v;
    m[1][0] = v;
    m[1][1] = v;
    m[1][2] = v;
    m[1][3] = v;
    m[2][0] = v;
    m[2][1] = v;
    m[2][2] = v;
    m[2][3] = v;
    m[3][0] = v;
    m[3][1] = v;
    m[3][2] = v;
    m[3][3] = v;
    return *this;
}

static inline void GetColumnInline(const EMat4 &mat, int column, EVec3 &out)
{
    out.x = mat.m[0][column];
    out.y = mat.m[1][column];
    out.z = mat.m[2][column];
}

void EMat4::GetColumn(int column, EVec3 &out)
{
    GetColumnInline(*this, column, out);
}

// BUG: returns the source, where every other member returns this matrix.
const EMat4 &EMat4::Transpose(const EMat4 &source)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            m[i][j] = source.m[j][i];
    }
    return source;
}

EMat4 &EMat4::Transpose()
{
    f32 old;
    old = m[0][1];
    m[0][1] = m[1][0];
    m[1][0] = old;
    old = m[0][2];
    m[0][2] = m[2][0];
    m[2][0] = old;
    old = m[0][3];
    m[0][3] = m[3][0];
    m[3][0] = old;
    old = m[1][2];
    m[1][2] = m[2][1];
    m[2][1] = old;
    old = m[1][3];
    m[1][3] = m[3][1];
    m[3][1] = old;
    old = m[2][3];
    m[2][3] = m[3][2];
    m[3][2] = old;
    return *this;
}

static inline void SetId(EMat4 &mat)
{
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = 0.0f;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = 0.0f;
    mat.m[2][1] = 0.0f;
    mat.m[2][3] = 0.0f;
    mat.m[3][0] = 0.0f;
    mat.m[3][1] = 0.0f;
    mat.m[3][2] = 0.0f;
    mat.m[0][0] = 1.0f;
    mat.m[1][1] = 1.0f;
    mat.m[2][2] = 1.0f;
    mat.m[3][3] = 1.0f;
}

EMat4 &EMat4::Id()
{
    SetId(*this);
    return *this;
}

EMat4 &EMat4::Translate(const EVec3 &offset)
{
    SetId(*this);
    EVec3 &row = *(EVec3 *)m[3];
    row.x = offset.x;
    row.y = offset.y;
    row.z = offset.z;
    return *this;
}

EMat4 &EMat4::Scale(const EVec3 &scale)
{
    SetId(*this);
    m[0][0] = scale.x;
    m[1][1] = scale.y;
    m[2][2] = scale.z;
    return *this;
}

EMat4 &EMat4::RotateX(f32 angle)
{
    SetId(*this);
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    m[1][1] = m[2][2] = c;
    m[1][2] = s;
    m[2][1] = -s;
    return *this;
}

EMat4 &EMat4::RotateY(f32 angle)
{
    SetId(*this);
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    m[0][0] = m[2][2] = c;
    m[2][0] = s;
    m[0][2] = -s;
    return *this;
}

EMat4 &EMat4::RotateZ(f32 angle)
{
    SetId(*this);
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    m[0][0] = m[1][1] = c;
    m[0][1] = s;
    m[1][0] = -s;
    return *this;
}

// Turns the pair (a, b) by the angle whose sine, cosine and negated sine are s, c and n. The old
// value of a is one variable for the whole function.
#define TURN(a, b)                                                                                           \
    old = a;                                                                                                 \
    a = old * c + b * n;                                                                                     \
    b = old * s + b * c
#define TURN_BACK(a, b)                                                                                      \
    old = a;                                                                                                 \
    a = old * c + b * s;                                                                                     \
    b = old * n + b * c

EMat4 &EMat4::PostRotateX(f32 angle)
{
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    f32 n = -s;
    f32 old;
    TURN(m[0][1], m[0][2]);
    TURN(m[1][1], m[1][2]);
    TURN(m[2][1], m[2][2]);
    TURN(m[3][1], m[3][2]);
    return *this;
}

EMat4 &EMat4::PostRotateY(f32 angle)
{
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    f32 n = -s;
    f32 old;
    TURN_BACK(m[0][0], m[0][2]);
    TURN_BACK(m[1][0], m[1][2]);
    TURN_BACK(m[2][0], m[2][2]);
    TURN_BACK(m[3][0], m[3][2]);
    return *this;
}

EMat4 &EMat4::PreRotateZ(f32 angle)
{
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    f32 n = -s;
    f32 old;
    old = m[0][0];
    m[0][0] = c * old + s * m[1][0];
    m[1][0] = n * old + c * m[1][0];
    old = m[0][1];
    m[0][1] = c * old + s * m[1][1];
    m[1][1] = n * old + c * m[1][1];
    old = m[0][2];
    m[0][2] = c * old + s * m[1][2];
    m[1][2] = n * old + c * m[1][2];
    return *this;
}

EMat4 &EMat4::PostRotateZ(f32 angle)
{
    f32 s = sinf(angle);
    f32 c = cosf(angle);
    f32 n = -s;
    f32 old;
    TURN(m[0][0], m[0][1]);
    TURN(m[1][0], m[1][1]);
    TURN(m[2][0], m[2][1]);
    TURN(m[3][0], m[3][1]);
    return *this;
}

EMat4 &EMat4::PostTranslate(const EVec3 &offset)
{
    m[3][0] += offset.x;
    m[3][1] += offset.y;
    m[3][2] += offset.z;
    return *this;
}

// The largest column sum, which bounds the true scale from above.
f32 EMat4::GetMaxScale() const
{
    f32 largest = 0.0f;
    for (int i = 0; i < 3; i++) {
        f32 sum = 0.0f;
        for (int j = 0; j < 3; j++)
            sum += CallFabsf(m[j][i]);
        if (sum > largest)
            largest = sum;
    }
    return largest;
}

// The length of a column, so the scale only if no shear got in.
f32 EMat4::GetScaleX()
{
    EVec3 column;
    GetColumnInline(*this, 0, column);
    return Length(column);
}

f32 EMat4::GetScaleY()
{
    EVec3 column;
    GetColumnInline(*this, 1, column);
    return Length(column);
}

// Heading, pitch and roll in radians.
void EMat4::GetHPR(f32 &heading, f32 &pitch, f32 &roll)
{
    heading = atan2f(m[2][0], m[2][2]);
    pitch = -atan2f(m[2][1], fastsqrtf(m[2][0] * m[2][0] + m[2][2] * m[2][2]));
    roll = -atan2f(-m[0][1], m[1][1]);
}

EStream &operator<<(EStream &stream, const EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            stream << mat.m[i][j];
    }
    return stream;
}

EStream &operator>>(EStream &stream, EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            stream >> mat.m[i][j];
    }
    return stream;
}

EMat4 &EMat4::Projection(f32 fieldOfView, f32 aspect, f32 nearPlane, f32 farPlane)
{
    f32 half = fieldOfView * 0.017453294f * 0.5f;
    f32 scale = cosf(half) / sinf(half);
    m[0][0] = scale / aspect;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = scale;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = (nearPlane + farPlane) / (nearPlane - farPlane);
    m[2][3] = -1.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 2.0f * nearPlane * farPlane / (nearPlane - farPlane);
    m[3][3] = 0.0f;
    return *this;
}

EMat4 &EMat4::Ortho(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane)
{
    m[0][0] = 2.0f / (right - left);
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 2.0f / (top - bottom);
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = -2.0f / (farPlane - nearPlane);
    m[2][3] = 0.0f;
    m[3][0] = -(right + left) / (right - left);
    m[3][1] = -(top + bottom) / (top - bottom);
    m[3][2] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    m[3][3] = 1.0f;
    return *this;
}
