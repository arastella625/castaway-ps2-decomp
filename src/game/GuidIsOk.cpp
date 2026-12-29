#include "common/types.h"

// Whether an object type may leave its lot: false for the 33 on this list, which
// MarkUniqueObjects and HoodManager's eviction ask about.
bool GuidIsOk(int guid)
{
    switch (guid) {
    case (int)0x81E6BEF9:
    case (int)0x82EA227B:
    case (int)0x98301C41:
    case (int)0x9E12BF3C:
    case (int)0xAAB6C6A0:
    case (int)0xB906B10C:
    case (int)0xBF1C5EFC:
    case (int)0xBF6CB56A:
    case (int)0xC4BE2870:
    case (int)0xCED26913:
    case (int)0xD688B524:
    case (int)0xE25246D2:
    case (int)0xEDA366C9:
    case (int)0xBC25FAF:
    case (int)0x13470F00:
    case (int)0x1CD89442:
    case (int)0x37EDD197:
    case (int)0x38D059BF:
    case (int)0x3A6A0428:
    case (int)0x3DBF6753:
    case (int)0x3FD182D0:
    case (int)0x4A0C562F:
    case (int)0x4DE114EE:
    case (int)0x50323DB5:
    case (int)0x50907E06:
    case (int)0x61B89983:
    case (int)0x63E93FBA:
    case (int)0x6660026F:
    case (int)0x6ACAF6AD:
    case (int)0x6CB11C3C:
    case (int)0x6E3EC49D:
    case (int)0x70F69082:
    case (int)0x711CB03C:
        return false;
    }
    return true;
}
