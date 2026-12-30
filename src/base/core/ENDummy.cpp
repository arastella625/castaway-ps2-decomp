#include "base/core/ENDummy.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"

extern "C" void *memcpy(void *to, const void *from, unsigned int size);
extern "C" char *strcpy(char *to, const char *from);
extern "C" unsigned int strlen(const char *text);

// EMat4's stream operators, inlined in this file's functions on PS2 too.
static inline void WriteMatrix(EStream &stream, const EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            stream << mat.m[i][j];
    }
}
static inline void ReadMatrix(EStream &stream, EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            stream >> mat.m[i][j];
    }
}

// Through pointers without a type, so the copy stays a call.
static inline void Copy(void *to, const void *from, int size)
{
    memcpy(to, from, size);
}

// Takes the spaces out of a camera's name.
inline void ENCamera::StripName()
{
    char name[0x40];
    strcpy(name, mName);
    int length = 0;
    for (int i = 0; i < (int)strlen(name); i++) {
        if (name[i] != ' ')
            mName[length++] = name[i];
    }
    mName[length] = 0;
}

ENDummy::ENDummy()
{
    mName[0] = 0;
    field_0x40 = 0;
    field_0x44 = 0;
}

ENDummy::~ENDummy()
{
}

ENCamera::ENCamera()
{
    mName[0] = 0;
    field_0x40 = 0;
    field_0x44 = 0;
}

ENCamera::~ENCamera()
{
}

void ENCamera::Write(EStream &stream)
{
    stream << 0;
    stream.Write(mName, sizeof(mName));
    stream << field_0x40;
    stream << field_0x44;
    for (int i = 0; i < field_0x44; i++) {
        ENCameraPoint &point = mPoints[i];
        stream << point.field_0x0;
        stream << point.field_0x4;
        WriteMatrix(stream, point.field_0x10);
        stream << point.field_0x50;
        stream << point.field_0x54;
        stream << point.field_0x58;
        stream << point.field_0x5c;
    }
}

void ENCamera::Read(EStream &stream)
{
    int version;
    stream >> version;
    if (version == 0) {
        stream.Read(mName, sizeof(mName));
        stream >> field_0x40;
        stream >> field_0x44;
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENCameraPoint &point = mPoints[i];
            stream >> point.field_0x0;
            stream >> point.field_0x4;
            ReadMatrix(stream, point.field_0x10);
            stream >> point.field_0x50;
            stream >> point.field_0x54;
            stream >> point.field_0x58;
            stream >> point.field_0x5c;
        }
        StripName();
    }
}

void ENCamera::Read(EFile *file)
{
    int version;
    file->Read(&version, 4);
    if (version == 0) {
        file->Read(mName, sizeof(mName));
        file->Read(&field_0x40, 4);
        file->Read(&field_0x44, 4);
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENCameraPoint &point = mPoints[i];
            file->Read(&point.field_0x0, 4);
            file->Read(&point.field_0x4, sizeof(point.field_0x4));
            file->Read(&point.field_0x10, sizeof(point.field_0x10));
            file->Read(&point.field_0x50, 4);
            file->Read(&point.field_0x54, 4);
            file->Read(&point.field_0x58, 4);
            file->Read(&point.field_0x5c, 4);
        }
        StripName();
    }
}

int ENCamera::Read(u8 *data)
{
    u8 *start = data;
    int version;
    Copy(&version, data, 4);
    data += 4;
    if (version == 0) {
        Copy(mName, data, sizeof(mName));
        data += sizeof(mName);
        Copy(&field_0x40, data, 4);
        data += 4;
        Copy(&field_0x44, data, 4);
        data += 4;
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENCameraPoint &point = mPoints[i];
            Copy(&point.field_0x0, data, 4);
            data += 4;
            Copy(&point.field_0x4, data, sizeof(point.field_0x4));
            data += sizeof(point.field_0x4);
            Copy(&point.field_0x10, data, sizeof(point.field_0x10));
            data += sizeof(point.field_0x10);
            Copy(&point.field_0x50, data, 4);
            data += 4;
            Copy(&point.field_0x54, data, 4);
            data += 4;
            Copy(&point.field_0x58, data, 4);
            data += 4;
            Copy(&point.field_0x5c, data, 4);
            data += 4;
        }
        StripName();
    }
    return data - start;
}

void ENDummy::Write(EStream &stream)
{
    stream << 0;
    stream.Write(mName, sizeof(mName));
    stream << field_0x40;
    stream << field_0x44;
    for (int i = 0; i < field_0x44; i++) {
        ENDummyPoint &point = mPoints[i];
        stream << point.field_0x0;
        stream << point.field_0x4;
        WriteMatrix(stream, point.field_0x10);
    }
}

void ENDummy::Read(EStream &stream)
{
    int version;
    stream >> version;
    if (version == 0) {
        stream.Read(mName, sizeof(mName));
        stream >> field_0x40;
        stream >> field_0x44;
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENDummyPoint &point = mPoints[i];
            stream >> point.field_0x0;
            stream >> point.field_0x4;
            ReadMatrix(stream, point.field_0x10);
        }
    }
}

void ENDummy::Read(EFile *file)
{
    int version;
    file->Read(&version, 4);
    if (version == 0) {
        file->Read(mName, sizeof(mName));
        file->Read(&field_0x40, 4);
        file->Read(&field_0x44, 4);
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENDummyPoint &point = mPoints[i];
            file->Read(&point.field_0x0, 4);
            file->Read(&point.field_0x4, sizeof(point.field_0x4));
            file->Read(&point.field_0x10, sizeof(point.field_0x10));
        }
    }
}

int ENDummy::Read(u8 *data)
{
    u8 *start = data;
    int version;
    Copy(&version, data, 4);
    data += 4;
    if (version == 0) {
        Copy(mName, data, sizeof(mName));
        data += sizeof(mName);
        Copy(&field_0x40, data, 4);
        data += 4;
        Copy(&field_0x44, data, 4);
        data += 4;
        mPoints.SetSize(field_0x44, 0);
        for (int i = 0; i < field_0x44; i++) {
            ENDummyPoint &point = mPoints[i];
            Copy(&point.field_0x0, data, 4);
            data += 4;
            Copy(&point.field_0x4, data, sizeof(point.field_0x4));
            data += sizeof(point.field_0x4);
            Copy(&point.field_0x10, data, sizeof(point.field_0x10));
            data += sizeof(point.field_0x10);
        }
    }
    return data - start;
}
