#include "base/core/EMemoryStream.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/level/EStorable.h"

// EMemoryStream.cpp has the out-of-line copies.
inline EMemoryWriteStream::~EMemoryWriteStream()
{
    mBlocks.FreeAll();
}

inline EMemoryReadStream::~EMemoryReadStream()
{
}

// Writes the object to memory in blocks, joins the blocks, and reads the object back from them.
EStorable *EStorable::CreateCopy() const
{
    EStorable *copy;
    u8 *data;
    {
        EMemoryWriteStream writer;
        writer << (EStorable *)this;
        data = writer.CopyData();
    }
    {
        EMemoryReadStream reader(data);
        reader >> copy;
    }
    MainHeap()->Free(data);
    return copy;
}
