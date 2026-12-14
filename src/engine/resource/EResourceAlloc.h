#ifndef ENGINE_RESOURCE_ERESOURCEALLOC_H
#define ENGINE_RESOURCE_ERESOURCEALLOC_H

// The resource classes' operator new as inlines, for the managers' AllocateAndLoadResource,
// which call the manager's Alloc directly. In the resource files the type-info callback New
// calls an out-of-line copy instead (ERCharacter's at 0x450160), so those files define it
// there and do not include this.
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"
#include "engine/resource/ERFlash.h"
#include "engine/resource/ERModel.h"
#include "engine/resource/ERTexture.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"

inline void *ERAnim::operator new(unsigned int size)
{
    return _animman.Alloc(size, 8);
}

inline void *ERCharacter::operator new(unsigned int size)
{
    return _characterman.Alloc(size, 8);
}

inline void *ERFlash::operator new(unsigned int size)
{
    return _flashman.Alloc(size, 8);
}

inline void *ERModel::operator new(unsigned int size)
{
    return _modelman.Alloc(size, 8);
}

inline void *ERTexture::operator new(unsigned int size)
{
    return _textureman.Alloc(size, 8);
}

inline void *ERFont::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

inline void *ERShader::operator new(unsigned int size)
{
    return _shaderman.Alloc(size, 8);
}

#endif
