#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/ERTexture.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "common/eastl.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"

void ERTexture::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERTexture::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERTexture::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERTexture::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERTexture::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// EResource's destructor is inlined here (EResourceInline.h), then the block goes back to
// _textureman through operator delete.
ERTexture::~ERTexture()
{
    Deallocate();
}

void ERTexture::Attach(ETexture *texture)
{
    Deallocate();
    mTexture = texture;
}

void ERTexture::Deallocate()
{
    _pGfx->Destroy(mTexture);
    mTexture = 0;
}

// A texture already on the device is reloaded between two flushes, so the device is not
// drawing from it while it changes.
void ERTexture::Refresh(EFile *file)
{
    if (file) {
        if (!mTexture) {
            Load(*file);
        } else {
            _pGfx->Flush();
            Load(*file);
            _pGfx->Flush();
        }
    }
}

// 'TXFL' version 9. The header's low 24 bits go to the resource's first bitfield.
void ERTexture::Load(EFile &file)
{
    EDataHeader header;
    if (!header.Read(file, 0x5458464C, 9, 9))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    LoadFromFile(&file);
}

// Wii: a texture is unsafe to delete while the renderer's two current textures include it. The
// PS2 build keeps only the early test: the loop over the renderer's textures is gone, leaving
// two paths that both return true.
bool ERTexture::IsSafeToDelete()
{
    if (mTexture == 0 || _pRend == 0) {
        return true;
    }
    return true;
}

void *ERTexture::operator new(unsigned int size)
{
    return _textureman.Alloc(size, 8);
}

void *ERTexture::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERTexture::New()
{
    return new ERTexture;
}

void ERTexture::Construct(ERTexture *object)
{
    new (object) ERTexture;
}

void ERTexture::Destruct(ERTexture *object)
{
    object->ERTexture::~ERTexture();
}

ERTexture::ERTexture() : mTexture(0)
{
}

void ERTexture::Load(u8 *data)
{
    LoadFromMemory(data + 4);
}

void ERTexture::LoadFromFile(EFile *file)
{
    ETextureDef def;
    file->Read(&def, sizeof(def));
    def.mName = "N/A";
    field_0x10_a = (def.mWidth * def.mHeight * def.mBitsPerPixel + def.field_0x14 * def.field_0x1b) / 8;
    if (mTexture)
        mTexture->Create(def);
    else
        mTexture = _pGfx->CreateTexture(def);
    if (mTexture) {
        mTexture->UpdateBegin(2);
        int width = def.mWidth;
        int height = def.mHeight;
        for (int level = 0; level < 1; level++) {
            int a, b;
            u8 *dest = (u8 *)mTexture->UpdateMipLevel(level, a, b);
            int pitch = a;
            int rowSize = (width * def.mBitsPerPixel + 7) / 8;
            if (rowSize == pitch) {
                file->Read(dest, pitch * height);
            } else {
                for (int y = 0; y < height; y++) {
                    file->Read(dest, rowSize);
                    dest += pitch;
                }
            }
            width >>= 1;
            height >>= 1;
        }
        if (def.field_0x19) {
            void *palette = mTexture->UpdatePalette();
            if (palette)
            {
                u32 size = (def.field_0x14 * def.field_0x1b + 7) / 8;
                file->Read(palette, size);
            }
        }
        mTexture->UpdateEnd();
    }
}

void ERTexture::LoadFromMemory(u8 *data)
{
    ETextureDef def;
    def = *(ETextureDef *)data;
    data += sizeof(ETextureDef);
    def.mName = "N/A";
    field_0x10_a = (def.mWidth * def.mHeight * def.mBitsPerPixel + def.field_0x14 * def.field_0x1b) / 8;
    if (mTexture)
        mTexture->Create(def);
    else
        mTexture = _pGfx->CreateTexture(def);
    if (mTexture) {
        mTexture->UpdateBegin(2);
        int width = def.mWidth;
        int height = def.mHeight;
        for (int level = 0; level < 1; level++) {
            int a, b;
            u8 *dest = (u8 *)mTexture->UpdateMipLevel(level, a, b);
            int pitch = a;
            int rowSize = (width * def.mBitsPerPixel + 7) / 8;
            if (rowSize == pitch) {
                memcpy(dest, data, pitch * height);
                data += pitch * height;
            } else {
                for (int y = 0; y < height; y++) {
                    memcpy(dest, data, rowSize);
                    data += rowSize;
                    dest += pitch;
                }
            }
            width >>= 1;
            height >>= 1;
        }
        if (def.field_0x19) {
            void *palette = mTexture->UpdatePalette();
            if (palette)
                memcpy(palette, data, (def.field_0x14 * def.field_0x1b + 7) / 8);
        }
        mTexture->UpdateEnd();
    }
}
