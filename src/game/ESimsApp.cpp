#include "game/ESimsApp.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"

const char *ESimsApp::GetAppName()
{
    return "The Sims Castaway";
}

const char *ESimsApp::GetBuildVersion()
{
    return "PS2 The Sims 2 Console Build B.08.09.0";
}

void ESimsApp::SetNghName(const char *name) const
{
    if (strstr(name, ".ngh") || strstr(name, ".NGH")) {
        if (strlen(name) > 4) {
            strncpy(m_nameOfNgh, name, sizeof(m_nameOfNgh));
            m_nameOfNgh[0xf] = 0;
            _globals.field_0x164 = 0;
            if (stricmp("Island02.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 10;
            else if (stricmp("Island03.ngh", m_nameOfNgh) == 0)
                _globals.field_0x164 = 20;
        }
    }
}

void ESimsApp::SetStartLot(int lot) const
{
    m_startLot = lot;
}
