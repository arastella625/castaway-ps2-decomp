#ifndef GAME_CAS_CASNPCEDITOR_H
#define GAME_CAS_CASNPCEDITOR_H

#pragma interface

#include "common/EString.h"
#include "common/EVec3.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"

class UserDataSaveLoad;

// Wii: CasNpcEditor, the developers' screen for editing the game's own characters and the
// clothing icons. PS2 vtable 0x4AC920: the destructor, then CasListener's.
class CasNpcEditor : public CasListener {
public:
    enum eNPCEditTypeFlag { EDIT_NONE = 0, EDIT_NPC = 1, EDIT_ICON = 2 };

    struct _IconImageInfo {
        // Named after the settings ReadIconConfig reads into them.
        EVec3 mCameraPos;       // 0x00  px, py and pz
        EVec3 mCameraTarget;    // 0x0c  tx, ty and tz
        f32 mFov;               // 0x18
        u32 mBackgroundTexture; // 0x1c  a resource ID
        u32 mAnimation;         // 0x20  a resource ID
        bool mExclude;          // 0x24
        bool mIncludeTattooPass; // 0x28

        _IconImageInfo() : mFov(0.0f), mBackgroundTexture(0), mAnimation(0), mExclude(0), mIncludeTattooPass(0)
        {
        }
    };
    // A button's name for the help lines, and its mask. The names are ours.
    struct _ButtonInfo {
        const char *mName; // 0x0
        u32 mButton;       // 0x4
    };
    static const _ButtonInfo s_buttonInfo[7];           // 0x4A91E8  Wii's name
    static const char *CAS_ICON_EDITOR_CONFIG_FILENAME; // 0x491EF4  Wii's name

    int mEditType;             // 0x008  an eNPCEditTypeFlag
    int field_0xc;             // 0x00c
    int field_0x10;            // 0x010
    f32 mLoadDelay;            // 0x014  above 0 while a load is on its way
    char field_0x18[0x20];     // 0x018
    char field_0x38[0x20];     // 0x038
    EString field_0x58;        // 0x058
    EString field_0x5c;        // 0x05c
    EString field_0x60;        // 0x060
    _IconImageInfo mIcons[13]; // 0x064  one per body part database index
    SimBodyPart *mBodyPart;    // 0x2a0  the part shown, made by SetBodyPartData
    bool mMale;                // 0x2a4
    Character::eBodyPart mPart; // 0x2a8
    u8 mPartDBIndex;           // 0x2ac
    u8 field_0x2ad;            // 0x2ad
    u8 field_0x2ae;            // 0x2ae
    u8 field_0x2af;            // 0x2af
    bool mTattoo;              // 0x2b0  the part shown is a tattoo
    int field_0x2b4;           // 0x2b4
    u8 mTattooIndex;           // 0x2b8
    Character::eBodyPart mFirstPart; // 0x2bc  what DoInitialLoad starts on
    int mFirstSimType;         // 0x2c0  0 for a man, 5 for whoever is loaded
    u8 mFirstClothingSet;      // 0x2c4
    u8 mFirstStyle;            // 0x2c5
    u8 mFirstTexture;          // 0x2c6
    u8 mFirstDegradation;      // 0x2c7
    int mIconHeight;           // 0x2c8
    int mIconWidth;            // 0x2cc
    int mIconDepth;            // 0x2d0
    bool mInitialized;         // 0x2d4  set by DoInitialLoad
    bool mUseShadowMap;        // 0x2d8

    CasNpcEditor();          // 0x124E48
    virtual ~CasNpcEditor(); // 0x1433F8
    void Update(f32 dt);     // 0x124F48
    void Draw(class ERC *erc);     // 0x125590
    void Enable(eNPCEditTypeFlag type);
    bool ReadIconConfig();   // 0x127C08
    // Wii's names.
    bool LoadCurrentCharacter();                                      // 0x125F38
    bool GetNpcData(u32 index, UserDataSaveLoad *data) const;   // 0x143580
    void MakeDataset(const UserDataSaveLoad &data) const;       // 0x143578
    bool IncrementIcon();                                             // 0x128340
    bool DecrementIcon();                                             // 0x128718
    bool SaveAllNpcs();                                               // 0x126AA8
    bool SaveAllIcons();                                              // 0x1272D0
    void DoInitialLoad();
    bool IsLoadInProgress() const;
    bool SaveSim();
    bool SaveNpc();          // 0x1263C8
    // Wii's names; the second is inlined on PS2.
    bool WriteCompositedTextures(CasSimDescription &description); // 0x126FE0
    EString GetNPCCompositeTextureName(CasSimDescription &description, u8 location);
    bool SaveIcon();         // 0x1275F8
    void SetBodyPartData();
};

#endif
