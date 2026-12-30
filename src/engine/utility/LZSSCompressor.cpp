#include "engine/utility/LZSSCompressor.h"
#include "base/core/engine/dependencies/EAHeap.h"

// The variables have the Wii's names, which are LZSS.C's own; the game has them as statics.
enum {
    N = 4096,      // the ring buffer's size
    F = 18,        // the longest match
    THRESHOLD = 2, // shorter matches are written as plain bytes
    NIL = N        // no node
};

extern u8 *text_buf;         // 0x5A89B0  the ring buffer, with the first F - 1 bytes repeated
extern int match_position;   // 0x5A89B4
extern int match_length;     // 0x5A89B8
extern u16 *lson;            // 0x5A89BC
extern u16 *rson;            // 0x5A89C0
extern u16 *dad;             // 0x5A89C4
extern unsigned long textsize; // 0x4A41A0
extern unsigned long codesize; // 0x4A41A8
extern u8 *gInBuffer;        // 0x4A41B0
extern u8 *gInBufferEnd;     // 0x4A41B4
extern u8 *gOutBuffer;       // 0x4A41B8
extern u8 *gOutBufferEnd;    // 0x4A41BC
extern bool gIsOutBufferFull; // 0x4A41C0

static inline int GetByte()
{
    if (gInBuffer == gInBufferEnd)
        return -1;
    return *gInBuffer++;
}

static inline void PutByte(int c)
{
    if (gOutBuffer == gOutBufferEnd)
        gIsOutBufferFull = true;
    else
        *gOutBuffer++ = c;
}

static inline void InitTree()
{
    int i;
    for (i = N + 1; i <= N + 256; i++)
        rson[i] = NIL;
    for (i = 0; i < N; i++)
        dad[i] = NIL;
}

// Adds the string at `r` to its tree and leaves the longest match in match_position and
// match_length. A match of the full length replaces the older node.
void InsertNode(int r)
{
    int cmp = 1;
    u8 *key = &text_buf[r];
    int p = N + 1 + key[0];
    rson[r] = lson[r] = NIL;
    match_length = 0;
    for (;;) {
        if (cmp >= 0) {
            if (rson[p] != NIL) {
                p = rson[p];
            } else {
                rson[p] = r;
                dad[r] = p;
                return;
            }
        } else {
            if (lson[p] != NIL) {
                p = lson[p];
            } else {
                lson[p] = r;
                dad[r] = p;
                return;
            }
        }
        int i;
        for (i = 1; i < F; i++)
            if ((cmp = key[i] - text_buf[p + i]) != 0)
                break;
        if (i > match_length) {
            match_position = p;
            if ((match_length = i) >= F)
                break;
        }
    }
    dad[r] = dad[p];
    lson[r] = lson[p];
    rson[r] = rson[p];
    dad[lson[p]] = r;
    dad[rson[p]] = r;
    if (rson[dad[p]] == p)
        rson[dad[p]] = r;
    else
        lson[dad[p]] = r;
    dad[p] = NIL;
}

void DeleteNode(int p)
{
    int q;
    if (dad[p] == NIL)
        return;
    if (rson[p] == NIL) {
        q = lson[p];
    } else if (lson[p] == NIL) {
        q = rson[p];
    } else {
        q = lson[p];
        if (rson[q] != NIL) {
            do {
                q = rson[q];
            } while (rson[q] != NIL);
            rson[dad[q]] = lson[q];
            dad[lson[q]] = dad[q];
            lson[q] = lson[p];
            dad[lson[p]] = q;
        }
        rson[q] = rson[p];
        dad[rson[p]] = q;
    }
    dad[q] = dad[p];
    if (rson[dad[p]] == p)
        rson[dad[p]] = q;
    else
        lson[dad[p]] = q;
    dad[p] = NIL;
}

// Not measured: the build refuses it. The loop that inserts the first strings is short and its
// closing branch has an unfilled delay slot, which tools/asm_filter.py does not handle; HANDOFF.md
// records the same gap for cXObject::Simulate.
#ifdef NON_MATCHING
int LZSSCompressor::Encode(u8 *in, int inSize, u8 *out, int outSize)
{
    gInBuffer = in;
    gInBufferEnd = in + inSize;
    gOutBuffer = out;
    gOutBufferEnd = out + outSize;
    gIsOutBufferFull = false;
    textsize = 0;
    codesize = 0;
    text_buf = (u8 *)MainHeap()->MallocWrapper(N + F - 1, 0);
    lson = (u16 *)MainHeap()->MallocWrapper((N + 1) * sizeof(u16), 0);
    rson = (u16 *)MainHeap()->MallocWrapper((N + 257) * sizeof(u16), 0);
    dad = (u16 *)MainHeap()->MallocWrapper((N + 1) * sizeof(u16), 0);

    int i, c, len, r, s, last_match_length, code_buf_ptr;
    u8 code_buf[17], mask;
    InitTree();
    code_buf[0] = 0;
    code_buf_ptr = mask = 1;
    s = 0;
    r = N - F;
    for (i = s; i < r; i++)
        text_buf[i] = 0;
    for (len = 0; len < F && (c = GetByte()) != -1; len++)
        text_buf[r + len] = c;
    if ((textsize = len) == 0)
        return 0;
    for (i = 1; i <= F; i++)
        InsertNode(r - i);
    InsertNode(r);
    do {
        if (match_length > len)
            match_length = len;
        if (match_length <= THRESHOLD) {
            match_length = 1;
            code_buf[0] |= mask;
            code_buf[code_buf_ptr++] = text_buf[r];
        } else {
            code_buf[code_buf_ptr++] = (u8)match_position;
            code_buf[code_buf_ptr++] =
                (u8)(((match_position >> 4) & 0xF0) | (match_length - (THRESHOLD + 1)));
        }
        if ((mask <<= 1) == 0) {
            for (i = 0; i < code_buf_ptr; i++)
                PutByte(code_buf[i]);
            codesize += code_buf_ptr;
            code_buf[0] = 0;
            code_buf_ptr = mask = 1;
        }
        last_match_length = match_length;
        for (i = 0; i < last_match_length && (c = GetByte()) != -1; i++) {
            DeleteNode(s);
            text_buf[s] = c;
            if (s < F - 1)
                text_buf[s + N] = c;
            s = (s + 1) & (N - 1);
            r = (r + 1) & (N - 1);
            InsertNode(r);
        }
        while (i++ < last_match_length) {
            DeleteNode(s);
            s = (s + 1) & (N - 1);
            r = (r + 1) & (N - 1);
            if (--len)
                InsertNode(r);
        }
    } while (len > 0);
    if (code_buf_ptr > 1) {
        for (i = 0; i < code_buf_ptr; i++)
            PutByte(code_buf[i]);
        codesize += code_buf_ptr;
    }

    MainHeap()->Free(text_buf);
    MainHeap()->Free(lson);
    MainHeap()->Free(rson);
    MainHeap()->Free(dad);
    if (gIsOutBufferFull)
        return -1;
    return codesize;
}
#endif

int LZSSCompressor::Decode(u8 *in, int inSize, u8 *out, int outSize)
{
    gInBuffer = in;
    gInBufferEnd = in + inSize;
    gOutBuffer = out;
    gOutBufferEnd = out + outSize;
    gIsOutBufferFull = false;
    textsize = 0;
    codesize = 0;
    text_buf = (u8 *)MainHeap()->MallocWrapper(N + F - 1, 0);

    int i, j, k, r, c;
    u32 flags;
    for (i = 0; i < N - F; i++)
        text_buf[i] = 0;
    r = N - F;
    flags = 0;
    for (;;) {
        if (((flags >>= 1) & 256) == 0) {
            if ((c = GetByte()) == -1)
                break;
            flags = c | 0xFF00;
        }
        if (flags & 1) {
            if ((c = GetByte()) == -1)
                break;
            PutByte(c);
            text_buf[r++] = c;
            r &= N - 1;
        } else {
            if ((i = GetByte()) == -1)
                break;
            if ((j = GetByte()) == -1)
                break;
            i |= (j & 0xF0) << 4;
            j = (j & 0x0F) + THRESHOLD;
            for (k = 0; k <= j; k++) {
                c = text_buf[(i + k) & (N - 1)];
                PutByte(c);
                text_buf[r++] = c;
                r &= N - 1;
            }
        }
    }

    MainHeap()->Free(text_buf);
    if (gIsOutBufferFull)
        return -1;
    return gOutBuffer - out;
}
