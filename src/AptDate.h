#ifndef APTDATE_H
#define APTDATE_H

#include "AptObject.h"
#include "Apt.h"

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

    // Out of line on Wii; inlined on PS2 (_createObject). The clocks start at the present, their
    // difference gives the time zone, and an argument of -1 leaves a member alone.
    AptDate(int year, int month, int day, int hours, int minutes, int seconds, int milliseconds)
        : AptObject((AptVirtualFunctionTable_Indices)0x1d, 8)
    {
        mTimezoneOffset = 0;
        gAptFuncs.mGetRealTimeClock(&mLocal, true);
        gAptFuncs.mGetRealTimeClock(&mUTC, false);
        if (mLocal.mDay > mUTC.mDay || (mLocal.mDay == mUTC.mDay && mLocal.mHours > mUTC.mHours)) {
            if (mLocal.mDay > mUTC.mDay)
                mTimezoneOffset = 24 - mUTC.mHours + mLocal.mHours;
            else
                mTimezoneOffset = mLocal.mHours - mUTC.mHours;
        } else if (mLocal.mDay < mUTC.mDay || (mLocal.mDay == mUTC.mDay && mLocal.mHours < mUTC.mHours)) {
            if (mLocal.mDay < mUTC.mDay)
                mTimezoneOffset = mLocal.mHours - (mUTC.mHours + 24);
            else
                mTimezoneOffset = mLocal.mHours - mUTC.mHours;
        }
        mLocal.mYear = year == -1 ? mLocal.mYear : year;
        mLocal.mMonth = month == -1 ? mLocal.mMonth : month;
        mLocal.mDay = day == -1 ? mLocal.mDay : day;
        mLocal.mHours = hours == -1 ? mLocal.mHours : hours;
        mLocal.mMinutes = minutes == -1 ? mLocal.mMinutes : minutes;
        mLocal.mSeconds = seconds == -1 ? mLocal.mSeconds : seconds;
        mLocal.mMilliseconds = milliseconds == -1 ? mLocal.mMilliseconds : milliseconds;
        setDates(&mLocal, &mUTC, mTimezoneOffset);
    }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x38FF38
    virtual ~AptDate(); // 0x392458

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

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_getDate; // 0x49E6F4
    static AptValue *psMethod_getDay; // 0x49E6F8
    static AptValue *psMethod_getFullYear; // 0x49E6FC
    static AptValue *psMethod_getHours; // 0x49E700
    static AptValue *psMethod_getMilliseconds; // 0x49E704
    static AptValue *psMethod_getMinutes; // 0x49E708
    static AptValue *psMethod_getMonth; // 0x49E70C
    static AptValue *psMethod_getSeconds; // 0x49E710
    static AptValue *psMethod_getTime; // 0x49E714
    static AptValue *psMethod_getTimezoneOffset; // 0x49E718
    static AptValue *psMethod_getUTCDate; // 0x49E71C
    static AptValue *psMethod_getUTCDay; // 0x49E720
    static AptValue *psMethod_getUTCFullYear; // 0x49E724
    static AptValue *psMethod_getUTCHours; // 0x49E728
    static AptValue *psMethod_getUTCMilliseconds; // 0x49E72C
    static AptValue *psMethod_getUTCMinutes; // 0x49E730
    static AptValue *psMethod_getUTCMonth; // 0x49E734
    static AptValue *psMethod_getUTCSeconds; // 0x49E738
    static AptValue *psMethod_getYear; // 0x49E73C
    static AptValue *psMethod_setDate; // 0x49E740
    static AptValue *psMethod_setFullYear; // 0x49E744
    static AptValue *psMethod_setHours; // 0x49E748
    static AptValue *psMethod_setMilliseconds; // 0x49E74C
    static AptValue *psMethod_setMinutes; // 0x49E750
    static AptValue *psMethod_setMonth; // 0x49E754
    static AptValue *psMethod_setSeconds; // 0x49E758
    static AptValue *psMethod_setTime; // 0x49E75C
    static AptValue *psMethod_setUTCDate; // 0x49E760
    static AptValue *psMethod_setUTCFullYear; // 0x49E764
    static AptValue *psMethod_setUTCHours; // 0x49E768
    static AptValue *psMethod_setUTCMilliseconds; // 0x49E76C
    static AptValue *psMethod_setUTCMinutes; // 0x49E770
    static AptValue *psMethod_setUTCMonth; // 0x49E774
    static AptValue *psMethod_setUTCSeconds; // 0x49E778
    static AptValue *psMethod_setYear; // 0x49E77C
    static AptValue *psMethod_toString; // 0x49E780
    static AptValue *psMethod_UTC; // 0x49E784
};

inline AptDate *AptValue::c_date() const { return (AptDate *)this; }

#endif
