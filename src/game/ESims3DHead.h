#ifndef GAME_ESIMS3DHEAD_H
#define GAME_ESIMS3DHEAD_H

#pragma interface

#include "common/EVec3.h"
#include "common/eastl.h"
#include "engine/graphics/E3DWindow.h"

class ERC;
class ERShader;
class ESim;
class cXPerson;
struct structDrawCBparams;

// Wii: ESims3DHead, the Sim's head in the corner of the live mode panel. PS2 vtable 0x4DB038.
// The Wii keeps the vptr first and the window after it, so the window is a member.
class ESims3DHead {
public:
    E3DWindow mWindow; // 0x000
    cXPerson *mPerson; // 0x350  Wii +0x360: InitHead
    ESim *mSim;        // 0x354
    EMat4 mMatrix;     // 0x360  name ours
    EVec3 mOffset;     // 0x3a0  name ours
    EVec3 mCorner;     // 0x3ac  Draw: where the panel is; name ours
    // vptr               0x3b8

    static ERShader *m_pHeadBorder; // 0x49AE00

    ESims3DHead(ESim *sim); // 0x34ECA8
    void *operator new(unsigned int size)
    {
        void *block = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(block, 0, size);
        return block;
    }
    void operator delete(void *block) { MainHeap()->Free(block); }

    virtual ~ESims3DHead();                              // 0x34EE08
    virtual void Update();                               // 0x34EE68
    virtual void Draw(ERC *rc, structDrawCBparams *params); // 0x33B2C8

    static void InitShaders();       // 0x34ED08
    static void ResetShaders();      // 0x34ED58
    void InitHead(cXPerson *person); // 0x34ED98
};

#endif
