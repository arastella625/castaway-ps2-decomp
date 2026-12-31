#ifndef ENGINE_UTILITY_TGAWRITER_H
#define ENGINE_UTILITY_TGAWRITER_H

#include "common/types.h"
#include "common/EString.h"

class EFile;
class ETexture;

// Wii: TGA_INFO, a TGA file header in memory (0x14 bytes; the 18-byte file form is written by
// SerializeTGAHeader). Offsets from the Wii OpenTGA's field-by-field copy.
struct TGA_INFO {
    u8 mIdLength;       // 0x00
    u8 mColorMapType;   // 0x01
    u8 mImageType;      // 0x02
    u16 mColorMapStart; // 0x04
    u16 mColorMapSize;  // 0x06
    u8 mColorMapDepth;  // 0x08
    u16 mXOrigin;       // 0x0A
    u16 mYOrigin;       // 0x0C
    u16 mWidth;         // 0x0E
    u16 mHeight;        // 0x10
    u8 mBitsPerPixel;   // 0x12
    u8 mDescriptor;     // 0x13

    // Wii: a function, inlined on PS2 (CasNpcEditor). An uncompressed picture of 32 bits a pixel.
    TGA_INFO()
    {
        mIdLength = 0;
        mColorMapType = 0;
        mImageType = 2;
        mColorMapStart = 0;
        mColorMapSize = 0;
        mColorMapDepth = 0;
        mXOrigin = 0;
        mYOrigin = 0;
        mWidth = 0;
        mHeight = 0;
        mBitsPerPixel = 0x20;
        mDescriptor = 8;
    }
};

// Wii: TDF_INFO, what goes into a texture's definition file in place of the defaults: a size of 0
// or an empty text leaves the default. Field names are ours, from the lines WriteTDF puts them in.
struct TDF_INFO {
    int mWidth;             // 0x00
    int mHeight;            // 0x04
    EString mFilter;    // 0x08
    EString mFormat;    // 0x0C
    EString mTile;      // 0x10
    EString mSourceFile; // 0x14

    TDF_INFO() : mWidth(0), mHeight(0) {}
};

// Writes the 18-byte TGA header from info into buffer and returns its size. Our name: the Wii inlines it into
// OpenTGA; PS2 calls it at 0x45FB10, outside TGAWriter's code.
u8 SerializeTGAHeader(const TGA_INFO &info, void *buffer); // 0x45FB10

// Wii: TGAWriter, which writes screenshots and textures as TGA files. No vptr (the Wii
// constructor and destructor are inline and store none).
class TGAWriter {
public:
    EString mName;     // 0x00  the path without an extension
    TGA_INFO mInfo;    // 0x04
    u32 *mPalette;     // 0x18  for a texture with one
    void *mRow;        // 0x1C  one row of pixels; OpenTGA allocates it
    EFile *mFile;      // 0x20

    TGAWriter() : mPalette(0), mRow(0), mFile(0) {}

    // The texture as a TGA file and, if asked, its definition file and its shader's.
    bool Write(const char *name, ETexture *texture, bool writeTDF, bool writeSDF, TDF_INFO *info, bool flag); // 0x4600D0
    bool WriteTGARows(void *pixels, u32 width, u32 height); // 0x4602D8
    bool CloseTGA();                                        // 0x460568
    bool WriteTDF(TDF_INFO *info, bool composite);          // 0x4606A8
    bool WriteSDF(bool flag);                               // 0x461000
    bool OpenTGA(const char *name, TGA_INFO &info);         // 0x464478
    bool WriteFile(const char *name, void *data, u32 size); // 0x464590
};

#endif
