#include "common/EVec3.h"
#include "common/EVec4.h"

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
