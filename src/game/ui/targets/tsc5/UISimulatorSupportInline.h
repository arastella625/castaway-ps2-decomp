#ifndef GAME_UI_TARGETS_TSC5_UISIMULATORSUPPORTINLINE_H
#define GAME_UI_TARGETS_TSC5_UISIMULATORSUPPORTINLINE_H

#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// The bodies of UISimulatorSupport functions that PS2 also inlines into their callers.
namespace UISimulatorSupport {

inline ObjSelector *get_obj_selectorInline(int guid)
{
    ObjectFolder *folder = GetObjectFolder();
    if (folder == 0)
        return 0;
    return folder->GetSelectorByGUID(guid);
}

inline ObjectResData *GetResData(s16 *definition)
{
    return *(ObjectResData **)&definition[0x60];
}

// Wii's name: the master selector, or the first of its sub-selectors, that has resource data.
inline ObjSelector *FindSelectorContainingResData(ObjSelector *selector)
{
    ObjectFolder *folder = selector->mFolder;
    ObjSelector *current = selector->GetMasterSelector();
    int i = 0;
    while (current != 0) {
        s16 *definition = current->GetDefinition();
        if (definition && *(ObjectResData **)&definition[0x60])
            return current;
        current = folder->GetNthSubSelector(current, i++);
    }
    return 0;
}

inline ObjectResData *GetResDataFromSelectorInline(ObjSelector *selector)
{
    ObjSelector *found = FindSelectorContainingResData(selector);
    if (found == 0)
        return 0;
    s16 *definition = found->GetDefinition();
    return *(ObjectResData **)&definition[0x60];
}

// Wii's name.
inline u32 GetObjectIconFromSelector(ObjSelector *selector)
{
    ObjectResData *data = GetResDataFromSelectorInline(selector);
    u32 icon = 0;
    if (data)
        icon = data->mIconShader;
    return icon;
}

}

#endif
