#ifndef GAME_SIMULATOR_CORE_OBJECTSAVETYPETABLE_H
#define GAME_SIMULATOR_CORE_OBJECTSAVETYPETABLE_H

class ObjectFolder;
class ReconBuffer;

// Wii: ObjectSaveTypeTable, the types that a saved lot uses, by number
// (ObjectFolder::PrepareForModuleSave).
class ObjectSaveTypeTable {
public:
    ObjectFolder *mFolder; // 0x00  name ours

    ObjectSaveTypeTable(ObjectFolder *folder) : mFolder(folder) {}
    void DoStream(ReconBuffer *buffer, int version); // 0x21AF28
};

#endif
