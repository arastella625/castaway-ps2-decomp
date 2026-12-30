#include "game/simulator/core2/PiecewiseFn.h"

#include "common/StringFunctions.h"

void PiecewiseFn::SetMaxPoints(int maxPoints)
{
    if (mPoints)
        delete[] mPoints;
    mPoints = 0;
    if (mReciprocals)
        delete[] mReciprocals;
    mReciprocals = 0;
    mNumPoints = 0;
    mMaxPoints = maxPoints;
    if (maxPoints > 0) {
        mPoints = new PiecewisePt[maxPoints];
        mReciprocals = new f32[mMaxPoints - 1];
    } else {
        mMaxPoints = 0;
    }
}

// Adds each "(x;y)" in the text, whole numbers.
void PiecewiseFn::AddPointsFromText(const char *text)
{
    char buffer[0x100];
    for (;;) {
        while (*text && *text != '(')
            text++;
        int count = 0;
        while (text[count] && text[count] != ')')
            count++;
        if (count == 0 || text[count] == 0)
            break;
        count++;
        for (int i = 0; i < count; i++)
            buffer[i] = text[i];
        buffer[count] = 0;
        int x;
        int y;
        if (Sscanf(buffer, "(%d;%d)", &x, &y) == 2) {
            PiecewisePt point;
            point.mX = x;
            point.mY = y;
            AddPoint(point);
        }
        text += count;
    }
}

PiecewiseFn::PiecewiseFn()
{
    mNumPoints = 0;
    mMaxPoints = 0;
    mPoints = 0;
    mReciprocals = 0;
}

PiecewiseFn::~PiecewiseFn()
{
    SetMaxPoints(0);
}

void PiecewiseFn::Reset()
{
    mNumPoints = 0;
}
