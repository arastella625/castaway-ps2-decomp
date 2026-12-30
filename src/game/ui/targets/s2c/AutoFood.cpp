#include "game/ui/targets/s2c/AutoFood.h"
#include "common/StringFunctions.h"
#include "game/simulator/utility/Random.h"

// Picks up to four ingredients at random, each from a tab of its own, makes the meal of them
// and takes them out of the family's inventory. Meal 0xD needs three of each. 0 when nothing
// could be made.
int AutoFood::AutonomousFoodSelection(int meal, int object, int count)
{
    int needed = 1;
    if (meal == 0xD)
        needed = 3;
    mFridge.Initialize(count);
    int tabs[9];
    int numTabs = 0;
    memset(tabs, 0, sizeof(tabs));
    int tab;
    for (tab = 0; tab < 9; tab++) {
        int items = mFridge.GetTab(tab)->GetCount();
        if (items > 0) {
            if (needed == 1) {
                tabs[numTabs++] = tab;
            } else {
                bool found = false;
                for (int item = 0; item < items && !found; item++) {
                    if (mFridge.GetItem(tab, item)->GetCount() >= needed) {
                        found = true;
                        tabs[numTabs++] = tab;
                    }
                }
            }
        }
    }
    if (numTabs == 0)
        return 0;
    for (int swaps = 0; swaps < 0x71; swaps++) {
        int a = (int)(GetNextRandomNumber() & 0xFF) % numTabs;
        int b = (int)(GetNextRandomNumber() & 0xFF) % numTabs;
        int swapped = tabs[a];
        tabs[a] = tabs[b];
        tabs[b] = swapped;
    }
    int wanted;
    if (count < 1 || count > 4)
        wanted = 1;
    else
        wanted = count;
    if (wanted > numTabs)
        wanted = numTabs;
    IngredientToken *picked[4];
    memset(picked, 0, sizeof(picked));
    for (int i = 0; i < wanted; i++) {
        int from = tabs[i];
        int items = mFridge.GetTab(from)->GetCount();
        int item = (int)(GetNextRandomNumber() & 0xFF) % items;
        int tries = 0;
        RefrigeratorIngredient *ingredient;
        do {
            ingredient = mFridge.GetItem(from, item);
            item += 7;
            item %= items;
            if (tries++ > items + 1)
                return 0;
        } while (ingredient->GetCount() < needed);
        picked[i] = ingredient->mToken;
    }
    if (PlateManager::configure_object(object, picked[0], picked[1], picked[2], picked[3])) {
        InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
        for (int j = 0; j < 4; j++)
            if (picked[j])
                inventory->RemoveTokenItemOutOfLine(picked[j]->mID, needed);
    } else {
        return 0;
    }
    return 1;
}
