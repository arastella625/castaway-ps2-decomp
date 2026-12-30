#include "game/ui/targets/tsc6/COLTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/InventoryItems.h"

// A 1 for each piece the tribe has and a 0 for each it lacks, with commas, for the movie.
char *COLTarget::GetCountsString()
{
    int pieces = 0;
    InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
    if (inventory) {
        switch (mTab) {
        case 0:
            pieces = inventory->GetHieroglyphPieceCount();
            break;
        case 1:
            pieces = inventory->GetTreasureMapPieceCount();
            break;
        }
    }
    int count = GetNumberOfPiecesThisTab();
    int size = count * 3 + 1;
    char *text = (char *)SimsAptMalloc(size);
    memset(text, 0, size);
    char *end = text;
    for (int i = 1; i <= count; i++) {
        if (pieces >= i)
            Sprintf(end, "%d,", 1);
        else
            Sprintf(end, "%d,", 0);
        end += strlen(end);
    }
    return text;
}
