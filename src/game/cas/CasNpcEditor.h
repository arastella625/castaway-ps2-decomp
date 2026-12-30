#ifndef GAME_CAS_CASNPCEDITOR_H
#define GAME_CAS_CASNPCEDITOR_H

#pragma interface

#include "common/EString.h"
#include "common/EVec3.h"
#include "game/cas/CasListener.h"
#include "game/cas/CasSimDescription.h"

// Wii: CasNpcEditor, the developers' screen for editing the game's own characters and the
// clothing icons. PS2 vtable 0x4AC920: the destructor, then CasListener's.
class CasNpcEditor : public CasListener {
public:
    enum eNPCEditTypeFlag { EDIT_NONE = 0, EDIT_NPC = 1, EDIT_ICON = 2 };

    struct _IconImageInfo {
        EVec3 field_0x0;  // 0x00
        EVec3 field_0xc;  // 0x0c
        f32 field_0x18;   // 0x18
        u32 field_0x1c;   // 0x1c
        u32 field_0x20;   // 0x20
        u32 field_0x24;   // 0x24
        u32 field_0x28;   // 0x28

        _IconImageInfo() : field_0x18(0.0f), field_0x1c(0), field_0x20(0), field_0x24(0), field_0x28(0)
        {
        }
    };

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
    int field_0x2b0;           // 0x2b0
    int field_0x2b4;           // 0x2b4
    u8 field_0x2b8;            // 0x2b8
    Character::eBodyPart mFirstPart; // 0x2bc  what DoInitialLoad starts on
    int mFirstSimType;         // 0x2c0  0 for a man, 5 for whoever is loaded
    u8 mFirstClothingSet;      // 0x2c4
    u8 mFirstStyle;            // 0x2c5
    u8 mFirstTexture;          // 0x2c6
    u8 mFirstDegradation;      // 0x2c7
    int field_0x2c8;           // 0x2c8
    int field_0x2cc;           // 0x2cc
    int field_0x2d0;           // 0x2d0
    int field_0x2d4;           // 0x2d4
    int field_0x2d8;           // 0x2d8

    CasNpcEditor();          // 0x124E48
    virtual ~CasNpcEditor(); // 0x1433F8
    void Update(f32 dt);     // 0x124F48
    void Draw(class ERC *erc);     // 0x125590
    void Enable(eNPCEditTypeFlag type);
    void ReadIconConfig();   // 0x127C08
    void DoInitialLoad();
    bool IsLoadInProgress() const;
    bool SaveSim();
    bool SaveNpc();          // 0x1263C8
    bool SaveIcon();         // 0x1275F8
    void SetBodyPartData();
};

#endif
