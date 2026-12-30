#include "common/EASTLVector.h"
#include "common/EVec3.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core2/RelMatrixImpl.h"

class EIWallPart;
class KFTRecord;

// More of the game's vector copies, for the units that have no file of their own for them.
VECTOR_INSERT(f32, InlineAllocate, TrivialCopy)
VECTOR_INSERT(KFTRecord *, InlineAllocate, TrivialCopy)
VECTOR_INSERT(EVec3, InlineAllocate, ElementCopy)
VECTOR_RESERVE(EIWallPart *, AlignedAllocate, TrivialCopy)
VECTOR_INSERT_N(RelInt, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(AmbientScorePlayer::ListenerInfo, InlineAllocate, ElementCopy)

// 0x4615D0. The config reader's unit has the game's memcpy in view, so its vector copies through the inlined one.
// 71 of the game's 155 words line up. The game sets the byte count once per path (to 0 on the
// empty one) and saves one register fewer. Tried: the new end from the element count, from one
// byte count, and from a count set on each path, with the copy called or written out in place.
#ifdef NON_MATCHING
#include "engine/utility/ConfigReader.h"
#include "engine/utility/TextureUtils.h"

struct WordCopy : eastl::TrivialCopy {
    template <class T>
    static T *Uninitialized(const T *first, const T *last, T *result)
    {
        u32 size = (const char *)last - (const char *)first;
        return (T *)((char *)CopyWordsOrBytes(result, first, size) + size);
    }
};

VECTOR_INSERT(ConfigReader::Section *, InlineAllocate, WordCopy)
#endif
