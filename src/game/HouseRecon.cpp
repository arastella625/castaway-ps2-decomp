#include "game/HouseRecon.h"
#include "common/ReconBuffer.h"
#include "game/simulator/objectdata/XObjLang.h"

HouseRecon::HouseRecon() : mNumObjects(0), mNumSelectors(0)
{
}

HouseRecon::~HouseRecon()
{
}

void ObjectSaveTypeTable3::DoStream(ReconBuffer *buffer, int version)
{
    HouseRecon *recon = mRecon;
    HRSelector *selectors = recon->mSelectors;
    int &count = recon->mNumSelectors;
    ObjectFolder *folder = GetObjectFolder();
    count = 0;
    if (!buffer->IsReading()) {
        while (selectors[count].mGUID && selectors[count].mSkip)
            count++;
    }
    buffer->Recon32(&selectors[count].mGUID, 1);
    while (selectors[count].mGUID) {
        if (version > 0) {
            buffer->Recon32(&selectors[count].field_0x4, 1);
            buffer->Recon32(&selectors[count].field_0x8, 1);
        }
        buffer->Recon16(&selectors[count].mID, 1);
        if (version > 1)
            buffer->Recon16(&selectors[count].field_0xe, 1);
        else
            selectors[count].field_0xe = -1;
        buffer->ReconString(selectors[count].mName);
        selectors[count].mSelector = folder->GetSelectorByGUID(selectors[count].mGUID);
        selectors[count].mSkip = 0;
        count++;
        if (!buffer->IsReading()) {
            while (selectors[count].mGUID && selectors[count].mSkip)
                count++;
        }
        buffer->Recon32(&selectors[count].mGUID, 1);
    }
}

void ObjectSaveIDTable::DoStream(ReconBuffer *buffer, int version)
{
    HouseRecon *recon = mRecon;
    HouseRecon::Object *objects = recon->mObjects;
    int &count = recon->mNumObjects;
    bool compressed = true;
    buffer->ReconBool(&compressed);
    if (compressed)
        buffer->EnableCompression();
    s16 id;
    s16 type;
    buffer->Recon16(&id, 1);
    count = 0;
    while (id) {
        buffer->Recon16(&type, 1);
        objects[count].mSelector = findHRSel(type);
        objects[count].mID = id;
        count++;
        buffer->Recon16(&id, 1);
    }
}

HRSelector *ObjectSaveIDTable::findHRSel(s16 id) const
{
    HouseRecon *recon = mRecon;
    int &count = recon->mNumSelectors;
    HRSelector *selectors = recon->mSelectors;
    HRSelector *found = 0;
    for (int i = 0; i < count; i++) {
        if (selectors[i].mID == id) {
            found = &selectors[i];
            break;
        }
    }
    return found;
}
