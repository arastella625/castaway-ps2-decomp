#include "common/ReconBuffer.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/BString2.h"

static const u16 sChimpName[] = {'C', 'h', 'i', 'm', 'p', 0};

// Everything saved of a neighbour. What versions before 128 held of its memories is read and dropped,
// as a run of 16-bit values for each and one of words; how many, those before 106 don't say. From
// version 129 a chimp's name is saved with it.
void Neighbor::DoStream(ReconBuffer *buffer, int version)
{
    if (version < 0x6a) {
        int unused;
        if (version < 0x1e) {
            unused = 0;
        } else {
            unused = 4;
            buffer->Recon32(&unused, 1);
        }
    }
    buffer->ReconString(mName);
    buffer->ReconInt((int *)&pad_0x14, 1);
    buffer->ReconInt(&mPersDataVersion, 1);
    if (mPersDataVersion)
        buffer->Recon16(mPersonData, 0x31);
    buffer->ReconFloat(mMotives.mMotives, 16);
    buffer->ReconFloat(mMotives.mOldMotives, 16);
    buffer->Recon16(&mID, 1);
    buffer->Recon32(&field_0x8, 1);
    if (buffer->IsReading())
        mSelector = GetObjectFolder()->GetSelectorByGUID(field_0x8);
    mRelations->DoStream(buffer, version);
    if (version >= 0x5f && version < 0x67) {
        int unused = 0;
        buffer->Recon32(&unused, 1);
    }
    if (version < 0x80 && buffer->IsReading()) {
        int runs = 0;
        int words = 0;
        if (version < 0x6a) {
            runs = 20;
            words = 7;
        } else if (version >= 0x6a) {
            buffer->ReconInt(&runs, 1);
            buffer->ReconInt(&words, 1);
        }
        for (int i = 0; i < runs; i++) {
            s16 unused;
            buffer->Recon16(&unused, 1);
            buffer->Recon16(&unused, 1);
            if (version >= 0x68)
                buffer->Recon16(&unused, 1);
            if (version >= 0x60)
                buffer->Recon16(&unused, 1);
            buffer->Recon16(&unused, 1);
        }
        int *unused = new int[words];
        buffer->ReconInt(unused, words);
        delete unused;
    }
    if (mSelector->mServiceNPC)
        SetSimType((PersistentData::tSimType)mSelector->mServiceNPC->mType);
    if (version >= 0x81 && IsChimp()) {
        if (buffer->IsReading()) {
            BString2 name;
            BString2 chimp(sChimpName);
            buffer->ReconString(name);
            if (name != chimp)
                mSelector->SetUserName(name);
        } else {
            BString2 name(mSelector->GetUserName());
            buffer->ReconString(name);
        }
    }
}
