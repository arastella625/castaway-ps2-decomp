#ifndef GAME_CAS_RELEASEMACROS_H
#define GAME_CAS_RELEASEMACROS_H

// Two things Create-a-Sim lets go of, as macros in the original too: GCC treats the body of a
// do { } while (0) as a loop, and the game's code shows it. ~CasScene loads the resource after
// its vtable stores, CharacterImageMaker::OverrideBackground has a nop after the block, and
// SetFaceImage's registers count the references twice. Names ours.

// Drops a reference to an EResource.
#define RELEASE_RESOURCE(resource)                                                                 \
    do {                                                                                           \
        if (resource) {                                                                            \
            ((EResource *)resource)->DelRef();                                                     \
            resource = 0;                                                                          \
        }                                                                                          \
    } while (0)

// Deletes an object or an array, and drops a reference to a COM-style interface.
#define DELETE_OBJECT(object)                                                                      \
    do {                                                                                           \
        delete object;                                                                             \
        object = 0;                                                                                \
    } while (0)

#define DELETE_ARRAY(array)                                                                        \
    do {                                                                                           \
        delete[] array;                                                                            \
        array = 0;                                                                                 \
    } while (0)

#define RELEASE_INTERFACE(object)                                                                  \
    do {                                                                                           \
        if (object) {                                                                              \
            object->Release();                                                                     \
            object = 0;                                                                            \
        }                                                                                          \
    } while (0)

// Destroys a graphics object, and waits for the device when it is still being used.
#define DESTROY_GFX(resource)                                                                      \
    do {                                                                                           \
        if (resource) {                                                                            \
            bool flush = _pGfx->NeedFlushToDestroy(resource);                                      \
            _pGfx->Destroy(resource);                                                              \
            if (flush)                                                                             \
                _pGfx->Flush();                                                                    \
            resource = 0;                                                                          \
        }                                                                                          \
    } while (0)

#endif
