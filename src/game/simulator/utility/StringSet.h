#ifndef GAME_SIMULATOR_UTILITY_STRINGSET_H
#define GAME_SIMULATOR_UTILITY_STRINGSET_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/simulator/core/Behavior.h"

class StringBuffer;
class iResFile;
struct AStringSet;
struct WStringSet;

// Wii: StringSet, an STR# resource: numbered strings, counted from 1. Its interface ID is
// 0x6BC37BC5. Slots in the Wii vtable's order; the PS2 table (0x4BDCC0) is pure but for the
// destructor. The language is not used by the only class that implements it.
class StringSet : public IConsoleUnknown {
public:
    virtual ObjectDataID GetDataID() const = 0;
    virtual bool LoadFromDataID(const ObjectDataID &id) = 0;
    virtual int LoadFromIndex(u32 index, int a) = 0;
    virtual int SaveDataByID(const ObjectDataID &id) = 0;
    virtual int GetResourceName(StringBuffer &name) const = 0;
    virtual int SetResourceName(const StringBuffer &name) = 0;
    virtual int GetDataSourceType() const = 0;
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a) = 0;
    virtual ~StringSet() {} // 0x264148
    virtual void Copy(StringSet *other) = 0;
    virtual int Count(char language) = 0;
    virtual int size() = 0;
    virtual const char *GetString(int index, char language) = 0;
    virtual ELocString GetLocString(int index) = 0;
    virtual int GetNativeString(int index, char *language) = 0;
    virtual void SetString(int index, const char *text, char language) = 0;
    virtual void SetString(int index, const u16 *text, char language) = 0;
    virtual void InsertString(int index, const char *text, char language) = 0;
    virtual void RemoveString(int index, char language) = 0;
    virtual const char *GetDescription(int index, char language) = 0;
    virtual void SetDescription(int index, const char *text, char language) = 0;
    virtual void GetName(StringBuffer *name) const = 0;
    virtual void SetName(const StringBuffer *name) = 0;
    virtual void SetInfo(u32 resFile, s16 id, u32 type, bool a, char language) = 0;
    virtual void SetLocInfo(u32 resFile, s16 id, u32 type, bool a, char language) = 0;
    // Zero when it worked, for these two.
    virtual int LoadRes(u32 resFile, s16 id) = 0;
    virtual int LoadLocRes(u32 resFile, s16 id) = 0;
    virtual int Save(u32 resFile, s16 id) = 0;
    virtual int LoadDef(bool a, bool b) = 0;
    virtual int Save() = 0;
    virtual s16 GetID() = 0;

    static StringSet *CreateInstance();             // 0x263F18
    static void DestroyInstance(StringSet *strings); // 0x263F48
};

// Wii: QuickStringSet, a string set in a loaded quick-data file (vtable 0x4BDB88), and the only
// kind the PS2 game makes. It points into the file's tables and copies nothing, so everything
// that would change a string is empty.
class QuickStringSet : public StringSet {
public:
    const WStringSet *mLocStrings; // 0x04  the localised strings (LoadLocRes)
    const AStringSet *mStrings;    // 0x08  the plain ones (LoadRes)
    ELocString mNoString;          // 0x0c  what GetLocString returns for a missing one
    s32 mRefCount;                 // 0x10

    QuickStringSet();                                                                  // 0x263F80
    virtual int QueryInterface(u32 id, void **out);                                    // 0x263E20
    virtual int AddRef();                                                              // 0x263E90
    virtual int Release();                                                             // 0x263EA0
    virtual ObjectDataID GetDataID() const;                                            // 0x263D80
    virtual bool LoadFromDataID(const ObjectDataID &id);                               // 0x263DB8
    virtual int LoadFromIndex(u32 index, int a);                                       // 0x263DF0
    virtual int SaveDataByID(const ObjectDataID &id);                                  // 0x263DF8
    virtual int GetResourceName(StringBuffer &name) const;                             // 0x263E00
    virtual int SetResourceName(const StringBuffer &name);                             // 0x263E08
    virtual int GetDataSourceType() const;                                             // 0x263E10
    virtual int LoadOnlyNameAndIDFromIndex(u32 index, int a);                          // 0x263E18
    virtual ~QuickStringSet();                                                         // 0x263FB0
    virtual void Copy(StringSet *other);                                               // 0x263778
    virtual int Count(char language);                                                  // 0x263780
    virtual int size();                                                                // 0x2637C0
    virtual const char *GetString(int index, char language);                           // 0x2637F0
    virtual ELocString GetLocString(int index);                                        // 0x263848
    virtual int GetNativeString(int index, char *language);                            // 0x2638A0
    virtual void SetString(int index, const char *text, char language);                // 0x2638A8
    virtual void SetString(int index, const u16 *text, char language);                 // 0x2638B0
    virtual void InsertString(int index, const char *text, char language);             // 0x2638B8
    virtual void RemoveString(int index, char language);                               // 0x2638C0
    virtual const char *GetDescription(int index, char language);                      // 0x2638C8
    virtual void SetDescription(int index, const char *text, char language);           // 0x2638D0
    virtual void GetName(StringBuffer *name) const;                                    // 0x2638D8
    virtual void SetName(const StringBuffer *name);                                    // 0x2638E8
    virtual void SetInfo(u32 resFile, s16 id, u32 type, bool a, char language);        // 0x2638F0
    virtual void SetLocInfo(u32 resFile, s16 id, u32 type, bool a, char language);     // 0x263970
    virtual int LoadRes(u32 resFile, s16 id);                                          // 0x2639F0
    virtual int LoadLocRes(u32 resFile, s16 id);                                       // 0x263A40
    virtual int Save(u32 resFile, s16 id);                                             // 0x263A90
    virtual int LoadDef(bool a, bool b);                                               // 0x263D50
    virtual int Save();                                                                // 0x263D58
    virtual s16 GetID();                                                               // 0x263D60

    // The same from an open file, which the five above look up by its namespace ID.
    void SetInfo(iResFile *file, s16 id, u32 type, bool a, char language);    // 0x263AE0
    void SetLocInfo(iResFile *file, s16 id, u32 type, bool a, char language); // 0x263B50
    int LoadRes(iResFile *file, s16 id);                                      // 0x263BC0
    int LoadLocRes(iResFile *file, s16 id);                                   // 0x263CD0
    int Save(iResFile *file, s16 id);                                         // 0x263D48
    // LoadRes and LoadLocRes inline the two setters.
    inline void SetInfoInline(iResFile *file, s16 id, u32 type, bool a, char language);
    inline void SetLocInfoInline(iResFile *file, s16 id, u32 type, bool a, char language);

    static StringSet *CreateInstance(); // 0x263EE8

    // What mNoString points at: an entry with no characters.
    static const u16 *const s_nullPointer; // 0x4928C8
};

#endif
