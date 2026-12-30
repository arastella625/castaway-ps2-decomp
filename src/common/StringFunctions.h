#ifndef COMMON_STRINGFUNCTIONS_H
#define COMMON_STRINGFUNCTIONS_H

// Wii: Sprintf__FPcPCce and Snprintf__FPcUlPCce, from base/core. The return types are guesses.
int Sprintf(char *buffer, const char *format, ...);
// The game passes one float to Sprintf as a single, in $f12. Our compiler would make a variable
// argument a double first, so the call goes through the type the game's call has.
#define SPRINTF_FLOAT(buffer, format, value) \
    ((int (*)(char *, const char *, float))(int (*)(char *, const char *, ...))Sprintf)(buffer, format, value)
int Printf(const char *format, ...); // 0x3D68C0  formats into a 512-byte buffer
// Wii: Sscanf__FPCcT0e, from base/core. The return type is a guess.
int Sscanf(const char *text, const char *format, ...); // 0x3D6C98
// Wii: Snprintf__FPcUlPCce, from base/core (Ul is 64 bits on the EE). The return type is a guess.
int Snprintf(char *buffer, unsigned int size, const char *format, ...); // 0x3D6A70
// As SPRINTF_FLOAT (CASTargetTSC6::GetVariable).
#define SNPRINTF_FLOAT(buffer, size, format, value) \
    ((int (*)(char *, unsigned int, const char *, float))(int (*)(char *, unsigned int, const char *, ...))Snprintf)( \
        buffer, size, format, value)
// The same with an argument list (common/VarArgs.h).
int Vsnprintf(char *buffer, unsigned int size, const char *format, void *args); // 0x3E0060
int Vsprintf(char *buffer, const char *format, void *args);                     // 0x3E00D8

// The C library's, at 0x47CA6C, 0x47CBB0, 0x47CD78 and 0x47DC18.
extern "C" unsigned int strlen(const char *text);
extern "C" int strncmp(const char *a, const char *b, unsigned int count);
extern "C" char *strncpy(char *to, const char *from, unsigned int count);
// The C library's, at 0x47C808, 0x47CBB0, 0x47C954 and 0x47C538.
extern "C" int strcmp(const char *a, const char *b);
extern "C" int strncmp(const char *a, const char *b, unsigned int count);
extern "C" char *strcpy(char *to, const char *from);
extern "C" char *strcat(char *to, const char *from);
extern "C" int sprintf(char *to, const char *format, ...); // 0x47CF88
extern "C" int memcmp(const void *a, const void *b, unsigned int count); // 0x47C2F0

// The C library's, at 0x47D128.
extern "C" int atoi(const char *text);
extern "C" void *bsearch(const void *key, const void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *)); // 0x47D150
extern "C" void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *)); // 0x47D228
// PS2 kernel: FlushCache(0) writes the data cache back (syscall 0x64).
extern "C" void FlushCache(int operation); // 0x4827E0

// Wii: AtoI__FPCc (base/core).
int AtoI(const char *text); // 0x3E0188
// Wii: AtoF__FPCc.
float AtoF(const char *text); // 0x3E0168
// The C library's, at 0x47DF10: lowers the string in place.
extern "C" char *strlwr(char *text);
// The C library's, at 0x47E0A8.
extern "C" char *strstr(const char *text, const char *find);
// The C library's, at 0x47DE90: case-insensitive compare.
extern "C" int stricmp(const char *a, const char *b);
// The C library's, at 0x47C668 and 0x47E058.
extern "C" char *strchr(const char *text, int c);
extern "C" char *strrchr(const char *text, int c);
// The C library's.
extern "C" int rand();

#endif
