#include "common/ReconBuffer.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/ObjectItem.h"
#include "game/simulator/core/OwnableItem.h"
#include "game/simulator/core/TokenItem.h"

// The items, each behind its category, then the words of collected bits. A file with another number
// of words than this game has tokens for gives what fits.
void InventoryItems::DoStream(ReconBuffer *buffer, int version)
{
    s16 count = mItems.size();
    buffer->Recon16(&count, 1);
    if (version >= 0x69) {
        s8 nonTokens = mNonTokenCount;
        buffer->Recon8(&nonTokens, 1);
        mNonTokenCount = nonTokens;
    }
    for (int i = 0; i < count; i++) {
        if (buffer->IsReading()) {
            InventoryItem *item = 0;
            s8 category;
            buffer->Recon8(&category, 1);
            switch (category) {
            case 0:
                item = new ObjectItem;
                break;
            case 1:
                item = new OwnableItem;
                break;
            case 2:
                item = new TokenItem;
                break;
            case 3:
                item = new ClothingItem;
                break;
            }
            if (item) {
                item->DoStream(buffer, version);
                SetInstanceID(item);
                mItems.push_back(item);
            }
        } else {
            s8 category = mItems[i]->GetCategory();
            buffer->Recon8(&category, 1);
            mItems[i]->DoStream(buffer, version);
        }
    }
    bool reading = buffer->IsReading();
    if (version >= 0x7a) {
        if (reading) {
            int words;
            buffer->Recon32(&words, 1);
            if (mCollectedWords != words) {
                memset(mCollectedBits, 0, mCollectedWords * sizeof(s32));
                if (mCollectedWords < words) {
                    buffer->Recon32((int *)mCollectedBits, mCollectedWords);
                    for (int i = mCollectedWords; i < words; i++) {
                        int unused;
                        buffer->Recon32(&unused, 1);
                    }
                } else if (words > 0) {
                    buffer->Recon32((int *)mCollectedBits, words);
                }
            } else if (mCollectedWords) {
                buffer->Recon32((int *)mCollectedBits, mCollectedWords);
            }
        } else {
            buffer->Recon32(&mCollectedWords, 1);
            if (mCollectedWords)
                buffer->Recon32((int *)mCollectedBits, mCollectedWords);
        }
    }
}
