// The string value's inline functions come before EAStringC's inline bodies and after AptValue's.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptDate.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"
#include "AptNativeFunction.h"

#define APTDATE_CPP APT_SOURCE_DIR "AptDate.cpp"

extern "C" int abs(int value);
extern "C" int sprintf(char *text, const char *format, ...);
extern "C" float floorf(float x); // 0x35D708

int AptDate::dateIsYearLeap(int year)
{
    int leap = 0;
    if (year % 4 == 0) {
        if (year % 100)
            leap = 1;
        else
            leap = year % 400 == 0;
    }
    return leap;
}

#ifdef NON_MATCHING
// 95 of 149 words differ (the same length). What is left: the game keeps the year in $s0 and
// the day in $s1, ours has them swapped, and the offset is worked out through one more move.
// Tried: an index or a pointer into the table, if/else and ?: for the offset, the sum in one or
// several statements, new locals for the leap days and the offset.
// Conway's doomsday rule: from the century's anchor day and a date in each month that always
// falls on it. The month is from 0. -1 if the date makes no sense.
int AptDate::getDayOfWeek(int year, int month, int day)
{
    int centuryDays[4] = {3, 2, 0, 5};
    int anchor = -1;
    int doomsday = month + 1;
    int century = year / 100;
    int *day0;
    if (century < 19)
        day0 = &centuryDays[4 - abs(century - 19) % 4];
    else
        day0 = &centuryDays[abs(century - 19) % 4];
    anchor = *day0;
    century = year - year % 100;
    if (month == 1)
        doomsday = dateIsYearLeap(year) ? 29 : 28;
    else if (month % 2 == 0) {
        if (month == 8)
            doomsday = 5;
        else if (month == 4)
            doomsday = 9;
        else if (month == 6)
            doomsday = 11;
        else if (month == 10)
            doomsday = 7;
        else if (month == 2)
            doomsday = 7;
        else if (month == 0)
            doomsday = dateIsYearLeap(year) ? 32 : 31;
    }
    if (anchor < 0 || doomsday < 0)
        return -1;
    int offset = (day < doomsday ? doomsday + 7 - (doomsday - day) % 7 : day) - doomsday;
    offset %= 7;
    year -= century;
    int leaps = (int)floorf(year * 0.25f);
    year = anchor + year + leaps;
    return (offset + year % 7) % 7;
}
#endif

int AptDate::dateGetNumDaysInMonth(int month, int year)
{
    int days = 31;
    switch (month) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 7:
    case 9:
    case 11:
        days = 31;
        break;
    case 1:
        days = dateIsYearLeap(year) ? 29 : 28;
        break;
    case 3:
    case 5:
    case 8:
    case 10:
        days = 30;
        break;
    }
    return days;
}

void AptDate::setDates(AptSysClock *from, AptSysClock *to, int offset)
{
    to->mYear = from->mYear;
    to->mMonth = from->mMonth;
    to->mDay = from->mDay;
    to->mHours = from->mHours - offset;
    if (from->mHours - offset > 23) {
        to->mHours = to->mHours % 24;
        if (dateGetNumDaysInMonth(to->mMonth, to->mYear) < ++to->mDay) {
            to->mDay = 1;
            to->mMonth++;
            if (to->mMonth > 11) {
                to->mMonth = 0;
                to->mYear++;
            }
        }
    } else if (from->mHours - offset < 0) {
        to->mHours = 24 - offset;
        to->mDay--;
        if (to->mDay < 1) {
            to->mMonth--;
            if (to->mMonth < 0) {
                to->mMonth = 11;
                to->mYear--;
            }
            to->mDay = dateGetNumDaysInMonth(to->mMonth, to->mYear);
        }
    }
    to->mMinutes = from->mMinutes;
    to->mSeconds = from->mSeconds;
    to->mMilliseconds = from->mMilliseconds;
}

AptValue *AptDate::sMethod_getDate(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mDay);
}

AptValue *AptDate::sMethod_getDay(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->getDayOfWeek(self->c_date()->mLocal.mYear, self->c_date()->mLocal.mMonth,
                                                           self->c_date()->mLocal.mDay));
}

AptValue *AptDate::sMethod_getFullYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mYear);
}

AptValue *AptDate::sMethod_getHours(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mHours);
}

AptValue *AptDate::sMethod_getMilliseconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMilliseconds);
}

AptValue *AptDate::sMethod_getMinutes(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMinutes);
}

AptValue *AptDate::sMethod_getMonth(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMonth);
}

AptValue *AptDate::sMethod_getSeconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mSeconds);
}

// Neither build knows the time in milliseconds.
AptValue *AptDate::sMethod_getTime(AptValue *self, int count)
{
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_getTimezoneOffset(AptValue *self, int count)
{
    return AptInteger::Create(abs(self->c_date()->mTimezoneOffset) * 60);
}

AptValue *AptDate::sMethod_getUTCDate(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mDay);
}

AptValue *AptDate::sMethod_getUTCDay(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->getDayOfWeek(self->c_date()->mUTC.mYear, self->c_date()->mUTC.mMonth,
                                                           self->c_date()->mUTC.mDay));
}

AptValue *AptDate::sMethod_getUTCFullYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mYear);
}

AptValue *AptDate::sMethod_getUTCHours(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mHours);
}

AptValue *AptDate::sMethod_getUTCMilliseconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMilliseconds);
}

AptValue *AptDate::sMethod_getUTCMinutes(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMinutes);
}

AptValue *AptDate::sMethod_getUTCMonth(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMonth);
}

AptValue *AptDate::sMethod_getUTCSeconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mSeconds);
}

AptValue *AptDate::sMethod_getYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mYear - 1900);
}

AptValue *AptDate::sMethod_setDate(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mDay = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setFullYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count > 1)
        self->c_date()->mLocal.mMonth = gAptActionInterpreter.stackAt(1)->toInteger();
    if (count > 2)
        self->c_date()->mLocal.mDay = gAptActionInterpreter.stackAt(2)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setHours(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mHours = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMilliseconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMilliseconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMinutes(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMinutes = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMonth(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMonth = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setSeconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mSeconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setTime(AptValue *self, int count)
{
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCDate(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mDay = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCFullYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count > 1)
        self->c_date()->mUTC.mMonth = gAptActionInterpreter.stackAt(1)->toInteger();
    if (count > 2)
        self->c_date()->mUTC.mDay = gAptActionInterpreter.stackAt(2)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCHours(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mHours = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMilliseconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMilliseconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMinutes(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMinutes = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMonth(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMonth = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCSeconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mSeconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_toString(AptValue *self, int count)
{
    AptString *string = AptString::Create();
    EAStringC text;
    self->c_date()->toString(text);
    string->cpy(text.GetBuffer());
    return string;
}

AptValue *AptDate::sMethod_UTC(AptValue *self, int count)
{
    return gpUndefinedValue;
}

inline unsigned int DateMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *DateMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 18 && length >= 3) {
        int key = hash(text, length);
        if (key <= 57 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                const char *name = sNames[index].mName;
                if (*text == *name && !strcmp(text + 1, name + 1))
                    return &sNames[index];
            } else if (index < -37) {
                // Several names share this hash: sLookup has where they start and how many.
                int offset = -1 - 37 - index;
                const AptMemberName *entry = &sNames[37 + sLookup[offset]];
                const AptMemberName *end = entry + -sLookup[offset + 1];
                while (entry < end) {
                    const char *name = entry->mName;
                    if (*text == *name && !strcmp(text + 1, name + 1))
                        return entry;
                    entry++;
                }
            }
        }
    }
    return 0;
}

AptValue *AptDate::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? DateMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1:
            APT_NATIVE_METHOD(getDate, APTDATE_CPP, 0x29d)
        case 2:
            APT_NATIVE_METHOD(getDay, APTDATE_CPP, 0x2a1)
        case 3:
            APT_NATIVE_METHOD(getFullYear, APTDATE_CPP, 0x2a5)
        case 4:
            APT_NATIVE_METHOD(getHours, APTDATE_CPP, 0x2a9)
        case 5:
            APT_NATIVE_METHOD(getMilliseconds, APTDATE_CPP, 0x2ad)
        case 6:
            APT_NATIVE_METHOD(getMinutes, APTDATE_CPP, 0x2b1)
        case 7:
            APT_NATIVE_METHOD(getMonth, APTDATE_CPP, 0x2b5)
        case 8:
            APT_NATIVE_METHOD(getSeconds, APTDATE_CPP, 0x2b9)
        case 9:
            APT_NATIVE_METHOD(getTime, APTDATE_CPP, 0x2bd)
        case 10:
            APT_NATIVE_METHOD(getTimezoneOffset, APTDATE_CPP, 0x2c1)
        case 11:
            APT_NATIVE_METHOD(getUTCDate, APTDATE_CPP, 0x2c5)
        case 12:
            APT_NATIVE_METHOD(getUTCDay, APTDATE_CPP, 0x2c9)
        case 13:
            APT_NATIVE_METHOD(getUTCFullYear, APTDATE_CPP, 0x2cd)
        case 14:
            APT_NATIVE_METHOD(getUTCHours, APTDATE_CPP, 0x2d1)
        case 15:
            APT_NATIVE_METHOD(getUTCMilliseconds, APTDATE_CPP, 0x2d5)
        case 16:
            APT_NATIVE_METHOD(getUTCMinutes, APTDATE_CPP, 0x2d9)
        case 17:
            APT_NATIVE_METHOD(getUTCMonth, APTDATE_CPP, 0x2dd)
        case 18:
            APT_NATIVE_METHOD(getUTCSeconds, APTDATE_CPP, 0x2e1)
        case 19:
            APT_NATIVE_METHOD(getYear, APTDATE_CPP, 0x2e5)
        case 20:
            APT_NATIVE_METHOD(setDate, APTDATE_CPP, 0x2e9)
        case 21:
            APT_NATIVE_METHOD(setFullYear, APTDATE_CPP, 0x2ed)
        case 22:
            APT_NATIVE_METHOD(setHours, APTDATE_CPP, 0x2f1)
        case 23:
            APT_NATIVE_METHOD(setMilliseconds, APTDATE_CPP, 0x2f5)
        case 24:
            APT_NATIVE_METHOD(setMinutes, APTDATE_CPP, 0x2f9)
        case 25:
            APT_NATIVE_METHOD(setMonth, APTDATE_CPP, 0x2fd)
        case 26:
            APT_NATIVE_METHOD(setSeconds, APTDATE_CPP, 0x301)
        case 27:
            APT_NATIVE_METHOD(setTime, APTDATE_CPP, 0x305)
        case 28:
            APT_NATIVE_METHOD(setUTCDate, APTDATE_CPP, 0x309)
        case 29:
            APT_NATIVE_METHOD(setUTCFullYear, APTDATE_CPP, 0x30d)
        case 30:
            APT_NATIVE_METHOD(setUTCHours, APTDATE_CPP, 0x311)
        case 31:
            APT_NATIVE_METHOD(setUTCMilliseconds, APTDATE_CPP, 0x315)
        case 32:
            APT_NATIVE_METHOD(setUTCMinutes, APTDATE_CPP, 0x319)
        case 33:
            APT_NATIVE_METHOD(setUTCMonth, APTDATE_CPP, 0x31d)
        case 34:
            APT_NATIVE_METHOD(setUTCSeconds, APTDATE_CPP, 0x321)
        case 35:
            APT_NATIVE_METHOD(setYear, APTDATE_CPP, 0x325)
        case 36:
            APT_NATIVE_METHOD(toString, APTDATE_CPP, 0x329)
        case 37:
            APT_NATIVE_METHOD(UTC, APTDATE_CPP, 0x32d)
        }
    }
    return 0;
}

void AptDate::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(getDate, APTDATE_CPP, 0x378)
    APT_RELEASE_NATIVE_METHOD(getDay, APTDATE_CPP, 0x379)
    APT_RELEASE_NATIVE_METHOD(getFullYear, APTDATE_CPP, 0x37a)
    APT_RELEASE_NATIVE_METHOD(getHours, APTDATE_CPP, 0x37b)
    APT_RELEASE_NATIVE_METHOD(getMilliseconds, APTDATE_CPP, 0x37c)
    APT_RELEASE_NATIVE_METHOD(getMinutes, APTDATE_CPP, 0x37d)
    APT_RELEASE_NATIVE_METHOD(getMonth, APTDATE_CPP, 0x37e)
    APT_RELEASE_NATIVE_METHOD(getSeconds, APTDATE_CPP, 0x37f)
    APT_RELEASE_NATIVE_METHOD(getTime, APTDATE_CPP, 0x380)
    APT_RELEASE_NATIVE_METHOD(getTimezoneOffset, APTDATE_CPP, 0x381)
    APT_RELEASE_NATIVE_METHOD(getUTCDate, APTDATE_CPP, 0x382)
    APT_RELEASE_NATIVE_METHOD(getUTCDay, APTDATE_CPP, 0x383)
    APT_RELEASE_NATIVE_METHOD(getUTCFullYear, APTDATE_CPP, 0x384)
    APT_RELEASE_NATIVE_METHOD(getUTCHours, APTDATE_CPP, 0x385)
    APT_RELEASE_NATIVE_METHOD(getUTCMilliseconds, APTDATE_CPP, 0x386)
    APT_RELEASE_NATIVE_METHOD(getUTCMinutes, APTDATE_CPP, 0x387)
    APT_RELEASE_NATIVE_METHOD(getUTCMonth, APTDATE_CPP, 0x388)
    APT_RELEASE_NATIVE_METHOD(getUTCSeconds, APTDATE_CPP, 0x389)
    APT_RELEASE_NATIVE_METHOD(getYear, APTDATE_CPP, 0x38a)
    APT_RELEASE_NATIVE_METHOD(setDate, APTDATE_CPP, 0x38b)
    APT_RELEASE_NATIVE_METHOD(setFullYear, APTDATE_CPP, 0x38c)
    APT_RELEASE_NATIVE_METHOD(setHours, APTDATE_CPP, 0x38d)
    APT_RELEASE_NATIVE_METHOD(setMilliseconds, APTDATE_CPP, 0x38e)
    APT_RELEASE_NATIVE_METHOD(setMinutes, APTDATE_CPP, 0x38f)
    APT_RELEASE_NATIVE_METHOD(setMonth, APTDATE_CPP, 0x390)
    APT_RELEASE_NATIVE_METHOD(setSeconds, APTDATE_CPP, 0x391)
    APT_RELEASE_NATIVE_METHOD(setTime, APTDATE_CPP, 0x392)
    APT_RELEASE_NATIVE_METHOD(setUTCDate, APTDATE_CPP, 0x393)
    APT_RELEASE_NATIVE_METHOD(setUTCFullYear, APTDATE_CPP, 0x394)
    APT_RELEASE_NATIVE_METHOD(setUTCHours, APTDATE_CPP, 0x395)
    APT_RELEASE_NATIVE_METHOD(setUTCMilliseconds, APTDATE_CPP, 0x396)
    APT_RELEASE_NATIVE_METHOD(setUTCMinutes, APTDATE_CPP, 0x397)
    APT_RELEASE_NATIVE_METHOD(setUTCMonth, APTDATE_CPP, 0x398)
    APT_RELEASE_NATIVE_METHOD(setUTCSeconds, APTDATE_CPP, 0x399)
    APT_RELEASE_NATIVE_METHOD(setYear, APTDATE_CPP, 0x39a)
    APT_RELEASE_NATIVE_METHOD(toString, APTDATE_CPP, 0x39b)
    APT_RELEASE_NATIVE_METHOD(UTC, APTDATE_CPP, 0x39c)
}

// "Thu Jan 1 00:00:00 GMT+000 1970", from the local clock.
void AptDate::toString(EAStringC &string)
{
    char days[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    char months[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char text[16];
    string = EAStringC(days[getDayOfWeek(mLocal.mYear, mLocal.mMonth, mLocal.mDay)]);
    string += " ";
    string += months[mLocal.mMonth];
    string += " ";
    sprintf(text, "%d", mLocal.mDay);
    string += text;
    string += " ";
    sprintf(text, "%02d", mLocal.mHours);
    string += text;
    string += ":";
    sprintf(text, "%02d", mLocal.mMinutes);
    string += text;
    string += ":";
    sprintf(text, "%02d", mLocal.mSeconds);
    string += text;
    string += " GMT";
    string += mTimezoneOffset < 0 ? "-" : "+";
    sprintf(text, "%02d", abs(mTimezoneOffset));
    string += text;
    string += "00 ";
    sprintf(text, "%d", mLocal.mYear);
    string += text;
}

AptDate::~AptDate()
{
}
