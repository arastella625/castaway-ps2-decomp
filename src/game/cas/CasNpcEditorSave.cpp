#include "game/cas/CasNpcEditor.h"

#include "base/core/EFile.h"
#include "base/core/EFileSystem.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/resource/ERTexture.h"
#include "engine/utility/TGAWriter.h"
#include "game/ESimsApp.h"
#include "game/GameData.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SkinCompositor.h"
#include "game/simulator/core/MemoryCardCache.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/UserDataSaveLoad.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/objectdata/XObjLang.h"

inline void *ERTexture::operator new(unsigned int size)
{
    return _textureman.Alloc(size, 8);
}

inline EString CasNpcEditor::GetNPCCompositeTextureName(CasSimDescription &description, u8 location)
{
    EString base;
    base.Format("%08x_npc", field_0xc);
    return description.GetCompositeTextureName(base.c_str(), (Sim::eSimPartsMapLocation)location);
}

// The four quarters of the Sim's skin at Create-a-Sim's size, as TGA files. After one that fails
// the rest are still made but not written.
bool CasNpcEditor::WriteCompositedTextures(CasSimDescription &description)
{
    bool written = true;
    ETextureDef def;
    SimTexturePart::GetSkinTextureDef(def, true);
    SkinCompositor compositor;
    TGAWriter writer;
    for (u8 i = 0; i < 4; i++) {
        EString name = GetNPCCompositeTextureName(description, i);
        EString path;
        ERTexture *resource = new ERTexture;
        ETexture *texture = _pGfx->CreateTexture(def);
        if (!texture) {
            delete resource;
            continue;
        }
        resource->Attach(texture);
        resource->field_0x10_a = def.mWidth * def.mHeight * (def.mBitsPerPixel >> 3) + def.field_0x14 * (def.field_0x1b >> 3);
        compositor.CreateSkinQuadrantHiRes(resource, i, description);
        path.Format("%s%s", field_0x60.c_str(), name.c_str());
        path.MakeLower();
        written = written && writer.Write(path.c_str(), resource->mTexture, true, false, 0, false);
        resource->DelRef();
    }
    return written;
}

static inline CasSimDescription *GetSimDescription(const UserDataSaveLoad &data)
{
    return data.mSimDescription;
}

// Wii: UserDataSaveLoad::SetSimDescription.
static inline void SetSimDescription(UserDataSaveLoad &data, CasSimDescription *description)
{
    if (data.mSimDescription) {
        delete data.mSimDescription;
        data.mSimDescription = 0;
    }
    data.mSimDescription = description;
}

// Puts the edited Sim back into the character file it came from, copies the file over the game's own
// neighborhood, and writes the Sim's skin and two pictures of the face for the artists.
bool CasNpcEditor::SaveNpc()
{
    if (mEditType != EDIT_NPC)
        return false;
    if (field_0x10 == 0)
        return false;
    if (Globs::pNghResFile->LoadFromFile(ESimsApp::m_nameOfNgh))
        return false;
    if ((u32)field_0x10 > (u32)Globs::pNghResFile->Count(0x55736572))
        return false;
    CasSimDescription *sim = GetMediator()->GetEditSimDescriptionInline();
    if (!sim)
        return false;
    UserDataSaveLoad data;
    data.mRelationshipId = field_0xc;
    SetSimDescription(data, new CasSimDescription(*sim));
    char first[0x20];
    char last[0x20];
    CopyWStringToCharStr(GetSimDescription(data)->firstName, first, sizeof(first));
    CopyWStringToCharStr(GetSimDescription(data)->lastName, last, sizeof(last));
    CopyCharStrToWString(first, GetSimDescription(data)->firstName, 0x20);
    CopyCharStrToWString(last, GetSimDescription(data)->lastName, 0x20);
    GetSimDescription(data)->SetFlag(1, true);
    if (ReconSaveObject(&data, Globs::pNghResFile, 0x55736572, (s16)field_0x10, g_SaveFileVersion))
        return false;
    GetNeighborhood()->Load(Globs::pNghResFile);
    if (!GetObjectFolder()->GetSelectorByGUID(field_0xc))
        return false;
    EString path;
    path.Format("new-default.ngh");
    if (Globs::pNghResFile->SaveToFileInMemoryBlocks(path.c_str()))
        return false;
    EFile *from = 0;
    EFile *to = 0;
    FlushCache(0);
    if (_eorFileSys.Create(from, path.c_str(), "rb", (EFile::DeviceType)2, EFile::AccessMode_Any, 0)) {
        u32 size = from->mFileSize;
        if (size == MemoryCardCache::GetTotalSaveGameSize() && (size & 0x3ff) == 0) {
            if (_eorFileSys.Create(to, ESimsApp::m_nameOfNgh, "wb", (EFile::DeviceType)2, EFile::AccessMode_Any, 0)) {
                void *buffer = MainHeap()->MallocWrapper(0x400, 0);
                for (u32 done = 0; done < MemoryCardCache::GetTotalSaveGameSize(); done += 0x400) {
                    if (from->Read(buffer, 0x400) != 0x400)
                        break;
                    if (to->Write(buffer, 0x400) != 0x400)
                        break;
                }
                MainHeap()->Free(buffer);
                _eorFileSys.Destroy(to);
            }
        }
        _eorFileSys.Destroy(from);
    }
    CopyWStringToCharStr(GetSimDescription(data)->firstName, field_0x18, sizeof(field_0x18));
    CopyWStringToCharStr(GetSimDescription(data)->lastName, field_0x38, sizeof(field_0x38));
    bool composited = false;
    if (WriteCompositedTextures(*GetSimDescription(data)))
        composited = true;
    CasSimRenderer *renderer = GetMediator()->mSimRenderer;
    bool result;
    if (renderer) {
        TGAWriter writer;
        TDF_INFO info;
        EString name;
        bool written = false;
        ETexture *image = renderer->CreateImage((Sim::eImageModelSetType)0, 0x40, 0x40, 0x20, 0);
        if (image) {
            info.mWidth = 0x40;
            info.mHeight = 0x40;
            info.mFilter = "Mitchell";
            info.mTile = "Clamp";
            name.Format("npc_bigthumb_%s_%s", field_0x18, field_0x38);
            name.MakeLegalSymbolName();
            path.Format("%s%s", field_0x5c.c_str(), name.c_str());
            path.MakeLower();
            written = writer.Write(path.c_str(), image, true, true, &info, false);
            info.mWidth = 0x20;
            info.mHeight = 0x20;
            name.Format("npc_thumb_%s_%s", field_0x18, field_0x38);
            name.MakeLegalSymbolName();
            path.Format("%s%s", field_0x5c.c_str(), name.c_str());
            path.MakeLower();
            written = written && writer.Write(path.c_str(), image, true, true, &info, false);
            DESTROY_GFX(image);
        }
        bool all = composited && written;
        result = all;
    } else {
        result = false;
    }
    return result;
}
