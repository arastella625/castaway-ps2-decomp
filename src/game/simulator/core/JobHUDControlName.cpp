#include "common/eastl.h"
#include "game/simulator/utility/StackString.h"

typedef eastl::vector<StackString<64>, eastl::allocator> NameList;

extern NameList JobControlNameList; // 0x5108E0  Wii's name

// The HUD's control for each of a job's six bars, listed on the first call; 0 past the last.
const char *GetJobHUDControlName(s16 index)
{
    if (JobControlNameList.size() == 0) {
        StackString<64> name("bar0");
        JobControlNameList.push_back(name);
        name.erase();
        name.append("bar1", -1);
        JobControlNameList.push_back(name);
        name.erase();
        name.append("bar2", -1);
        JobControlNameList.push_back(name);
        name.erase();
        name.append("bar3", -1);
        JobControlNameList.push_back(name);
        name.erase();
        name.append("bar4", -1);
        JobControlNameList.push_back(name);
        name.erase();
        name.append("mood/job score", -1);
        JobControlNameList.push_back(name);
        name.erase();
    }
    if (index >= (int)JobControlNameList.size())
        return 0;
    return JobControlNameList[index].c_str();
}
