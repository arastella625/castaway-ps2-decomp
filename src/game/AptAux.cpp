#include "game/AptAux.h"
#include "Apt.h"
#include "engine/core/EClockMan.h"
#include "engine/manager/EFontManager.h"
#include "game/AptFormat.h"
#include "AptValueFactory.h"
#include "common/ERQuickdata.h"
#include "common/EResourceManager.h"
#include "common/StringFunctions.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EFlashManager.h"
#include "engine/resource/ERFlash.h"
#include "engine/resource/ERTexture.h"
#include "engine/resource/FlashBigFile.h"
#include "game/AptParagraph.h"
#include "game/AptViewer.h"
#include "game/AptLine.h"
#include "game/UIDB.h"
#include "base/core/ewcs.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UITables.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/CUnlockDisplay.h"
#include "game/statemachine/UIObjectBase.h"
#include "common/EGlobal.h"

// Wii's names.
void AptCallFunction(const char *name, char *result, const char *target, int count, ...); // 0x362FD8
void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> file, void *a, void *b, void *c); // 0x3615A8

// Wii: gpTextures, gpShaders and the table of which are taken (-1 is free).
extern ERTexture *gAptAuxTextures[350]; // 0x525C58
extern EShader *gAptAuxShaders[350];    // 0x5261D0
extern int gAptAuxTextureUsed[350];     // 0x526748
extern EVec2 gAptAuxTextureSizes[350];  // 0x512210
extern EVec4 colourScale;               // 0x525818
extern EVec4 colourTranslate;           // 0x525828
extern EMat4 vertexMatrix;              // 0x511A50
extern structDrawCBparams s_drawCBparams; // 0x511570
extern ERC *gPrc;                       // 0x525C48

// Turns the offsets of a movie's .geo file into pointers, and lists its shapes by character.
void _loadGeometry(const char *name, AptAuxLayerInfo *layer)
{
    char file[256];
    strcpy(file, name);
    strcat(file, ".geo");
    AptAuxGeometry *geometry = (AptAuxGeometry *)layer->mBigFile->GetGeometry(file);
    layer->mGeometry = geometry;
    if (geometry) {
        if (geometry->mShapes)
            geometry->mShapes = (AptAuxShape *)((char *)geometry + (int)geometry->mShapes);
        if (geometry->mTextureTable)
            geometry->mTextureTable =
                (AptAuxGeometry::TextureEntry *)((char *)geometry + (int)geometry->mTextureTable);
        if (geometry->mTextures)
            geometry->mTextures = (u32 *)((char *)geometry + (int)geometry->mTextures);
        for (int i = 0; i < geometry->mShapeCount; i++) {
            int character = geometry->mShapes[i].mCharacter;
            if (character >= (int)layer->mCharacters.size())
                layer->mCharacters.resize(character + 1);
            layer->mCharacters[geometry->mShapes[i].mCharacter] =
                AptAuxIDToChar(kAptAuxShape, &geometry->mShapes[i]);
            if (geometry->mShapes[i].mUnits)
                geometry->mShapes[i].mUnits =
                    (AptAuxUnit **)((char *)geometry + (int)geometry->mShapes[i].mUnits);
            for (int j = 0; j < geometry->mShapes[i].mUnitCount; j++) {
                if (geometry->mShapes[i].mUnits[j])
                    geometry->mShapes[i].mUnits[j] =
                        (AptAuxUnit *)((char *)geometry + (int)geometry->mShapes[i].mUnits[j]);
                if (geometry->mShapes[i].mUnits[j]->mVertices)
                    geometry->mShapes[i].mUnits[j]->mVertices =
                        (float *)((char *)geometry + (int)geometry->mShapes[i].mUnits[j]->mVertices);
            }
        }
    }
}

// The number of a movie's texture, loaded and given a shader the first time.
void *loadTexture(void *handle, int character)
{
    AptAuxLayerInfo *layer = (AptAuxLayerInfo *)handle;
    u32 *loaded = 0;
    int i;
    if (layer->mGeometry->mTextureCount) {
        AptAuxGeometry::TextureEntry *entry = layer->mGeometry->mTextureTable;
        for (i = 0; i < layer->mGeometry->mTextureCount; i++) {
            if (entry->mCharacter == character) {
                int index = entry->mIndex;
                // The offset first, as the game adds it; as an array the two are swapped.
                u32 *texture = (u32 *)(index * sizeof(u32) + (u32)layer->mGeometry->mTextures);
                if (*texture != 0xffffffff)
                    return (void *)*texture;
                loaded = texture;
                character = index;
                goto found;
            }
            entry++;
        }
    }
found:
    int slot = 0;
    for (i = 0; i < 350; i++) {
        if (gAptAuxTextureUsed[i] == -1) {
            slot = i;
            gAptAuxTextureUsed[i] = 1;
            break;
        }
    }
    if (_globals.mEnableFlashDebugMessages) {
        for (i = 0; i < 350; i++) {
        }
    }
    char name[32];
    Sprintf(name, "%03d.tgq", character);
    int width = 0;
    int height = 0;
    ERTexture *texture = layer->mBigFile->GetTexture(name, width, height);
    gAptAuxTextures[slot] = texture;
    gAptAuxTextureSizes[slot].x = width;
    gAptAuxTextureSizes[slot].y = height;
    EShaderDef def;
    def.mTextureCount = 1;
    def.field_0x8 = 0;
    def.mSortOffset = 0;
    EShaderRenderPassDef &pass = def.mPasses[0];
    pass.field_0x0 = (u32)gAptAuxTextures[slot]->mTexture;
    pass.field_0xc = 0x50;
    pass.field_0x19 = 0;
    gAptAuxShaders[slot] = _pGfx->CreateShader(def);
    if (loaded)
        *loaded = slot;
    return (void *)slot;
}

// Files a loaded texture under its character, and hands it to the shapes that use it.
void bindTexture(void *handle, int character, void *texture)
{
    AptAuxLayerInfo *layer = (AptAuxLayerInfo *)handle;
    if (character >= (int)layer->mCharacters.size())
        layer->mCharacters.resize(character + 1);
    layer->mCharacters[character] = AptAuxIDToChar(kAptAuxTexture, texture);
    AptAuxIDToChar *end = layer->mCharacters.end();
    for (AptAuxIDToChar *it = layer->mCharacters.begin(); it != end; ++it) {
        if (it->GetType() == kAptAuxShape) {
            AptAuxShape *shape = (AptAuxShape *)it->GetData();
            for (int i = 0; i < shape->mUnitCount; i++) {
                AptAuxUnit *unit = shape->mUnits[i];
                switch (unit->mType) {
                case 4:
                case 5: {
                    void *data = layer->mCharacters[unit->mTextureId].GetData();
                    if (texture == data)
                        unit->mTexture = (int)data;
                    break;
                }
                }
            }
        }
    }
}

// Finishes the movies whose files have arrived, oldest first.
void AptAuxCheckFlashLoadingForBeingDone()
{
    LoadingFlashItems item;
    char name[256];
    while (loadingQueue.Count()) {
        item = loadingQueue.Peek(0);
        ERFlash *flash = (ERFlash *)_flashman.GetRef(item.mId);
        if (!flash)
            break;
        AptAuxLoad *load = item.mLoad;
        load->mLayer->mBigFile = flash->GetFlashBigData();
        flash->DelRef();
        strcpy(name, item.mName->c_str());
        strcat(name, ".apt");
        load->mLayer->mData = load->mLayer->mBigFile->GetDataSection(name);
        load->mData = load->mLayer->mData;
        strcpy(name, item.mName->c_str());
        strcat(name, ".const");
        load->mConstants = load->mLayer->mBigFile->GetDataSection(name);
        _loadGeometry(item.mName->c_str(), load->mLayer);
        aFinishedLoads[nFinishedLoads++] = load;
        AptAuxPCEorGL_FinishAsyncLoads();
        AptCallFunction("handleSWFLoadComplete", 0, 0, 1, item.mName->c_str());
        loadingQueue.Dequeue(item);
        delete item.mName;
        item.mName = 0;
    }
    if (loadingQueue.Count() == 0 && !bAptAuxAsyncFlashLoadQueueEmpty)
        bAptAuxAsyncFlashLoadQueueEmpty = true;
}

// Queues a movie: takes a free layer for it and asks for its file.
void AptAuxPCEorGL_LoadAnimation(const char *name, AptSharedPtr<AptFile> file)
{
    AptFlushInputQueue();
    AptAuxCheckFlashLoadingForBeingDone();
    AptAuxLoad *load = (AptAuxLoad *)MainHeap()->MallocWrapper(sizeof(AptAuxLoad), 0);
    memset(load, 0, sizeof(AptAuxLoad));
    strcpy(load->mName, name);
    for (unsigned int i = 0; i < 60; i++) {
        if (gLevelInfo[i].mUsed == 0) {
            load->mLayer = &gLevelInfo[i];
            gLevelInfo[i].mUsed = 1;
            break;
        }
    }
    load->mFile = file;
    char path[256];
    char base[256];
    char *slash = &load->mName[strlen(load->mName) - 1];
    while (slash >= load->mName && *slash != '/' && *slash != '\\')
        slash--;
    if (slash >= load->mName)
        strcpy(base, slash + 1);
    else
        strcpy(base, load->mName);
    strcpy(path, base);
    LoadingFlashItems item;
    item.mLoad = load;
    item.mName = new EString(base);
    item.mId = EResourceManager::CalcId(path, true);
    _flashman.AddRefAsync(path);
    loadingQueue.Enqueue(item);
    bAptAuxAsyncFlashLoadQueueEmpty = false;
}

void AptAuxPCEorGL_FinishAsyncLoads()
{
    for (int i = 0; i < nFinishedLoads; i++) {
        AptCompleteAnimationAsyncLoad(aFinishedLoads[i]->mFile, aFinishedLoads[i]->mData,
                                      aFinishedLoads[i]->mConstants, aFinishedLoads[i]->mLayer);
        aFinishedLoads[i]->mFile = AptSharedPtr<AptFile>(0);
        MainHeap()->Free(aFinishedLoads[i]);
        aFinishedLoads[i] = 0;
    }
    nFinishedLoads = 0;
}

void AptAuxPCEorGL_FreeAnimation(void *handle)
{
    AptAuxLayerInfo *layer = (AptAuxLayerInfo *)handle;
    layer->mUsed = 0;
    AptAuxCharacterList empty(eastl::allocator(0));
    layer->mCharacters.swap(empty);
    if (layer->mBigFile) {
        delete layer->mBigFile;
        layer->mBigFile = 0;
    }
}

extern int iUseStencil;       // 0x49A71C, Wii's name: how many masks are being drawn into
extern int _clampAptColorsAt128; // 0x49A724, Wii's name: colours go to 128, not 255
extern int gAptAuxTexCoordOrder[12]; // 0x49A730, name ours

// Wii: GetScaledVertexColor. A Flash colour, 0xAARRGGBB, through the movie's colour transform,
// to the renderer's red, green, blue and alpha.
void GetScaledVertexColor(int *out, u32 colour)
{
    float a = (colour >> 24) * (1.0f / 255.0f);
    float r = ((colour >> 16) & 0xff) * (1.0f / 255.0f);
    float g = ((colour >> 8) & 0xff) * (1.0f / 255.0f);
    float b = (colour & 0xff) * (1.0f / 255.0f);
    const float *scale = (const float *)&colourScale;
    const float *translate = (const float *)&colourTranslate;
    a *= scale[0];
    r *= scale[1];
    g *= scale[2];
    b *= scale[3];
    a += translate[0];
    r += translate[1];
    g += translate[2];
    b += translate[3];
    a *= 127.0f;
    r *= 128.0f;
    g *= 128.0f;
    b *= 128.0f;
    a = a >? 0.0f;
    r = r >? 0.0f;
    g = g >? 0.0f;
    b = b >? 0.0f;
    if (_clampAptColorsAt128) {
        a = a <? 128.0f;
        r = r <? 128.0f;
        g = g <? 128.0f;
        b = b <? 128.0f;
    } else {
        a = a <? 255.0f;
        r = r <? 255.0f;
        g = g <? 255.0f;
        b = b <? 255.0f;
    }
    out[0] = (int)r;
    out[1] = (int)g;
    out[2] = (int)b;
    out[3] = (int)a;
}

// One corner of a triangle, as far as Apt fills it in. Wii: EGEVert, whose fields have no names.
struct AptAuxVert {
    float x;       // 0x00
    float y;       // 0x04
    float z;       // 0x08
    float w;       // 0x0C
    u8 pad_0x10[0x10];
    float u;       // 0x20
    float v;       // 0x24
    u8 pad_0x28[0x8];
    int colour[4]; // 0x30
    u8 pad_0x40[0x10];

    AptAuxVert() {}
};

// Wii's name. A mask (1 to begin it, -1 to end it) is drawn into the stencil, and what comes after
// only where the stencil is set.
void DrawTriSolid(const AptAuxUnit *unit, AptMaskRenderOperation operation)
{
    gPrc->ModelMatrices(&vertexMatrix, 1);
    EShader::m_gLastShaderSet = 0;
    if (operation == 1) {
        if (iUseStencil == 0) {
            gPrc->Stencil(2, 0, 0);
            EVec4 black(0.0f);
            gPrc->Texture(0, 0);
            gPrc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                       black, 0.0f);
        }
        gPrc->Stencil(2, 0, 1);
        iUseStencil++;
    } else if (operation == -1) {
        gPrc->Stencil(2, 0, 0);
        iUseStencil--;
    } else {
        if (iUseStencil)
            gPrc->Stencil(1, 2, 0);
        else
            gPrc->Stencil(1, 0, 0);
    }
    gPrc->ZTest(false, 2, 0, 0);
    int colour[4];
    GetScaledVertexColor(colour, unit->mColour);
    AptAuxVert verts[3];
    memset(verts, 0, sizeof(verts));
    const float *position = unit->mVertices;
    for (int count = unit->mTriangles; count > 0; count--) {
        for (int i = 0; i < 3; i++) {
            AptAuxVert &vert = verts[i];
            vert.x = *position++;
            vert.y = *position++;
            vert.z = 30.0f;
            vert.w = 0.0f;
            vert.colour[0] = colour[0];
            vert.colour[1] = colour[1];
            vert.colour[2] = colour[2];
            vert.colour[3] = colour[3];
        }
        gPrc->TriStrip((EGEVert *)verts, 3);
    }
    if (iUseStencil)
        gPrc->Stencil(1, 2, 0);
    else
        gPrc->Stencil(1, 0, 0);
    gPrc->ZTest(true, 2, 0, 0);
}

// Wii's name. Triangles with a texture; a mask is drawn as if they had none.
void DrawTriTiledClipped(AptAuxUnit *unit, AptMaskRenderOperation operation)
{
    if (operation == 1 || operation == -1) {
        DrawTriSolid(unit, operation);
        return;
    }
    EShader **shader = &gAptAuxShaders[unit->mTexture];
    if (*shader) {
        float depth = 30.0f;
        gPrc->ModelMatrices(&vertexMatrix, 1);
        (*shader)->Select(gPrc, 0);
        if (iUseStencil)
            gPrc->Stencil(1, 2, 0);
        else
            gPrc->Stencil(1, 0, 0);
        gPrc->ZTest(false, 2, 0, 0);
        int colour[4];
        GetScaledVertexColor(colour, unit->mColour);
        AptAuxVert verts[3];
        const float *position = unit->mVertices;
        int order = 0;
        for (int count = unit->mTriangles; count > 0; count--) {
            for (int i = 0; i < 3; i++) {
                AptAuxVert &vert = verts[i];
                vert.x = *position++;
                vert.y = *position++;
                vert.u = unit->mTexCoords[gAptAuxTexCoordOrder[order]];
                vert.v = unit->mTexCoords[gAptAuxTexCoordOrder[order + 1]];
                order += 2;
                vert.z = depth;
                vert.w = 0.0f;
                vert.colour[0] = colour[0];
                vert.colour[1] = colour[1];
                vert.colour[2] = colour[2];
                vert.colour[3] = colour[3];
            }
            if (order >= 12)
                order = 0;
            gPrc->TriStrip((EGEVert *)verts, 3);
        }
        gPrc->ZTest(true, 2, 0, 0);
        EShader::m_gLastShaderSet = 0;
    }
}

void freeTexture(void *texture)
{
    int slot = (int)texture;
    if (gAptAuxShaders[slot]) {
        _pGfx->Destroy(gAptAuxShaders[slot]);
        gAptAuxShaders[slot] = 0;
    }
    if (gAptAuxTextures[slot]) {
        gAptAuxTextures[slot]->DelRef();
        gAptAuxTextures[slot] = 0;
    }
    gAptAuxTextureUsed[slot] = -1;
}

// The game calls memcpy here, though the size is known: something passed it on. Name ours.
static inline void CopyBytes(void *to, const void *from, unsigned int size)
{
    memcpy(to, from, size);
}

void setColourTransform(const AptCXForm *cxform)
{
    CopyBytes(&colourScale, cxform, sizeof(EVec4));
    CopyBytes(&colourTranslate, (const char *)cxform + sizeof(EVec4), sizeof(EVec4));
}

void setVertexMatrix(const AptMatrix *matrix)
{
    const float *from = (const float *)matrix;
    float *to = (float *)&vertexMatrix;
    to[0] = from[0];
    to[1] = from[1];
    to[4] = from[2];
    to[5] = from[3];
    to[12] = from[4];
    to[13] = from[5];
}

void *loadRenderingUnit(void *handle, int character)
{
    return ((AptAuxLayerInfo *)handle)->mCharacters[character].GetData();
}

void drawRenderingUnit(void *handle, AptMaskRenderOperation operation)
{
    AptAuxShape *shape = (AptAuxShape *)handle;
    for (int i = 0; i < shape->mUnitCount; i++) {
        AptAuxUnit *unit = shape->mUnits[i];
        switch (unit->mType) {
        case 1:
            DrawTriSolid(unit, operation);
            break;
        case 4:
        case 5:
            DrawTriTiledClipped(unit, operation);
            break;
        case 6:
            break;
        }
    }
}

// Inlined in allocateString.
inline void deallocateStringInline(void *handle)
{
    AptAuxString *string = (AptAuxString *)handle;
    string->mUsed = 0;
    if (string->mText) {
        gAptFuncs.mMemFree(string->mText);
        string->mText = 0;
    }
    if (string->mParagraph) {
        delete string->mParagraph;
        string->mParagraph = 0;
    }
}

void deallocateString(void *handle, unsigned int)
{
    deallocateStringInline(handle);
}


// A movie sets a variable of the game's. While Load waits, only "<movie>_ready" is looked at.
// Names that begin with _ are the player's own; any other goes to the UI object.
void setExternVariable(const char *name, const char *value)
{
    if (gszFlashInitFile) {
        char ready[64];
        strcpy(ready, gszFlashInitFile);
        strcat(ready, "_ready");
        if (strcmp(ready, name) == 0) {
            gbFinishedFlashInit = 1;
            gszFlashInitFile = 0;
            _gpAptViewer->AllowControllerReading(true);
            AptFlushInputQueue();
        }
        return;
    }
    if (*name == '_') {
        if (strcmp("_debug", name) == 0) {
            if (!_globals.mEnableFlashDebugMessages)
                return;
            bool stop = false;
            if (strstr(value, "[WARNING]"))
                ;
            else if (strstr(value, "[ERROR]"))
                ;
            else if (strstr(value, "[FATAL]"))
                stop = true;
            else if (strstr(value, "[BPOINT]"))
                stop = true;
            else if (strstr(value, "[DEBUG]"))
                ;
            else if (strstr(value, "[VERBOSE]"))
                ;
            if (stop)
                __asm__ volatile("break 0, 1");
            return;
        }
        if (strcmp("_r", name) == 0) {
            _gpAptViewer->AllowControllerReading(true);
            AptFlushInputQueue();
            return;
        }
        if (strcmp("_f", name) == 0) {
            AptFlushInputQueue();
            return;
        }
        if (strcmp("_profileStart", name) == 0)
            return;
        if (strcmp("_profileEnd", name) == 0)
            return;
    }
    for (int i = 0; i >= 0; i--) {
        if (gAptAuxUiObjects[i])
            gAptAuxUiObjects[i]->SetVariable(name, value);
    }
}

// A movie reads a variable of the game's: the player's own, then the UI object's, and a name
// that neither knows is its own value.
inline void SimsAptFreeFunc(void *memory)
{
    if (memory)
        AptHeap()->Free(memory);
}

AptValue *getExternVariable(const char *name)
{
    if (*name == '_') {
        char *text = 0;
        if (strcmp("_platform", name) == 0) {
            text = (char *)gAptFuncs.mMemAlloc(4);
            Sprintf(text, "PS2");
        } else if (strcmp("_build", name) == 0) {
            text = (char *)gAptFuncs.mMemAlloc(8);
            Sprintf(text, "release");
        } else if (strcmp("_sku", name) == 0) {
            text = (char *)gAptFuncs.mMemAlloc(3);
            Sprintf(text, "us");
        } else if (strcmp("_lang", name) == 0) {
            int language = _quickdataman.GetCurrentLanguage();
            text = (char *)gAptFuncs.mMemAlloc(3);
            switch (language) {
            case 3:
                Sprintf(text, "fr");
                break;
            case 4:
                Sprintf(text, "de");
                break;
            case 5:
                Sprintf(text, "it");
                break;
            case 6:
                Sprintf(text, "es");
                break;
            case 7:
                Sprintf(text, "nl");
                break;
            case 15:
                Sprintf(text, "ja");
                break;
            case 18:
                Sprintf(text, "zh");
                break;
            case 20:
                Sprintf(text, "ko");
                break;
            default:
                Sprintf(text, "en");
                break;
            }
        } else if (strcmp("_enable_debug", name) == 0) {
            text = (char *)gAptFuncs.mMemAlloc(2);
            Sprintf(text, "0");
        }
        if (text) {
            AptValue *value = AptValueFactory::CreateString(text);
            SimsAptFreeFunc(text);
            return value;
        }
    }
    char *text = 0;
    for (int i = 0; i >= 0; i--) {
        if (gAptAuxUiObjects[i]) {
            text = (char *)gAptAuxUiObjects[i]->GetVariable(name);
            if (text)
                break;
        }
    }
    if (text) {
        AptValue *value = AptValueFactory::CreateString(text);
        SimsAptFreeFunc(text);
        return value;
    }
    return AptValueFactory::CreateString(name);
}

// The callbacks with nothing to do here.
void debugPrintStub(const char *, ...)
{
}
void command(const char *, const char *)
{
}
void sendVariables(const char *, const char *, const char *, const char *, int)
{
}
int pointHitTest(AptValue *, float, float)
{
    return 0;
}
void getRealTimeClock(void *, bool)
{
}
int getBytesTotal(const char *, int)
{
    return 0;
}
int getBytesLoaded(const char *, int)
{
    return 0;
}
float getStageWidth()
{
    return 640.0f;
}
float getStageHeight()
{
    return 448.0f;
}
void debugSetScreenGrabPending(const char *)
{
}
void debugAddSavedInput(AptSavedInputRecord *, int)
{
}
void *loadSound(void *, int, const char *)
{
    return 0;
}
void freeSound(void *)
{
}
void startSound(void *, const char *)
{
}
void startSoundStream(void *, int)
{
}
void setBackgroundColour(unsigned int)
{
}
void myassert(const char *, const char *, unsigned int)
{
}
void freeRenderingUnit(void *)
{
}
void AptAuxPCEorGL_FreeConstantTable(void *)
{
}

inline void hardwareInit(float, float) {}
inline u32 GetGameFontID() { return 0x67F664FB; }

void AptAuxPCEorGL_Initialize(int width, int height, AptAuxFontList *fonts)
{
    gAptFuncs.mMemAlloc = SimsAptMalloc;
    gAptFuncs.mMemFree = SimsAptFreeFunc;
    gAptFuncs.mMemFreeSize = 0;
    gAptFuncs.mLoadAnimation = AptAuxPCEorGL_LoadAnimation;
    gAptFuncs.mLoaded = AptAuxPCEorGL_FreeConstantTable;
    gAptFuncs.mUnloadAnimation = AptAuxPCEorGL_FreeAnimation;
    gAptFuncs.mAssert = myassert;
    gAptFuncs.mFSCommand = command;
    gAptFuncs.mSetExternMember = setExternVariable;
    gAptFuncs.mGetExternMember = getExternVariable;
    gAptFuncs.mLoadVariables = loadVariables;
    gAptFuncs.mLoadVariablesNULL = loadVariablesNULL;
    gAptFuncs.mSendVariables = sendVariables;
    gAptFuncs.mHitTestShape = pointHitTest;
    gAptFuncs.mGetRealTimeClock = getRealTimeClock;
    gAptFuncs.mGetBytesTotal = getBytesTotal;
    gAptFuncs.mGetBytesLoaded = getBytesLoaded;
    gAptFuncs.mTrace = debugPrintStub;
    gAptFuncs.mScreenGrab = debugSetScreenGrabPending;
    gAptFuncs.mSaveInput = debugAddSavedInput;
    gAptFuncs.mLoadBitmap = loadTexture;
    gAptFuncs.mUnloadBitmap = freeTexture;
    gAptFuncs.mLinkBitmap = bindTexture;
    gAptFuncs.mLoadSound = loadSound;
    gAptFuncs.mUnloadSound = freeSound;
    gAptFuncs.mStartSound = startSound;
    gAptFuncs.mStartSoundStream = startSoundStream;
    gAptFuncs.mLoadShape = loadRenderingUnit;
    gAptFuncs.mDrawShape = drawRenderingUnit;
    gAptFuncs.mUnloadShape = freeRenderingUnit;
    gAptFuncs.mSetColourTransform = setColourTransform;
    gAptFuncs.mSetVertexMatrix = setVertexMatrix;
    gAptFuncs.mSetBackgroundColour = setBackgroundColour;
    gAptFuncs.mCustomRender = customControlRender;
    gAptFuncs.mLoadString = allocateString;
    gAptFuncs.mDrawString = drawStringEor;
    gAptFuncs.mUnloadString = deallocateString;
    gAptFuncs.mGetStageWidth = getStageWidth;
    gAptFuncs.mGetStageHeight = getStageHeight;
    AptAllocatorInitialize(0x10000, 0x4000, 0x10000, 0x4000);
    savedInputsFile = 0;
    colourTranslate.x = 0.0f;
    colourTranslate.y = 0.0f;
    colourTranslate.z = 0.0f;
    colourTranslate.w = 0.0f;
    colourScale.x = 1.0f;
    colourScale.y = 1.0f;
    colourScale.z = 1.0f;
    colourScale.w = 1.0f;
    vertexMatrix.Id();
    hardwareInit(width, height);
    if (gaSavedInputs)
        AptDebugPlaySavedInputs(gaSavedInputs, gnSavedInputFileSize);
    aptClock = new EClock;
    if (!gpFont) {
        if (_fontman.IsValid(GetGameFontID()))
            gpFont = _fontman.AddRef(GetGameFontID(), 0, 0);
    }
    memset(allocStrings, 0, sizeof(allocStrings));
    memset(aFinishedLoads, 0, sizeof(aFinishedLoads));
    nFinishedLoads = 0;
    memset(gLevelInfo, 0, sizeof(gLevelInfo));
    memset(gAptAuxUiObjects, 0, sizeof(gAptAuxUiObjects));
    for (int i = 0; i < 350; i++) {
        gAptAuxTextureSizes[i].x = gAptAuxTextureSizes[i].y = 0.0f;
        gAptAuxTextureUsed[i] = -1;
        gAptAuxTextures[i] = 0;
    }
    PSystemCreate(&g_pTextParticleSystem, "textpsys");
}

extern AptAuxString defaultAllocString; // 0x5293D8: what allocateString reuses once all are taken

// Lays out a text field's text. The text can name another: "qd:" one of the quickdata's,
// "uidb:s:" a string of the UI's data and "getloc:" one a UI target makes.
void *allocateString(AptStringParms *parms)
{
    int i = 0;
    bool found = false;
    while (!found && i < 250) {
        if (allocStrings[i].mUsed == 0)
            found = true;
        else
            i++;
    }
    AptAuxString *string = &allocStrings[i];
    if (!found) {
        if (defaultAllocString.mUsed)
            deallocateStringInline(&defaultAllocString);
        string = &defaultAllocString;
    }
    string->mUsed = 1;
    string->mX1 = parms->mX1;
    string->mY1 = parms->mY1;
    string->mX2 = parms->mX2;
    string->mY2 = parms->mY2;
    string->mAlign = parms->mAlign;
    string->mColour = parms->mColour;
    string->mFontSize = parms->mFontSize;
    int length = 0;
    if (parms->mText)
        length = strlen(parms->mText);
    if (length) {
        string->mText = (char *)gAptFuncs.mMemAlloc(length + 1);
        strcpy(string->mText, parms->mText);
    } else {
        char blank[] = " ";
        string->mText = (char *)gAptFuncs.mMemAlloc(strlen(blank) + 1);
        strcpy(string->mText, blank);
    }
    if (!string->mParagraph) {
        u16 *text = (u16 *)MainHeap()->MallocWrapper(0x2000, 0);
        text[0] = 0;
        if (strncmp("qd:", string->mText, 3) == 0) {
            u16 *source = UIQDTarget::GetQuickdataText(string->mText);
            if (source) {
                ewcscpy(text, source);
                UIQDTarget::UIQDSubstitutionStrings(text);
            }
        } else if (strncmp("uidb:s:", string->mText, 7) == 0) {
            ewcscpy(text, UIDB::UIDBGetString(string->mText + 7));
        } else if (strncmp("getloc:", string->mText, 7) == 0) {
            u16 *source = GetLocalizableCommandTable::Instance()->ExecuteCommand(string->mText + 7, string->mText + 7);
            if (source) {
                ewcscpy(text, source);
                SimsAptFreeFunc(source);
            }
        } else if (string->mText) {
            UTF8ToUCS2(string->mText, strlen(string->mText) + 1, text);
            UIQDTarget::UIQDSubstitutionStrings(text);
        }
        u32 colour = string->mColour;
        EVec4 rgba;
        rgba.x = ((colour >> 16) & 0xff) * (1.0f / 255.0f);
        rgba.y = ((colour >> 8) & 0xff) * (1.0f / 255.0f);
        rgba.z = (colour & 0xff) * (1.0f / 255.0f);
        rgba.w = 1.0f;
        EVec2 origin(string->mX1, string->mY1);
        EVec2 bounds(string->mX2, string->mY2);
        AptParagraph *paragraph = new AptParagraph;
        paragraph->Build(origin, bounds, string->mFontSize, rgba,
                         (AptParagraph::AptStringAlignment)string->mAlign, text);
        string->mParagraph = paragraph;
        MainHeap()->Free(text);
        int lines = 0;
        AptLine *line = paragraph->mLines;
        while (line) {
            line = line->mNext;
            lines++;
        }
        parms->mMaxScroll = lines;
        parms->field_0x40 = string->mParagraph->field_0x2c.x * (1.0f / 640.0f);
        parms->field_0x44 = string->mParagraph->field_0x2c.y * (1.0f / 448.0f);
    }
    return string;
}

// A box for each text field, in one of eight colours, while _globals has the option on.
void Debug_DrawTextBox(ERC *rc, EVec2 &corner, EVec2 &opposite, int number)
{
    if (corner.x < 0.0f)
        corner.x = 0.0f;
    if (corner.x > 1.0f)
        corner.x = 1.0f;
    if (corner.y < 0.0f)
        corner.y = 0.0f;
    if (corner.y > 1.0f)
        corner.y = 1.0f;
    if (opposite.x < 0.0f)
        opposite.x = 0.0f;
    if (opposite.x > 1.0f)
        opposite.x = 1.0f;
    if (opposite.y < 0.0f)
        opposite.y = 0.0f;
    if (opposite.y > 1.0f)
        opposite.y = 1.0f;
    EVec4 colour;
    f32 alpha = 0.25f;
    switch (number % 8) {
    case 0:
        colour = EVec4(1.0f, 0.0f, 0.0f, alpha);
        break;
    case 1:
        colour = EVec4(0.0f, 1.0f, 0.0f, alpha);
        break;
    case 2:
        colour = EVec4(0.0f, 0.0f, 1.0f, alpha);
        break;
    case 3:
        colour = EVec4(1.0f, 1.0f, 0.0f, alpha);
        break;
    case 4:
        colour = EVec4(0.0f, 1.0f, 1.0f, alpha);
        break;
    case 5:
        colour = EVec4(1.0f, 0.0f, 1.0f, alpha);
        break;
    case 6:
        colour = EVec4(0.75f, 0.75f, 0.75f, alpha);
        break;
    default:
        colour = EVec4(1.0f, 1.0f, 1.0f, alpha);
        break;
    }
    rc->Texture(0, 0);
    rc->Rect(corner, opposite, EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), colour, 0.0f);
}

#define CLAMP01(v) ((v) >= 0.0f ? ((v) <? 1.0f) : 0.0f)

// The movie's colour transform in the renderer's order, each part from 0 to 1.
static inline void GetColourTransform(EVec4 &scale, EVec4 &translate)
{
    scale[0] = CLAMP01(colourScale[1]);
    scale[1] = CLAMP01(colourScale[2]);
    scale[2] = CLAMP01(colourScale[3]);
    scale[3] = CLAMP01(colourScale[0]);
    translate[0] = CLAMP01(colourTranslate[1]);
    translate[1] = CLAMP01(colourTranslate[2]);
    translate[2] = CLAMP01(colourTranslate[3]);
    translate[3] = CLAMP01(colourTranslate[0]);
}

// A point times a matrix, leaving out the third row: the movie's matrix has nothing there, and the
// points have no depth. PS2 only; the Wii build uses the full product here. Name ours.
static inline EVec3 TransformFlat(const EVec3 &v, const EMat4 &mat)
{
    f32 x = v.x * mat.m[0][0] + v.y * mat.m[1][0];
    f32 y = v.x * mat.m[0][1] + v.y * mat.m[1][1];
    f32 z = v.x * mat.m[0][2] + v.y * mat.m[1][2];
    if (v.z != 0.0f) {
        x += v.z * mat.m[2][0];
        y += v.z * mat.m[2][1];
        z += v.z * mat.m[2][2];
    }
    return EVec3(x + mat.m[3][0], y + mat.m[3][1], z + mat.m[3][2]);
}

// Name ours, like EVec3 *= EMat4.
static inline EVec3 &FlatMul(EVec3 &v, const EMat4 &mat)
{
    v = TransformFlat(v, mat);
    return v;
}

#ifdef NON_MATCHING
// A copy the caller gets by value: the game makes the address of its matrix anew at each use. Name
// ours.
static inline EMat4 CopyMatrix(const EMat4 &mat) { return mat; }

// Draws a text field: its paragraph if it has one, or else its text in the middle of its box. The
// text's colour goes through the movie's colour transform and its place through the movie's matrix.
// With -ffast-math all 586 words match as written here. Without it ours has 594, 244 of them different:
// the game leaves out the third row's products for the first corner, whose z is 0, and keeps them for
// the others, whose z is 0 too but is copied from the first. FlatMul for the first corner gives 580
// words, 25 of them different: its products come in other registers.
void drawStringEor(void *handle, AptMaskRenderOperation operation)
{
    AptAuxString *string = (AptAuxString *)handle;
    if (gpFont) {
        strlen(string->mText);
        EVec4 colour;
        EVec4 scale;
        EVec4 translate;
        colour.x = ((string->mColour >> 16) & 0xff) * (1.0f / 255.0f);
        colour.y = ((string->mColour >> 8) & 0xff) * (1.0f / 255.0f);
        colour.z = (string->mColour & 0xff) * (1.0f / 255.0f);
        colour.w = 1.0f;
        GetColourTransform(scale, translate);
        colour.Mult(colour, scale);
        colour += translate;
        EVec2 offset;
        offset.x = vertexMatrix[3][0] / (f32)_pGfx->mActualScreenXSize;
        offset.y = vertexMatrix[3][1] / (f32)_pGfx->mActualScreenYSize;
        EVec2 size;
        size.x = vertexMatrix[0][0];
        size.y = vertexMatrix[1][1];
        if (_globals.mEnableFlashBoundingBoxes) {
            EVec3 corner(string->mX1, string->mY1, 0.0f);
            EVec3 opposite(string->mX2, string->mY2, 0.0f);
            const EMat4 &projection = _gpAptViewer->GetNormalizedProjection();
            corner *= vertexMatrix;
            corner *= projection;
            opposite *= vertexMatrix;
            opposite *= projection;
            int number = (int)(corner.y * 16.0f + corner.x * 16.0f);
            Debug_DrawTextBox(gPrc, *(EVec2 *)&corner, *(EVec2 *)&opposite, number);
        }
        gpFont->Select(gPrc);
        gpFont->SetColor(colour);
        if (string->mParagraph) {
            if (iUseStencil) {
                gPrc->Stencil(1, 2, 0);
                gPrc->ZTest(false, 2, 0, 0);
            } else {
                gPrc->Stencil(1, 0, 0);
            }
            EMat4 matrix(CopyMatrix(vertexMatrix));
            EShader::m_gLastShaderSet = 0;
            gpFont->SetSize(string->mParagraph->mSize, 1.0f, true);
            string->mParagraph->Draw(gPrc, &matrix, &scale, &translate);
        } else {
            EVec2 low;
            low.x = string->mX1 / (f32)_pGfx->mActualScreenXSize;
            low.y = string->mY1 / (f32)_pGfx->mActualScreenYSize;
            EVec2 high;
            high.x = string->mX2 / (f32)_pGfx->mActualScreenXSize;
            high.y = string->mY2 / (f32)_pGfx->mActualScreenYSize;
            EVec2 extent;
            extent.x = high.x - low.x;
            extent.y = high.y - low.y;
            EVec2 start;
            start.x = low.x + offset.x;
            start.y = low.y + offset.y;
            EVec2 middle;
            middle.x = start.x + extent.x * 0.5f;
            middle.y = start.y + extent.y * 0.5f;
            u16 *text = (u16 *)MainHeap()->MallocWrapper(0x1000, 0);
            UTF8ToUCS2(string->mText, strlen(string->mText) + 1, text);
            EVec2 textSize;
            textSize = gpFont->GetStringSize(text, 0, false);
            gpFont->Draw(gPrc, text, middle, (EFontAlignX)2, (EFontAlignY)2, 0, 0, (EFontMatrixType)0, 0, 0);
            MainHeap()->Free(text);
        }
    }
}
#endif

// Draws a clip that the game fills in. CCR2D is one of UI2D's shaders, CCRMA and CCRMS the same
// but adding to or taking from the mask, CCR3D a 3D object and CCRCB what a UI target draws. The
// last part of the variables' path is its name, and the shape under it gives the place.
void customControlRender(const char *control, const char *variables, void *handle, const char *settings)
{
    if (handle) {
        AptAuxShape *shape = (AptAuxShape *)handle;
        int i = strlen(variables);
        while (--i > 0 && variables[i - 1] != '/')
            ;
        const char *name = variables + i;
        EShader::m_gLastShaderSet = 0;
        const EMat4 &projection = _gpAptViewer->GetNormalizedProjection();
        float rect[16];
        EVec2 low;
        EVec2 high;
        EVec2 screenLow;
        EVec2 screenHigh;
        EVec3 corner;
        EVec3 opposite;
        EVec4 scale;
        EVec4 translate;
        GetColourTransform(scale, translate);
        if (shape->mUnitCount == 1 && shape->mUnits[0]->mTriangles == 2) {
            const float *position = shape->mUnits[0]->mVertices;
            low.x = position[0];
            low.y = position[1];
            high = low;
            for (int count = 0; count < 5; count++) {
                float x = *position++;
                float y = *position++;
                if (low.x > x)
                    low.x = x;
                if (low.y > y)
                    low.y = y;
                if (high.x < x)
                    high.x = x;
                if (high.y < y)
                    high.y = y;
            }
            corner.Set(low.x, low.y, 0.0f);
            FlatMul(corner, vertexMatrix);
            corner *= projection;
            screenLow = *(EVec2 *)&corner;
            opposite.Set(high.x, high.y, 0.0f);
            FlatMul(opposite, vertexMatrix);
            opposite *= projection;
            screenHigh = *(EVec2 *)&opposite;
        }
        int maskAdd = 0;
        int maskSubtract = 0;
        if (strcmp(control, "CCRMA") == 0)
            maskAdd = 1;
        else if (strcmp(control, "CCRMS") == 0)
            maskSubtract = 1;
        if (strcmp(control, "CCR2D") == 0 || maskAdd || maskSubtract) {
            ERShader *shader = UI2D::Instance()->GetShader(name);
            if (!shader)
                return;
            if (maskAdd) {
                if (iUseStencil == 0) {
                    gPrc->Stencil(2, 0, 0);
                    EVec4 clear(0.0f);
                    gPrc->Texture(0, 0);
                    gPrc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                               clear, 0.0f);
                }
                gPrc->Stencil(2, 0, 1);
                iUseStencil++;
            } else if (maskSubtract) {
                gPrc->Stencil(2, 0, 0);
                iUseStencil--;
            } else if (iUseStencil) {
                gPrc->Stencil(1, 2, 0);
            } else {
                gPrc->Stencil(1, 0, 0);
            }
            EVec4 colour(1.0f);
            colour.Mult(colour, scale);
            colour += translate;
            shader->Select(gPrc, 0);
            if (!maskAdd && !maskSubtract)
                gPrc->ZTest(false, 2, 0, 0);
            if (low.x != -high.x) {
                float half = (high.x - low.x) * 0.5f;
                vertexMatrix[3] += vertexMatrix[0] * (high.x - half);
                high.x = half;
            }
            if (low.y != -high.y) {
                float half = (high.y - low.y) * 0.5f;
                vertexMatrix[3] += vertexMatrix[1] * (high.y - half);
                high.y = half;
            }
            rect[0] = -high.x;
            rect[1] = -high.y;
            rect[2] = high.x;
            rect[3] = high.y;
            rect[4] = 0.0f;
            rect[5] = 1.0f;
            rect[6] = 1.0f;
            rect[7] = 0.0f;
            f32 scaleX = projection[0][0];
            f32 scaleY = projection[1][1];
            rect[8] = vertexMatrix[0][0] * scaleX;
            rect[9] = vertexMatrix[0][1] * scaleY;
            rect[10] = vertexMatrix[3][0] * scaleX + projection[3][0];
            rect[11] = 0.0f;
            rect[12] = vertexMatrix[1][0] * scaleX;
            rect[13] = vertexMatrix[1][1] * scaleY;
            rect[14] = vertexMatrix[3][1] * scaleY + projection[3][1];
            rect[15] = 0.0f;
            gPrc->RectListRot(1, rect, colour, 0.0f);
        } else if (strcmp(control, "CCR3D") == 0) {
            CUnlockDisplay *display = UI3D::Instance()->GetDisplayObject(name);
            if (!display)
                return;
            display->SetDisplayBox(screenLow.x, screenLow.y, screenHigh.x, screenHigh.y);
            display->Draw(gPrc);
        } else if (strcmp(control, "CCRCB") == 0) {
            low = (const EVec2 &)TransformFlat(EVec3(low.x, low.y, 0.0f), vertexMatrix);
            s_drawCBparams.mMin = &low;
            high = (const EVec2 &)TransformFlat(EVec3(high.x, high.y, 0.0f), vertexMatrix);
            s_drawCBparams.mMax = &high;
            s_drawCBparams.mMultiply = &scale;
            s_drawCBparams.mAdd = &translate;
            UIUserDrawCBTable::Instance()->ExecuteCallback(gPrc, name);
        } else {
            return;
        }
        EShader::m_gLastShaderSet = 0;
    }
}
