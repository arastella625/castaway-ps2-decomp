// Wii: StringPool.cpp. The table of the names Apt knows by number, and the pool the strings of a
// movie's actions share.
#define EASTRINGC_DEFER_INLINES
#include "AptValue.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "StringPool.h"

extern "C" void *memset(void *, int, unsigned int);

#define STRINGPOOL_FILE APT_SOURCE_DIR "string/StringPool.cpp"

// EAString.cpp has the same body.
inline u16 EAStringC::CalculateHashValue(const char *text)
{
    unsigned int hash = 0x811C9DC5;
    int c;
    while ((c = *text++) != 0) {
        if (c >= 'A' && c <= 'Z')
            c += 32;
        hash ^= c;
        hash *= 0x1000193;
    }
    u16 result = hash;
    if (result == 0)
        return 0x4567;
    return result;
}

void StringPool::Initialize(int size)
{
    for (int i = 0; i < 178; i++) {
        if (!saConstant[i].IsValid())
            saConstant[i].Validate();
    }
    saConstant[0] = EAStringC("__proto__");
    saConstant[1] = EAStringC("_alpha");
    saConstant[2] = EAStringC("_currentframe");
    saConstant[3] = EAStringC("_down");
    saConstant[4] = EAStringC("_droptarget");
    saConstant[5] = EAStringC("_focusrect");
    saConstant[6] = EAStringC("_framesloaded");
    saConstant[7] = EAStringC("_global");
    saConstant[8] = EAStringC("_height");
    saConstant[9] = EAStringC("_highquality");
    saConstant[10] = EAStringC("_left");
    saConstant[11] = EAStringC("_name");
    saConstant[12] = EAStringC("_quality");
    saConstant[13] = EAStringC("_right");
    saConstant[14] = EAStringC("_rotation");
    saConstant[15] = EAStringC("_soundbuftime");
    saConstant[16] = EAStringC("_target");
    saConstant[17] = EAStringC("_totalframes");
    saConstant[18] = EAStringC("_type");
    saConstant[19] = EAStringC("_up");
    saConstant[20] = EAStringC("_url");
    saConstant[21] = EAStringC("_visible");
    saConstant[22] = EAStringC("_width");
    saConstant[23] = EAStringC("_x");
    saConstant[24] = EAStringC("_xmouse");
    saConstant[25] = EAStringC("_xscale");
    saConstant[26] = EAStringC("_y");
    saConstant[27] = EAStringC("_ymouse");
    saConstant[28] = EAStringC("_yscale");
    saConstant[29] = EAStringC("aa");
    saConstant[30] = EAStringC("ab");
    saConstant[31] = EAStringC("abs");
    saConstant[32] = EAStringC("acos");
    saConstant[33] = EAStringC("Array");
    saConstant[34] = EAStringC("asin");
    saConstant[35] = EAStringC("atan");
    saConstant[36] = EAStringC("atan2");
    saConstant[37] = EAStringC("ba");
    saConstant[38] = EAStringC("bb");
    saConstant[39] = EAStringC("boolean");
    saConstant[40] = EAStringC("ceil");
    saConstant[41] = EAStringC("center");
    saConstant[42] = EAStringC("charAt");
    saConstant[43] = EAStringC("charCodeAt");
    saConstant[44] = EAStringC("Color");
    saConstant[45] = EAStringC("concat");
    saConstant[46] = EAStringC("contentType");
    saConstant[47] = EAStringC("controller");
    saConstant[48] = EAStringC("cos");
    saConstant[49] = EAStringC("Date");
    saConstant[50] = EAStringC("Error");
    saConstant[51] = EAStringC("exp");
    saConstant[52] = EAStringC("false");
    saConstant[53] = EAStringC("floor");
    saConstant[54] = EAStringC("fromCharCode");
    saConstant[55] = EAStringC("function");
    saConstant[56] = EAStringC("fXAxisValue");
    saConstant[57] = EAStringC("fYAxisValue");
    saConstant[58] = EAStringC("ga");
    saConstant[59] = EAStringC("gb");
    saConstant[60] = EAStringC("getBytesLoaded");
    saConstant[61] = EAStringC("getBytesTotal");
    saConstant[62] = EAStringC("getDate");
    saConstant[63] = EAStringC("getDay");
    saConstant[64] = EAStringC("getFullYear");
    saConstant[65] = EAStringC("getHours");
    saConstant[66] = EAStringC("getMilliseconds");
    saConstant[67] = EAStringC("getMinutes");
    saConstant[68] = EAStringC("getMonth");
    saConstant[69] = EAStringC("getRGB");
    saConstant[70] = EAStringC("getSeconds");
    saConstant[71] = EAStringC("getTime");
    saConstant[72] = EAStringC("getTimezoneOffset");
    saConstant[73] = EAStringC("getTransform");
    saConstant[74] = EAStringC("getUTCDate");
    saConstant[75] = EAStringC("getUTCDay");
    saConstant[76] = EAStringC("getUTCFullYear");
    saConstant[77] = EAStringC("getUTCHours");
    saConstant[78] = EAStringC("getUTCMilliseconds");
    saConstant[79] = EAStringC("getUTCMinutes");
    saConstant[80] = EAStringC("getUTCMonth");
    saConstant[81] = EAStringC("getUTCSeconds");
    saConstant[82] = EAStringC("getYear");
    saConstant[83] = EAStringC("indexOf");
    saConstant[84] = EAStringC("join");
    saConstant[85] = EAStringC("lastIndexOf");
    saConstant[86] = EAStringC("left");
    saConstant[87] = EAStringC("length");
    saConstant[88] = EAStringC("load");
    saConstant[89] = EAStringC("loaded");
    saConstant[90] = EAStringC("LoadVars");
    saConstant[91] = EAStringC("log");
    saConstant[92] = EAStringC("max");
    saConstant[93] = EAStringC("min");
    saConstant[94] = EAStringC("movieclip");
    saConstant[95] = EAStringC("NodeName");
    saConstant[96] = EAStringC("NodeValue");
    saConstant[97] = EAStringC("none");
    saConstant[98] = EAStringC("null");
    saConstant[99] = EAStringC("number");
    saConstant[100] = EAStringC("object");
    saConstant[101] = EAStringC("onData");
    saConstant[102] = EAStringC("onDragOut");
    saConstant[103] = EAStringC("onDragOver");
    saConstant[104] = EAStringC("onEnterFrame");
    saConstant[105] = EAStringC("onKeyDown");
    saConstant[106] = EAStringC("onKeyUp");
    saConstant[107] = EAStringC("onLoad");
    saConstant[108] = EAStringC("onMouseDown");
    saConstant[109] = EAStringC("onMouseMove");
    saConstant[110] = EAStringC("onMouseUp");
    saConstant[111] = EAStringC("onMouseWheel");
    saConstant[112] = EAStringC("onPress");
    saConstant[113] = EAStringC("onRelease");
    saConstant[114] = EAStringC("onReleaseOutside");
    saConstant[115] = EAStringC("onRollOut");
    saConstant[116] = EAStringC("onRollOver");
    saConstant[117] = EAStringC("onUnload");
    saConstant[118] = EAStringC("pop");
    saConstant[119] = EAStringC("pow");
    saConstant[120] = EAStringC("prototype");
    saConstant[121] = EAStringC("push");
    saConstant[122] = EAStringC("ra");
    saConstant[123] = EAStringC("random");
    saConstant[124] = EAStringC("rb");
    saConstant[125] = EAStringC("reverse");
    saConstant[126] = EAStringC("right");
    saConstant[127] = EAStringC("round");
    saConstant[128] = EAStringC("send");
    saConstant[129] = EAStringC("sendAndLoad");
    saConstant[130] = EAStringC("setDate");
    saConstant[131] = EAStringC("setFullYear");
    saConstant[132] = EAStringC("setHours");
    saConstant[133] = EAStringC("setMilliseconds");
    saConstant[134] = EAStringC("setMinutes");
    saConstant[135] = EAStringC("setMonth");
    saConstant[136] = EAStringC("setRGB");
    saConstant[137] = EAStringC("setSeconds");
    saConstant[138] = EAStringC("setTime");
    saConstant[139] = EAStringC("setTransform");
    saConstant[140] = EAStringC("setUTCDate");
    saConstant[141] = EAStringC("setUTCFullYear");
    saConstant[142] = EAStringC("setUTCHours");
    saConstant[143] = EAStringC("setUTCMilliseconds");
    saConstant[144] = EAStringC("setUTCMinutes");
    saConstant[145] = EAStringC("setUTCMonth");
    saConstant[146] = EAStringC("setUTCSeconds");
    saConstant[147] = EAStringC("setYear");
    saConstant[148] = EAStringC("shift");
    saConstant[149] = EAStringC("sin");
    saConstant[150] = EAStringC("slice");
    saConstant[151] = EAStringC("sort");
    saConstant[152] = EAStringC("sortOn");
    saConstant[153] = EAStringC("Sound");
    saConstant[154] = EAStringC("splice");
    saConstant[155] = EAStringC("split");
    saConstant[156] = EAStringC("sqrt");
    saConstant[157] = EAStringC("string");
    saConstant[158] = EAStringC("substr");
    saConstant[159] = EAStringC("substring");
    saConstant[160] = EAStringC("super");
    saConstant[161] = EAStringC("tan");
    saConstant[162] = EAStringC("target");
    saConstant[163] = EAStringC("TextFormat");
    saConstant[164] = EAStringC("this");
    saConstant[165] = EAStringC("toLowerCase");
    saConstant[166] = EAStringC("toString");
    saConstant[167] = EAStringC("toUpperCase");
    saConstant[168] = EAStringC("true");
    saConstant[169] = EAStringC("undefined");
    saConstant[170] = EAStringC("undefKey");
    saConstant[171] = EAStringC("unshift");
    saConstant[172] = EAStringC("UTC");
    saConstant[173] = EAStringC("xMax");
    saConstant[174] = EAStringC("xMin");
    saConstant[175] = EAStringC("XML");
    saConstant[176] = EAStringC("yMax");
    saConstant[177] = EAStringC("yMin");
    spPool = (AptString **)gpNonGCPoolManager->Allocate(size * sizeof(AptString *));
    memset(spPool, 0, size * sizeof(AptString *));
    spPoolSize = size;
}

void StringPool::Teardown()
{
    int i;
    for (i = 0; i < spPoolSize; i++) {
        AptString *string = spPool[i];
        int released = 0;
        while (string) {
            AptString *next = string->mNextFree;
            string->Release(__PRETTY_FUNCTION__, STRINGPOOL_FILE, 0x137);
            string = next;
            released = 1;
        }
        if (released)
            gpValuesToRelease->ReleaseValues();
    }
    gpNonGCPoolManager->Deallocate(spPool, spPoolSize * sizeof(AptString *));
    spPoolSize = 0;
    for (i = 0; i < 178; i++)
        saConstant[i].Clear();
}

AptString *StringPool::GetFromPool(const char *text)
{
    u16 hash = EAStringC::CalculateHashValue(text);
    u16 slot = hash % spPoolSize;
    for (AptString *string = spPool[slot]; string; string = string->mNextFree) {
        EAStringC *name = string->GetInternalString();
        if (name->GetHashValue() == hash && *name == text) {
            if (string->getGCRoot() != 0x3F)
                string->incGCRoot();
            return string;
        }
    }
    AptString *made = AptString::Create();
    made->mString = EAStringC(text);
    made->mString.CalculateHashValue();
    made->mNextFree = spPool[slot];
    spPool[slot] = made;
    made->AddRef(__PRETTY_FUNCTION__, STRINGPOOL_FILE, 0x1D0);
    made->incGCRoot();
    return made;
}

void StringPool::RemoveFromPool(AptString *string)
{
    unsigned int root = string->getGCRoot();
    if (root == 0x3F)
        return;
    string->decGCRoot();
    if (root == 1) {
        u16 slot = (int)string->mString.GetHashValue() % spPoolSize;
        AptString *item = spPool[slot];
        if (item == string) {
            spPool[slot] = string->mNextFree;
            string->Release(__PRETTY_FUNCTION__, STRINGPOOL_FILE, 0x247);
        } else {
            while (item->mNextFree != string)
                item = item->mNextFree;
            item->mNextFree = string->mNextFree;
            string->Release(__PRETTY_FUNCTION__, STRINGPOOL_FILE, 0x252);
        }
    }
}

// Frees the strings kept for reuse.
void StringPool::ClearTemporaryPool()
{
    while (spFirstFree) {
        AptString *next = spFirstFree->mNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = next;
    }
}
