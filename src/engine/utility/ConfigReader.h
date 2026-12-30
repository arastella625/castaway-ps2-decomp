#ifndef ENGINE_UTILITY_CONFIGREADER_H
#define ENGINE_UTILITY_CONFIGREADER_H

#include "common/eastl.h"
#include "common/types.h"

// Wii: ConfigReader (engine/utility), an .ini reader: [sections] of name = value lines, with ';'
// starting a comment line. CasNpcEditor::ReadIconConfig reads its icons with one. Sections and
// items are found by number; the names and values are copied into one buffer.
class ConfigReader {
public:
    struct Item {
        const char *mName;  // 0x0
        const char *mValue; // 0x4

        Item() : mName(0), mValue(0) {}
    };
    struct Section {
        const char *mName;                             // 0x0  0 for lines before the first [
        eastl::vector<Item, eastl::allocator> mItems;  // 0x4

        Section() : mItems(eastl::allocator()) {}
    };

    eastl::vector<Section *, eastl::allocator> mSections; // 0x00
    char *mBuffer; // 0x10  as large as the file
    u32 mSize;     // 0x14
    char *mWrite;  // 0x18  the next free byte of mBuffer

    ConfigReader();                                   // 0x461D60
    ~ConfigReader();                                  // 0x4582A0
    bool Init(const char *name, u32 device);          // 0x4583D8: loads the file and adds every line
    bool AddSection(char *&text);                     // 0x458650
    void AddItem(char *&text, int section);           // 0x4587F8
    bool GetBoolValue(int section, int item, bool &out);    // 0x458BE0
    void AdvancePastWhiteSpace(char *&text);          // 0x461D88
    void AdvanceToNextLine(char *&text);              // 0x461DD8
    int GetItemIndex(int section, const char *name);  // 0x461E78, -1 if there is none
    const char *GetValue(int section, int item);      // 0x461F68
    inline const char *GetValueInline(int section, int item); // its body, which other functions inline
    bool GetStringValue(int section, int item, const char *&out); // 0x142F38
    bool GetFloatValue(int section, int item, f32 &out);          // 0x461FD0  Wii's name
    bool GetIntValue(int section, int item, int &out);            // 0x462068  Wii's name
    // Wii's names. The Wii keeps the five below as functions; ReadIconConfig has them inlined.
    inline int GetNumSections();
    inline const char *GetSectionName(int section);
    inline bool GetStringValue(int section, const char *name, const char *&out);
    inline bool GetFloatValue(int section, const char *name, f32 &out);
    inline bool GetIntValue(int section, const char *name, int &out);
    inline bool GetBoolValue(int section, const char *name, bool &out);
};

#endif
