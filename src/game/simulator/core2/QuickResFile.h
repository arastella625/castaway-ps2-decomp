#ifndef GAME_SIMULATOR_CORE2_QUICKRESFILE_H
#define GAME_SIMULATOR_CORE2_QUICKRESFILE_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/iResFile.h"

// Wii: QuickResFile, a resource file over a loaded quick-data file (iResFile::field_0x8). It
// answers only the object folder's open and close and the string lookup: every other slot is an
// empty stub that fails or returns nothing, and Create and Delete answer -95. Its vtable is
// 0x4B74F0 (the constructor and destructor store it), the Wii's 35 iResFile slots and GetString.
class QuickResFile : public iResFile {
public:
    QuickResFile();                                                    // 0x1DEB58
    ~QuickResFile();                                                   // 0x1DEB90
    iResFile *_dyncastimpl(SCID id);                                   // 0x1D9D30, 0x11
    int Create(const StringBuffer &name);                              // 0x1DEBE8
    int Delete(const StringBuffer &name);                              // 0x1DEBF0
    int Open(const StringBuffer &name);                                // 0x1DEBF8
    int CloseForReopen();                                              // 0x1DEC28
    int Reopen();                                                      // 0x1DEC30
    int Close();                                                       // 0x1DEC38
    void Update();                                                     // 0x1DEC40
    int Writable();                                                    // 0x1DEC48
    void GetFileName(StringBuffer &name);                              // 0x1DEC50
    int ValidFile();                                                   // 0x1DECD8
    s16 CountTypes();                                                  // 0x1DECE8
    int GetIndType(s16 index);                                         // 0x1DECF0
    s16 Count(int type);                                               // 0x1DECF8
    Memory::HandleNode *GetByID(int type, s16 id, ResCallback callback);              // 0x1DED00
    Memory::HandleNode *GetByName(int type, const StringBuffer &name, ResCallback callback); // 0x1DED08
    Memory::HandleNode *GetByIndex(int type, s16 index, ResCallback callback);        // 0x1DED10
    Memory::HandleNode *GetByIDAndLanguage(int type, s16 id, char language, ResCallback callback); // 0x1DED18
    void GetName(Memory::HandleNode *node, StringBuffer &name);        // 0x1DED20
    int GetResType(Memory::HandleNode *node);                          // 0x1DED40
    void GetID(Memory::HandleNode *node, s16 *id);                     // 0x1DED48
    void GetIndex(Memory::HandleNode *node, s16 *index);               // 0x1DED50
    char GetLanguage(Memory::HandleNode *node);                        // 0x1DED58
    void FindUniqueName(int type, StringBuffer &name);                 // 0x1DED60
    int FindUniqueID(int type);                                        // 0x1DED80
    void Detach(Memory::HandleNode *node);                             // 0x1DED88
    void Load(Memory::HandleNode *node);                               // 0x1DED90
    bool IsLittleEndian(Memory::HandleNode *node);                     // 0x1DED98
    void SetID(Memory::HandleNode *node, s16 id);                      // 0x1DEDA0
    void Add(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name, bool a); // 0x1DEDA8
    void AddWithLanguage(Memory::HandleNode *node, int type, s16 id, const StringBuffer &name,
                         char language, bool a);                       // 0x1DEDB0
    void Write(Memory::HandleNode *node);                              // 0x1DEDB8
    void Remove(Memory::HandleNode *node);                             // 0x1DEDC0
    void SetInfo(Memory::HandleNode *node, s16 id, const StringBuffer &name, char language); // 0x1DEDC8
    // Wii: the string at a 1-based index in the string set with this ID, or an empty string.
    virtual void GetString(StringBuffer &out, s16 id, s16 index);      // 0x1DEDD0
};

#endif
