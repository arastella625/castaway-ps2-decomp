#include "game/simulator/core2/PiecewiseFn.h"

#include "common/StringFunctions.h"

PiecewiseFn::~PiecewiseFn()
{
    SetMaxPoints(0);
}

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

// Keeps the points in order of x. One with an x that is already there is dropped.
void PiecewiseFn::AddPoint(const PiecewisePt &point)
{
    if (mNumPoints == mMaxPoints)
        return;
    int index = 0;
    for (int i = 0; i < mNumPoints; i++) {
        if (mPoints[i].mX == point.mX)
            return;
        if (point.mX < mPoints[i].mX) {
            index = i;
            break;
        }
        index = i + 1;
    }
    mNumPoints++;
    for (int j = mNumPoints - 1; j >= index + 1; j--)
        mPoints[j] = mPoints[j - 1];
    mPoints[index] = point;
    UpdateReciprocals();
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

void PiecewiseFn::Reset()
{
    mNumPoints = 0;
}
