// The part of the Palm OS API that Space Trader's game code uses,
// implemented in PalmShim.c on top of the C library and the ui_* hooks
// that the front end provides (UiHooks.h).
#ifndef PALM_OS_SHIM_H
#define PALM_OS_SHIM_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t Byte;
typedef uint16_t Word;
typedef uint32_t DWord;
typedef uint8_t UInt8;
typedef uint16_t UInt16;
typedef uint32_t UInt32;
typedef int8_t Int8;
typedef int16_t Int16;
typedef int32_t Int32;
typedef unsigned char Boolean;
typedef char Char;
typedef char* CharPtr;
typedef void* Ptr;
typedef void* VoidPtr;
typedef void* MemPtr;
typedef void* Handle;
typedef void* VoidHand;
typedef void* MemHandle;
typedef UInt16 Err;

typedef unsigned int UInt;
typedef int16_t SWord;
typedef UInt32 LocalID;
typedef UInt8 FontID;

// Opaque UI objects: the game code only passes them around
typedef struct FormType* FormPtr;
typedef struct ControlType* ControlPtr;
typedef struct ListType* ListPtr;
typedef struct FieldType* FieldPtr;
typedef struct BitmapType* BitmapPtr;
typedef struct DmOpenType* DmOpenRef;
typedef struct EventType { int eType; } EventType;
typedef EventType* EventPtr;
typedef struct { struct { Int16 x, y; } topLeft, extent; } RectangleType;

#ifndef true
#define true 1
#define false 0
UInt16 FrmAlert(UInt16 alertId);
UInt16 FrmCustomAlert(UInt16 alertId, const Char* s1, const Char* s2, const Char* s3);
void FrmGotoForm(UInt16 formId);
void FrmHelp(UInt16 stringId);
Char* SysStringByIndex(UInt16 listId, UInt16 index, Char* str, UInt16 maxLen);
void SysCopyStringResource(Char* str, Int16 stringId);
Char* StrCopy(Char* dst, const Char* src);
Char* StrNCopy(Char* dst, const Char* src, Int16 n);
Char* StrCat(Char* dst, const Char* src);
UInt16 StrLen(const Char* s);
Int16 StrCompare(const Char* a, const Char* b);
Int16 StrNCompare(const Char* a, const Char* b, Int32 n);
Int16 StrCaselessCompare(const Char* a, const Char* b);
Int32 StrAToI(const Char* s);
Char* StrIToA(Char* s, Int32 i);
Char* StrToLower(Char* dst, const Char* src);
Int16 StrPrintF(Char* s, const Char* format, ...);
void MemMove(void* dst, const void* src, Int32 n);
void MemSet(void* dst, Int32 n, UInt8 value);
UInt32 TimGetSeconds(void);
Int16 SysRandom(Int32 seed);

// Dialog forms: PalmShim.c, shown by the front end (PalmForm.h)
FormPtr FrmInitForm(UInt16 formId);
void FrmDeleteForm(FormPtr form);
UInt16 FrmDoDialog(FormPtr form);
UInt16 FrmGetObjectIndex(FormPtr form, UInt16 id);
void FrmShowObject(FormPtr form, UInt16 index);
void FrmHideObject(FormPtr form, UInt16 index);
void FrmSetTitle(FormPtr form, Char* title);
void FrmSetEventHandler(FormPtr form, void* handler);
FormPtr FrmGetActiveForm(void);
void FrmDrawForm(FormPtr form);

// Fonts, for DrawChars (PalmForm.h)
enum { stdFont = 0, boldFont = 1, largeFont = 2, largeBoldFont = 7 };
void FntSetFont(FontID font);

#endif
#define errNone 0

#endif
