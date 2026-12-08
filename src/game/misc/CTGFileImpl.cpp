#include "game/misc/CTGFileImpl.h"
#include "common/StringFunctions.h"

const char *CTGFileImpl::GetName()
{
    return mName.c_str();
}

CTGFileImpl::~CTGFileImpl()
{
    if (mFile) {
        efclose(mFile);
    }
    mFile = 0;
    FlushCache();
}

// Wii: the size is found by seeking to the end and back.
int CTGFileImpl::GetSize()
{
    int position = eftell(mFile);
    efseek(mFile, 0, 2);
    int size = eftell(mFile);
    efseek(mFile, position, 0);
    return size;
}

bool CTGFileImpl::IsWritable()
{
    return false;
}

int CTGFileImpl::Read(void *buffer, int size)
{
    if (mFile) {
        return efread(buffer, 1, size, mFile);
    }
    return 0;
}

int CTGFileImpl::Write(void *buffer, int size)
{
    return 0;
}

int CTGFileImpl::Seek(int position)
{
    efseek(mFile, position, 0);
    return 1;
}

int CTGFileImpl::Tell()
{
    if (mFile) {
        return eftell(mFile);
    }
    return 0;
}

int CTGFileImpl::SetSize(int size)
{
    return 0;
}

int CTGFileImpl::Flush()
{
    return 0;
}

int CTGFileImpl::FlushCache()
{
    return 1;
}

bool CTGFileImpl::ReadBytes(u8 *buffer, int size)
{
    return Read(buffer, size) != 0;
}

bool CTGFileImpl::WriteBytes(u8 *buffer, int size)
{
    return Write(buffer, size) == size;
}

bool CTGFileImpl::ReadByte(u8 *value)
{
    return ReadBytes(value, 1);
}

bool CTGFileImpl::WriteByte(u8 value)
{
    return WriteBytes(&value, 1);
}

bool CTGFileImpl::ReadInteger(int *value)
{
    return ReadBytes((u8 *)value, 4);
}

bool CTGFileImpl::WriteInteger(int value)
{
    return WriteBytes((u8 *)&value, 4);
}

bool CTGFileImpl::ReadFloat(f32 *value)
{
    return ReadBytes((u8 *)value, 4);
}

bool CTGFileImpl::WriteFloat(f32 value)
{
    return WriteBytes((u8 *)&value, 4);
}

// Wii: a length byte, or 0xFF and a whole int for long strings, then the characters. The
// size argument is not checked.
bool CTGFileImpl::ReadString(char *buffer, int size)
{
    u8 shortLength;
    int length;
    if (!ReadByte(&shortLength)) {
        return false;
    }
    if (shortLength == 0xFF) {
        ReadInteger(&length);
    } else {
        length = shortLength;
    }
    if (ReadBytes((u8 *)buffer, length)) {
        buffer[length] = 0;
        return true;
    }
    return false;
}

bool CTGFileImpl::WriteString(const char *text)
{
    int length = strlen(text);
    if (length < 0xFF) {
        if (!WriteByte(length)) {
            return false;
        }
    } else {
        if (!WriteByte(0xFF) || !WriteInteger(length)) {
            return false;
        }
    }
    return WriteBytes((u8 *)text, length);
}
