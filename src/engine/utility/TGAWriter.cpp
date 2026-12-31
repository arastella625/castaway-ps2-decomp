#include "engine/utility/TGAWriter.h"
#include "engine/utility/TextureUtils.h"
#include "engine/graphics/ETexture.h"
#include "base/core/EFileSystem.h"
#include "common/StringFunctions.h"
#include "game/simulator/core2/TreeStack.h"

// Device 2 and access 0x80000000, as both functions pass them to create a file for writing.
#define TGA_DEVICE ((EFile::DeviceType)2)
#define TGA_ACCESS ((EFile::AccessMode)0x80000000)

// Creates the file, keeps a copy of the header and writes it; the row buffer holds one row.
bool TGAWriter::OpenTGA(const char *name, TGA_INFO &info)
{
    u32 rowSize = info.mWidth * (info.mBitsPerPixel >> 3);
    mRow = MainHeap()->MallocWrapper(rowSize, 0);
    if (!mRow)
        return false;
    if (!_eorFileSys.Create(mFile, name, "w", TGA_DEVICE, TGA_ACCESS, 0)) {
        MainHeap()->Free(mRow);
        return false;
    }
    mInfo = info;
    SerializeTGAHeader(info, mRow);
    mFile->Write(mRow, 18);
    return true;
}

// PS2 only: the data cache is written back first (FlushCache(0)), so a buffer the DMA wrote
// is read from memory.
bool TGAWriter::WriteFile(const char *name, void *data, u32 size)
{
    FlushCache(0);
    bool ok = false;
    EFile *file = 0;
    if (_eorFileSys.Create(file, name, "w", TGA_DEVICE, TGA_ACCESS, 0)) {
        ok = file->Write(data, size) == size;
        _eorFileSys.Destroy(file);
    }
    return ok;
}

bool TGAWriter::Write(const char *name, ETexture *texture, bool writeTDF, bool writeSDF, TDF_INFO *info, bool flag)
{
    if (!texture || !name || !strlen(name))
        return false;
    bool swizzled = false;
    if (texture->mDef.mFlags & 0x80) {
        swizzled = true;
        texture->ClearSwizzleFlag();
    }
    bool hasPalette = texture->mDef.field_0x19 ? true : false;
    texture->UpdateBegin(1);
    u32 *palette = 0;
    if (hasPalette)
        palette = (u32 *)texture->UpdatePalette();
    int a = 0;
    int b = 0;
    void *pixels = texture->UpdateMipLevel(0, a, b);
    mName = name;
    mName.MakeLower();
    mPalette = palette;
    mInfo.mWidth = texture->mDef.mWidth;
    mInfo.mHeight = texture->mDef.mHeight;
    EString path;
    path.Format("%s.tga", mName.data);
    OpenTGA(path.data, mInfo);
    WriteTGARows(pixels, mInfo.mWidth, mInfo.mHeight);
    CloseTGA();
    texture->UpdateEnd();
    if (swizzled)
        texture->SetSwizzleFlag();
    if (writeTDF)
        WriteTDF(info, flag);
    if (writeSDF)
        WriteSDF(flag);
    return true;
}

// The console's red, green, blue, alpha to the file's order, with 0x80 (its opaque) as 0xFF.
// Name ours.
static inline void PackColor(const u8 *c, u32 &pixel)
{
    u8 alpha = c[3];
    if (alpha == 0x80)
        alpha = 0xFF;
    else
        alpha = alpha * 2;
    pixel = (alpha << 24) | (c[0] << 16) | (c[1] << 8) | c[2];
}
bool TGAWriter::WriteTGARows(void *pixels, u32 width, u32 height)
{
    if (!mRow || !mFile)
        return false;
    u32 pixel = 0;
    if (mPalette) {
        for (u32 y = 0; y < height; y++) {
            u32 *out = (u32 *)mRow;
            for (u32 x = 0; x < width; x++) {
                u32 color = mPalette[((u8 *)pixels)[y * width + x]];
                pixel = color;
                u8 c[4];
                TextureUtils::ColorToArray32(color, c);
                PackColor(c, pixel);
                *out++ = pixel;
            }
            mFile->Write(mRow, width * 4);
        }
    } else {
        for (u32 y = 0; y < height; y++) {
            u32 *out = (u32 *)mRow;
            for (u32 x = 0; x < width; x++) {
                u32 color = ((u32 *)pixels)[y * width + x];
                pixel = color;
                u8 c[4];
                TextureUtils::ColorToArray32(color, c);
                PackColor(c, pixel);
                *out++ = pixel;
            }
            mFile->Write(mRow, width * 4);
        }
    }
    return true;
}

// The file ends with the footer of the format's second version: no extensions.
bool TGAWriter::CloseTGA()
{
    if (mFile) {
        if (mRow) {
            char footer[26] = "\0\0\0\0\0\0\0\0TRUEVISION-XFILE.";
            CopyWordsOrBytes(mRow, footer, sizeof(footer));
            mFile->Write(mRow, sizeof(footer));
        }
        _eorFileSys.Destroy(mFile);
        mFile = 0;
    }
    if (mRow) {
        MainHeap()->Free(mRow);
        mRow = 0;
    }
    return true;
}

static inline EString operator+(const char *text, const EString &string)
{
    return EString(text, string.data);
}

// The texture definition the build tools read, with a section for each console.
bool TGAWriter::WriteTDF(TDF_INFO *info, bool composite)
{
    EString path;
    path.Format("%s.tdf", mName.data);
    EString text;
    EString width;
    EString height;
    EString doubleWidth;
    EString doubleHeight;
    EString filter("LancZos3");
    EString format("Index256");
    EString tile("Tile");
    EString sourceFile("");
    width.Convert(mInfo.mWidth);
    height.Convert(mInfo.mHeight);
    doubleWidth.Convert(mInfo.mWidth * 2);
    doubleHeight.Convert(mInfo.mHeight * 2);
    if (info) {
        if (info->mWidth) {
            width.Convert(info->mWidth);
            doubleWidth.Convert(info->mWidth * 2);
        }
        if (info->mHeight) {
            height.Convert(info->mHeight);
            doubleHeight.Convert(info->mHeight * 2);
        }
        if (*info->mFilter.data)
            filter = info->mFilter.data;
        if (*info->mFormat.data)
            format = info->mFormat.data;
        if (*info->mTile.data)
            tile = info->mTile.data;
        if (*info->mSourceFile.data)
            sourceFile = info->mSourceFile.data;
    }
    text = "Version=4\n";
    text += "MinorVersion=0\n";
    text += ("PS2:Width=" + width + "\n").c_str();
    text += ("PS2:Height=" + height + "\n").c_str();
    text += ("PS2:Filter=" + filter + "\n").c_str();
    text += ("PS2:Format=" + format + "\n").c_str();
    text += "PS2:Trilinear=True\n";
    text += "PS2:Mipmap=False\n";
    text += "PS2:Composite=False\n";
    text += ("PS2:U=" + tile + "\n").c_str();
    text += ("PS2:V=" + tile + "\n").c_str();
    if (composite) {
        text += ("XBox:Width=" + doubleWidth + "\n").c_str();
        text += ("XBox:Height=" + doubleHeight + "\n").c_str();
    } else {
        text += ("XBox:Width=" + width + "\n").c_str();
        text += ("XBox:Height=" + height + "\n").c_str();
    }
    text += ("XBox:Filter=" + filter + "\n").c_str();
    text += ("XBox:Format=" + format + "\n").c_str();
    text += "XBox:Trilinear=True\n";
    text += "XBox:Mipmap=False\n";
    text += "XBox:Composite=False\n";
    text += ("XBox:U=" + tile + "\n").c_str();
    text += ("XBox:V=" + tile + "\n").c_str();
    text += ("NGC:Width=" + width + "\n").c_str();
    text += ("NGC:Height=" + height + "\n").c_str();
    text += ("NGC:Filter=" + filter + "\n").c_str();
    text += ("NGC:Format=" + format + "\n").c_str();
    text += "NGC:Trilinear=True\n";
    text += "NGC:Mipmap=False\n";
    if (composite)
        text += "NGC:Composite=False\n";
    else
        text += "NGC:Composite=True\n";
    text += ("NGC:U=" + tile + "\n").c_str();
    text += ("NGC:V=" + tile + "\n").c_str();
    text += ("SourceFile=" + sourceFile + "\n").c_str();
    return WriteFile(path.c_str(), (void *)text.c_str(), text.GetLength());
}

// The shader definition for the texture: one that blends or, without the flag, one that doesn't.
bool TGAWriter::WriteSDF(bool flag)
{
    EString path;
    path.Format("%s.sdf", mName.data);
    EString text;
    if (flag) {
        text += "Version=3\n";
        text += "MinorVersion=0\n";
        text += "AmbientColor=[R=255, G=255, B=255]\n";
        text += "AmbientScale=1\n";
        text += "BackfaceCull=False\n";
        text += "DiffuseColor=[R=255, G=255, B=255]\n";
        text += "DiffuseScale=1\n";
        text += "FaceCamera=Normal\n";
        text += "FrontfaceCull=False\n";
        text += "LightOtherSide=False\n";
        text += "PassCount=1\n";
        text += "RuntimeLight=False\n";
        text += "Shadow=Normal\n";
        text += "Sort=Objects\n";
        text += "SortOffset=0\n";
        text += "0:AlphaBlendEnabled=True\n";
        text += "0:AlphaTest=True\n";
        text += "0:AlphaTestThreshold=0.01\n";
        text += "0:BlendEquation=[Src,Src,Src,Src,1]\n";
        text += "0:FramesPerTexture=1\n";
        text += "0:GouraudShaded=False\n";
        text += "0:MipmapShift=1\n";
        text += "0:Projection=Side\n";
        text += "0:RenderMode=Modulate\n";
        text += "0:SequenceCount=0\n";
        text += "0:TextureCoordinateSource=First\n";
        text += "0:TextureCount=1\n";
        text += "0:TextureName0=";
        text += mName.ExtractFilename().c_str();
        text += ".tga\n";
        text += "0:TextureSequence=\n";
        text += "0:UOffset=0\n";
        text += "0:UScale=1\n";
        text += "0:UScroll=0\n";
        text += "0:VOffset=0\n";
        text += "0:VScale=1\n";
        text += "0:VScroll=0\n";
        text += "0:ZTest=False\n";
        text += "0:ZWrite=False\n";
    } else {
        text = "Version=3\n";
        text += "MinorVersion=0\n";
        text += "AmbientColor=[R=255, G=255, B=255]\n";
        text += "AmbientScale=1\n";
        text += "BackfaceCull=False\n";
        text += "DiffuseColor=[R=255, G=255, B=255]\n";
        text += "DiffuseScale=1\n";
        text += "FaceCamera=Normal\n";
        text += "FrontfaceCull=False\n";
        text += "LightOtherSide=False\n";
        text += "PassCount=1\n";
        text += "RuntimeLight=False\n";
        text += "Shadow=Normal\n";
        text += "Sort=Objects\n";
        text += "SortOffset=0\n";
        text += "0:AlphaBlendEnabled=True\n";
        text += "0:AlphaTest=False\n";
        text += "0:AlphaTestThreshold=0.01\n";
        text += "0:BlendEquation=[Src,Dst,Src,Dst,1]\n";
        text += "0:FramesPerTexture=1\n";
        text += "0:GouraudShaded=True\n";
        text += "0:MipmapShift=0\n";
        text += "0:Projection=Side\n";
        text += "0:RenderMode=Modulate\n";
        text += "0:SequenceCount=0\n";
        text += "0:TextureCoordinateSource=First\n";
        text += "0:TextureCount=1\n";
        text += "0:TextureName0=";
        text += mName.ExtractFilename().c_str();
        text += ".tga\n";
        text += "0:TextureSequence=\n";
        text += "0:UOffset=0\n";
        text += "0:UScale=1\n";
        text += "0:UScroll=0\n";
        text += "0:VOffset=0\n";
        text += "0:VScale=1\n";
        text += "0:VScroll=0\n";
        text += "0:ZTest=True\n";
        text += "0:ZWrite=True\n";
    }
    return WriteFile(path.c_str(), (void *)text.c_str(), text.GetLength());
}

// Copies by words if the address and the size allow it. Names of the two helpers are ours.
static inline void CopyBytes(void *to, const void *from, int size)
{
    if ((((u32)to | size) & 3) == 0) {
        u32 *out = (u32 *)to;
        const u32 *in = (const u32 *)from;
        size /= 4;
        do {
            *out++ = *in++;
        } while (--size);
    } else {
        u8 *out = (u8 *)to;
        const u8 *in = (const u8 *)from;
        do {
            *out++ = *in++;
        } while (--size);
    }
}

template <class T>
static inline void PutValue(u8 *&to, T value)
{
    CopyBytes(to, &value, sizeof(T));
    to += sizeof(T);
}

u8 SerializeTGAHeader(const TGA_INFO &info, void *buffer)
{
    u8 *to = (u8 *)buffer;
    PutValue(to, info.mIdLength);
    PutValue(to, info.mColorMapType);
    PutValue(to, info.mImageType);
    PutValue(to, info.mColorMapStart);
    PutValue(to, info.mColorMapSize);
    PutValue(to, info.mColorMapDepth);
    PutValue(to, info.mXOrigin);
    PutValue(to, info.mYOrigin);
    PutValue(to, info.mWidth);
    PutValue(to, info.mHeight);
    PutValue(to, info.mBitsPerPixel);
    PutValue(to, info.mDescriptor);
    int size = to - (u8 *)buffer;
    return size;
}
