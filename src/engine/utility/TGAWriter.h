#ifndef ENGINE_UTILITY_TGAWRITER_H
#define ENGINE_UTILITY_TGAWRITER_H

#include "common/types.h"

class EFile;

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
};

// Writes the 18-byte TGA header from info into buffer. Our name: the Wii inlines it into
// OpenTGA; PS2 calls it at 0x45FB10, outside TGAWriter's code.
void SerializeTGAHeader(const TGA_INFO &info, void *buffer); // 0x45FB10

// Wii: TGAWriter, which writes screenshots and textures as TGA files. No vptr (the Wii
// constructor and destructor are inline and store none).
class TGAWriter {
public:
    u32 field_0x0;     // 0x00
    TGA_INFO mInfo;    // 0x04
    u32 field_0x18;    // 0x18
    void *mRow;        // 0x1C  one row of pixels; OpenTGA allocates it
    EFile *mFile;      // 0x20

    bool OpenTGA(const char *name, TGA_INFO &info);         // 0x464478
    bool WriteFile(const char *name, void *data, u32 size); // 0x464590
};

#endif
