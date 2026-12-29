#include "engine/utility/ConfigReader.h"
#include "base/core/EFileSystem.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/StringFunctions.h"

extern "C" void *memcpy(void *to, const void *from, unsigned int count);
extern "C" int strnicmp(const char *a, const char *b, unsigned int count); // 0x47DF90

bool ConfigReader::Init(const char *name, u32 device)
{
    EFile *file = 0;
    FlushCache(0);
    if (!_eorFileSys.Create(file, name, "r", (EFile::DeviceType)device, EFile::AccessMode_Any, 0))
        return false;
    u32 size = file->field_0x14;
    char *data = (char *)MainHeap()->MallocWrapper(size + 1, 0);
    if (!data) {
        _eorFileSys.Destroy(file);
        return false;
    }
    u32 read = file->Read(data, size);
    data[size] = 0;
    _eorFileSys.Destroy(file);
    if (read != size) {
        MainHeap()->Free(data);
        return false;
    }
    mSize = size;
    mBuffer = (char *)MainHeap()->MallocWrapper(mSize, 0);
    if (!mBuffer) {
        MainHeap()->Free(data);
        return false;
    }
    mWrite = mBuffer;
    int section = -1;
    char *text = data;
    while (*text) {
        AdvancePastWhiteSpace(text);
        if (!*text)
            break;
        switch (*text) {
        case '[':
            if (AddSection(text))
                section++;
            break;
        case ';':
        case '\r':
        case '\n':
            AdvanceToNextLine(text);
            break;
        default:
            if (section == -1) {
                Section *first = new Section;
                if (first) {
                    first->mName = 0;
                    mSections.push_back(first);
                    section = 0;
                }
            }
            AddItem(text, section);
            break;
        }
    }
    MainHeap()->Free(data);
    return true;
}

inline bool IsWhiteSpace(char c)
{
    bool result = false;
    if (c == ' ' || c == '\t')
        result = true;
    return result;
}

inline void ConfigReader::AdvanceToNextLine(char *&text)
{
    while (*text != '\r' && *text != '\n' && *text)
        text++;
    if (*text == '\r')
        text++;
    if (*text == '\n')
        text++;
}

inline void ConfigReader::AdvancePastWhiteSpace(char *&text)
{
    while (IsWhiteSpace(*text) && *text)
        text++;
}

inline const char *ConfigReader::GetValueInline(int section, int item)
{
    if (section >= 0 && section < (int)mSections.size() && item >= 0 &&
        item < (int)mSections[section]->mItems.size())
        return mSections[section]->mItems[item].mValue;
    return 0;
}

const char *ConfigReader::GetValue(int section, int item)
{
    if (section >= 0 && section < (int)mSections.size() && item >= 0 &&
        item < (int)mSections[section]->mItems.size())
        return mSections[section]->mItems[item].mValue;
    return 0;
}

ConfigReader::~ConfigReader()
{
    for (Section **it = mSections.begin(); it != mSections.end(); ++it)
        delete *it;
    if (mBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
    }
}

bool ConfigReader::AddSection(char *&text)
{
    char *start = ++text;
    while (*text != ']' && *text != '\r' && *text != '\n' && *text)
        text++;
    char *end = text;
    const char *name = 0;
    if (*end == ']') {
        int length = end - start;
        memcpy(mWrite, start, length);
        name = mWrite;
        mWrite += length;
        *mWrite = 0;
        mWrite++;
    }
    if (!name || *text != ']')
        return false;
    AdvanceToNextLine(text);
    Section *section = new Section;
    if (section) {
        section->mName = name;
        mSections.push_back(section);
        return true;
    }
    return false;
}

// Reads a line of the form name=value into the section; both may be in quotes. A name that is
// there already keeps its first value.
// BUG: a line with neither a space nor an = after the name is read past the text's end.
void ConfigReader::AddItem(char *&text, int section)
{
    char *start = text;
    bool quoted = *start == '"';
    char *end = 0;
    if (quoted) {
        start++;
        text++;
        while (*text && *text != '"')
            text++;
        end = text;
    }
    while (!IsWhiteSpace(*text) && *text != '=')
        text++;
    Item item;
    if (*text) {
        int length = text - start;
        if (quoted)
            length = end - start;
        memcpy(mWrite, start, length);
        item.mName = mWrite;
        mWrite += length;
        *mWrite = 0;
        mWrite++;
    }
    AdvancePastWhiteSpace(text);
    if (*text == '=')
        text++;
    AdvancePastWhiteSpace(text);
    bool valueQuoted = false;
    if (*text == '"') {
        text++;
        valueQuoted = true;
    }
    char *value = text;
    while (*text != '\r' && *text != '\n' && *text)
        text++;
    int length = text - value;
    while (length && IsWhiteSpace(value[length - 1]))
        length--;
    if (valueQuoted && length && *(value + length - 1) == '"')
        length--;
    if (length) {
        memcpy(mWrite, value, length);
        item.mValue = mWrite;
        mWrite += length;
        *mWrite = 0;
        mWrite++;
    }
    if (item.mName && GetItemIndex(section, item.mName) == -1)
        mSections[section]->mItems.push_back(item);
    AdvanceToNextLine(text);
}

bool ConfigReader::GetBoolValue(int section, int item, bool &out)
{
    const char *value = GetValueInline(section, item);
    if (!value)
        return false;
    if (strncmp(value, "1", 0x400) == 0 || strnicmp(value, "true", 0x400) == 0) {
        out = true;
        return true;
    }
    if (strncmp(value, "0", 0x400) == 0 || strnicmp(value, "false", 0x400) == 0) {
        out = false;
        return true;
    }
    return false;
}

ConfigReader::ConfigReader() : mSections(eastl::allocator())
{
    mBuffer = 0;
    mSize = 0;
    mWrite = 0;
}

// Wii: compares without case, up to 1,024 characters.
int ConfigReader::GetItemIndex(int section, const char *name)
{
    if (name && *name && section >= 0 && section < (int)mSections.size()) {
        int index = 0;
        for (Item *it = mSections[section]->mItems.begin(); it != mSections[section]->mItems.end(); ++it) {
            Item item = *it;
            if (strnicmp(item.mName, name, 0x400) == 0)
                return index;
            index++;
        }
    }
    return -1;
}
