#include "common/EASTLVector.h"
#include "engine/resource/ERAmbientScore.h"
#include "engine/resource/ERSoundTrackData.h"
#include "engine/resource/REffectsAttachment.h"

// The sound list's copy, whose memory comes straight from the debug operator new[] here.
template <>
inline eastl::vector<u32, eastl::allocator>::vector(const eastl::vector<u32, eastl::allocator> &other)
    : mAllocator(other.mAllocator)
{
    const unsigned int n = other.size();
    mpBegin = eastl::InlineAllocate::Allocate(*this, n);
    mpEnd = mpBegin;
    mpCapacity = mpBegin + n;
    mpEnd = eastl::TrivialCopy::Uninitialized(other.mpBegin, other.mpEnd, mpBegin);
}

// Compiler-generated in the original: one member after another.
ERAmbientSound::ERAmbientSound(const ERAmbientSound &other)
    : mPosition(other.mPosition), mOtherCorner(other.mOtherCorner), mVolume(other.mVolume), mFlags(other.mFlags),
      mPlacement(other.mPlacement), mProbability(other.mProbability), mDistance(other.mDistance),
      mStartHour(other.mStartHour), mEndHour(other.mEndHour), mDirection(other.mDirection),
      mDirectionRange(other.mDirectionRange), mSpeed(other.mSpeed), mSounds(other.mSounds)
{
}

// The copies of vector::DoInsertValues that the resource unity has, for the lists its Load
// functions resize.
VECTOR_INSERT_N(ERAmbientSound, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(SndInstruction, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(AttachmentNodeV1, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(AttachmentNode, AlignedAllocate, ElementCopy)
