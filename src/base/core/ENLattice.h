#ifndef BASE_CORE_ENLATTICE_H
#define BASE_CORE_ENLATTICE_H

#pragma interface

#include "base/core/TArray.h"
#include "common/EVec3.h"

// Wii: ENLatticePoints, one keyframe's control points.
struct ENLatticePoints {
    TArray<EVec3, TArrayDefaultAllocator> mPoints; // by x, then y, then z
};

// Wii: ENLattice, a lattice as a scene file holds it. ProcessControlPoints adds the row of points
// around it that BSplineVolume's curves need. Field names ours. vptr 0xAC.
class ENLattice {
public:
    char mName[0x80];  // 0x00  ends in "_" and the number
    int mNumber; // 0x80  the one at the end of the name
    int mNumX;   // 0x84
    int mNumY;   // 0x88
    int mNumZ;   // 0x8C
    int mCount;  // 0x90  keyframes
    TArray<ENLatticePoints, TArrayDefaultAllocator> mPoints;    // 0x94
    TArray<ENLatticePoints, TArrayDefaultAllocator> mProcessed; // 0xA0  two larger each way

    virtual ~ENLattice();

    void Read(class EStream &stream);                    // 0x3C9DB8
    void ProcessControlPoints();                          // 0x3CA090
    EVec3 GetProcessPoint(int frame, int x, int y, int z); // 0x3CA460
    // The step past the end that turns as much as the last two did. Our name.
    EVec3 ExtendStep(EVec3 step, EVec3 before);           // 0x3CA280
};

#endif
