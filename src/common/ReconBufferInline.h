#ifndef COMMON_RECONBUFFERINLINE_H
#define COMMON_RECONBUFFERINLINE_H

#include "common/ReconBuffer.h"

// Recon8's body inlined, as ReconBool and StackElem::ReconStream have it. Inlined, the copy's
// pointers take the game's registers only when from is assigned before to in each branch;
// out of line, what matters is that from is declared first. Recon8 calling this inline is
// 47 words off, so it keeps its own body.
inline void ReconBuffer::Recon8Inline(s8 *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *values;
                ReconCmprInt(&value, &scheme8);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme8);
                *values = value;
                values++;
            }
        }
    } else if (field_0xc == 2) {
        mPos += count;
    } else {
        u8 *from;
        u8 *to;
        if (field_0xc == 0) {
            from = mBuffer + mPos;
            to = (u8 *)values;
        } else {
            from = (u8 *)values;
            to = mBuffer + mPos;
        }
        while (count-- > 0) {
            *to++ = *from++;
            mPos++;
        }
    }
}

#endif
