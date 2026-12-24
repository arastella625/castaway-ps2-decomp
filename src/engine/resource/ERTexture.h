#ifndef ENGINE_RESOURCE_ERTEXTURE_H
#define ENGINE_RESOURCE_ERTEXTURE_H

#pragma interface

#include "common/types.h"
#include "game/level/EResource.h"
#include "engine/manager/ETextureManager.h"

class EFile;
class ETexture;

// Wii: the renderer; ERTexture::IsSafeToDelete only tests it for null on PS2.
extern void *_pRend; // 0x4A3F3C

// Wii: ERTexture, a texture resource. Fields from the Wii constructor (one word after
// EResource's). PS2 vtable 0x5051A0: the constructor (0x456030) and destructor (0x456080)
// store it.
class ERTexture : public EResource {
public:
    ETexture *mTexture; // 0x14  the graphics device's texture; 0 when not uploaded

    static ETypeInfo m_typeInfo; // 0x5B9610

    // Wii: textures are freed back to _textureman; the PS2 destructor calls it inline.
    void operator delete(void *block) { _textureman.Free(block); }

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERTexture();                 // 0x456080
    virtual void Load(EFile &file);       // 0x456228
    virtual bool IsSafeToDelete();
    virtual void Refresh(EFile *file);    // 0x456180

    void Attach(ETexture *texture);       // 0x456100
    void Deallocate();                    // 0x456138
    void LoadFromFile(EFile *file);       // 0x449B80
    void Load(u8 *data);                  // 0x4562D8
    void LoadFromMemory(u8 *data);        // 0x449E70

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x452E08
    void *operator new(unsigned int size, void *place); // 0x452E38
    ERTexture();                                        // 0x456030
    static EStorable *New();                            // 0x452D00
    static void Construct(ERTexture *object);           // 0x452D28
    static void Destruct(ERTexture *object);            // 0x452D50
};

#endif
