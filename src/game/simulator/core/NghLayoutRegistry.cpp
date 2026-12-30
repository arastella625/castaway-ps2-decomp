#include "game/simulator/core/NghResFile.h"

// Four subsections of a kind have IDs that differ in the last character: Uid1 to Uid4, or Uix1
// to Uix4. The section holds the first one's.
bool NghLayout::IsOffsetARegistrySubSection(u32 offset, NghResFile::RegistryID &id,
                                            NghResFile::SectionID &section)
{
    bool found = true;
    section = (NghResFile::SectionID)0;
    NghSubSectionIterator it(this);
    while (it.GetCurrOffset() != offset) {
        if (it.GetCurrSubSectionSize() == 0)
            break;
        it.Next();
    }
    id = (NghResFile::RegistryID)mSections[it.GetCurrSection()].mRegistryID;
    if (id == 0)
        return false;
    u32 first = mSections[it.GetCurrSection()].mSectionID;
    u32 index = it.GetCurrSubSection();
    if (first == 'Uid1') {
        switch (index) {
        case 0:
            section = (NghResFile::SectionID)'Uid1';
            break;
        case 1:
            section = (NghResFile::SectionID)'Uid2';
            break;
        case 2:
            section = (NghResFile::SectionID)'Uid3';
            break;
        case 3:
            section = (NghResFile::SectionID)'Uid4';
            break;
        default:
            found = false;
            break;
        }
    } else if (first == 'Uix1') {
        switch (index) {
        case 0:
            section = (NghResFile::SectionID)'Uix1';
            break;
        case 1:
            section = (NghResFile::SectionID)'Uix2';
            break;
        case 2:
            section = (NghResFile::SectionID)'Uix3';
            break;
        case 3:
            section = (NghResFile::SectionID)'Uix4';
            break;
        default:
            found = false;
            break;
        }
    }
    return found;
}
