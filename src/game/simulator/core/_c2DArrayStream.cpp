#include "common/ReconBuffer.h"
#include "game/simulator/core/_c2DArray.h"

// The sizes, then the elements' bytes: as they are, or packed. Packed, each run starts with a 16-bit
// length whose top bit says that one byte repeats that often; without it that many bytes follow. A
// byte is added where a run would leave the buffer at an odd position. At least 8 the same make a
// repeat.
void _c2DArray::DoStream(ReconBuffer *buffer, bool pack)
{
    s16 unusedA = 0;
    buffer->Recon16(&unusedA, 1);
    s16 unusedB = 0;
    buffer->Recon16(&unusedB, 1);
    int xSize = mXSize;
    int ySize = mYSize;
    buffer->ReconInt(&xSize, 1);
    buffer->ReconInt(&ySize, 1);
    buffer->ReconInt(&mElementSize, 1);
    int packed = pack;
    buffer->ReconInt(&packed, 1);
    if (buffer->IsReading()) {
        if (!SetSize(xSize, ySize))
            return;
    }
    s8 *at = (s8 *)mRows[0];
    s8 *end = (s8 *)mRows[mXSize - 1] + mYSize * mElementSize;
    if (!packed) {
        buffer->Recon8(at, end - at);
    } else if (buffer->IsWriting()) {
        while (at < end) {
            s8 *scan = at;
            int same = 0;
            while (scan < end) {
                same = 1;
                while (scan + same < end && scan[same] == scan[0])
                    same++;
                if (same >= 8)
                    break;
                scan += same;
            }
            int run;
            int repeat;
            if (scan == at) {
                run = same;
                repeat = 1;
            } else {
                run = scan - at;
                repeat = 0;
            }
            if (run > 0x7fff)
                run = 0x7fff;
            s16 header = run | (repeat ? 0x8000 : 0);
            buffer->Recon16(&header, 1);
            if (repeat)
                buffer->Recon8(at, 1);
            else
                buffer->Recon8(at, run);
            if (buffer->mPos & 1) {
                s8 pad = 0;
                buffer->Recon8(&pad, 1);
            }
            at += run;
        }
    } else {
        while (at < end) {
            u16 header;
            buffer->Recon16((s16 *)&header, 1);
            int run = header & 0x7fff;
            if (header >> 15) {
                buffer->Recon8(at, 1);
                for (int i = 1; i < run; i++)
                    at[i] = at[0];
            } else {
                buffer->Recon8(at, run);
            }
            if (buffer->mPos & 1) {
                s8 pad;
                buffer->Recon8(&pad, 1);
            }
            at += run;
        }
    }
}
