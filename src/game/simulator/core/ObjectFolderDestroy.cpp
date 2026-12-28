// The game calls the copies of the map iterator's functions here.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE

#include "game/simulator/core/Commander.h"
#include "game/simulator/core/FileAllocator.h"
#include "game/simulator/core2/QuickResFile.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "engine/manager/EShaderManager.h"

void DestroySkillLookup(); // 0x1E1328

// 0x21BE50
void ObjectFolder::Destroy()
{
    DestroySkillLookup();
    {
        SelectorHashIterator it;
        SelectorHashIterator end = mSelectors.end();
        it = mSelectors.begin();
        while (it != end) {
            ObjSelector *selector = *it;
            ++it;
            mSelectors.removeNode(selector);
            DestroySelector(selector);
        }
    }
    if (mGlobalFile) {
        if (mFiles)
            mFiles->Release((QuickResFile *)mGlobalFile);
        mGlobalFile = 0;
    }
    mObjectsPath.erase();
    mGamePath.erase();
    mSelectors.clear();
    if (mDatabase) {
        mDatabase->DelRef();
        mDatabase = 0;
    }
    if (mNPCDatabase) {
        mNPCDatabase->DelRef();
        mNPCDatabase = 0;
    }
    if (mFiles) {
        // Files still open: the names are read and dropped.
        if (mFiles->size()) {
            FileList::Files::const_iterator file;
            for (file = mFiles->begin(); file != mFiles->end(); ++file) {
                iResFile *open = (*file).second.mFile;
                StackString<260> name;
                open->GetFileName(name);
            }
        }
        delete mFiles;
        mFiles = 0;
    }
    for (ObjectTypeAttrBlock **block = mTypeAttrBlocks.begin(); block != mTypeAttrBlocks.end(); ++block)
        delete *block;
    mTypeAttrBlocks.clear();
    mInitialized = 0;
    GlobalDispatchInline(0x89, 0);
}
