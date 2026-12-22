#ifndef APTDATE_H
#define APTDATE_H

#include "AptObject.h"

// Wii: AptSysClock, a date and time taken apart. 0x20 bytes.
struct AptSysClock {
    int mSeconds;      // 0x00
    int mMinutes;      // 0x04
    int mHours;        // 0x08
    int field_0xC;     // 0x0C: not copied by setDates
    int mDay;          // 0x10: of the month, from 1
    int mMonth;        // 0x14: from 0
    int mYear;         // 0x18: in full
    int mMilliseconds; // 0x1C
};

// Wii: AptDate (AptDate.cpp), Flash's Date object: the same moment in local time and in UTC.
// The members before +0x24 are AptObject's; the script methods prove the clocks.
class AptDate : public AptObject {
public:
    AptSysClock mLocal;  // 0x24
    AptSysClock mUTC;    // 0x44
    int mTimezoneOffset; // 0x64: hours to take from local time for UTC

    AptDate(); // not found yet

    int dateIsYearLeap(int year);                                   // 0x38D618
    int dateGetNumDaysInMonth(int month, int year);                 // 0x38D668
    // Copies a clock, moving it by an offset in hours.
    void setDates(AptSysClock *from, AptSysClock *to, int offset);  // 0x38D6D8
    int getDayOfWeek(int year, int month, int day);                 // 0x38D800
    void toString(EAStringC &string);                               // 0x38DA58

    // The methods scripts call. The second argument is how many arguments are on the stack.
    static AptValue *sMethod_getDate(AptValue *self, int count); // 0x38DD70
    static AptValue *sMethod_getDay(AptValue *self, int count); // 0x38DE38
    static AptValue *sMethod_getFullYear(AptValue *self, int count); // 0x38DF10
    static AptValue *sMethod_getHours(AptValue *self, int count); // 0x38DFD8
    static AptValue *sMethod_getMilliseconds(AptValue *self, int count); // 0x38E0A0
    static AptValue *sMethod_getMinutes(AptValue *self, int count); // 0x38E168
    static AptValue *sMethod_getMonth(AptValue *self, int count); // 0x38E230
    static AptValue *sMethod_getSeconds(AptValue *self, int count); // 0x38E2F8
    static AptValue *sMethod_getTime(AptValue *self, int count); // 0x38E3C0
    static AptValue *sMethod_getTimezoneOffset(AptValue *self, int count); // 0x38E480
    static AptValue *sMethod_getUTCDate(AptValue *self, int count); // 0x38E558
    static AptValue *sMethod_getUTCDay(AptValue *self, int count); // 0x38E620
    static AptValue *sMethod_getUTCFullYear(AptValue *self, int count); // 0x38E6F8
    static AptValue *sMethod_getUTCHours(AptValue *self, int count); // 0x38E7C0
    static AptValue *sMethod_getUTCMilliseconds(AptValue *self, int count); // 0x38E888
    static AptValue *sMethod_getUTCMinutes(AptValue *self, int count); // 0x38E950
    static AptValue *sMethod_getUTCMonth(AptValue *self, int count); // 0x38EA18
    static AptValue *sMethod_getUTCSeconds(AptValue *self, int count); // 0x38EAE0
    static AptValue *sMethod_getYear(AptValue *self, int count); // 0x38EBA8
    static AptValue *sMethod_setDate(AptValue *self, int count); // 0x38EC78
    static AptValue *sMethod_setFullYear(AptValue *self, int count); // 0x38ED80
    static AptValue *sMethod_setHours(AptValue *self, int count); // 0x38EF00
    static AptValue *sMethod_setMilliseconds(AptValue *self, int count); // 0x38F008
    static AptValue *sMethod_setMinutes(AptValue *self, int count); // 0x38F110
    static AptValue *sMethod_setMonth(AptValue *self, int count); // 0x38F218
    static AptValue *sMethod_setSeconds(AptValue *self, int count); // 0x38F320
    static AptValue *sMethod_setTime(AptValue *self, int count); // 0x38F428
    static AptValue *sMethod_setUTCDate(AptValue *self, int count); // 0x38F4E8
    static AptValue *sMethod_setUTCFullYear(AptValue *self, int count); // 0x38F5F8
    static AptValue *sMethod_setUTCHours(AptValue *self, int count); // 0x38F778
    static AptValue *sMethod_setUTCMilliseconds(AptValue *self, int count); // 0x38F888
    static AptValue *sMethod_setUTCMinutes(AptValue *self, int count); // 0x38F998
    static AptValue *sMethod_setUTCMonth(AptValue *self, int count); // 0x38FAA8
    static AptValue *sMethod_setUTCSeconds(AptValue *self, int count); // 0x38FBB8
    static AptValue *sMethod_setYear(AptValue *self, int count); // 0x38FCC8
    static AptValue *sMethod_toString(AptValue *self, int count); // 0x38FDD0
    static AptValue *sMethod_UTC(AptValue *self, int count); // 0x38FF28
    static void CleanNativeFunctions(); // 0x391C10
};

inline AptDate *AptValue::c_date() const { return (AptDate *)this; }

#endif
