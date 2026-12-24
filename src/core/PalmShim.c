// The Palm OS calls the game code makes, on the C library and UiHooks.h
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>

#include "palm/PalmOS.h"
#include "Resources.h"
#include "UiHooks.h"
#include "PalmForm.h"

const AlertResource* FindAlert(int id)
{
	int i;
	for (i = 0; i < kAlertCount; i++)
		if (kAlerts[i].id == id)
			return &kAlerts[i];
	return NULL;
}

const char* FindString(int id)
{
	int i;
	for (i = 0; i < kStringCount; i++)
		if (kStrings[i].id == id)
			return kStrings[i].text;
	return "";
}

const StringListResource* FindStringList(int id)
{
	int i;
	for (i = 0; i < kStringListCount; i++)
		if (kStringLists[i].id == id)
			return &kStringLists[i];
	return NULL;
}

UInt16 FrmAlert(UInt16 alertId)
{
	return ui_alert(alertId, NULL, NULL, NULL);
}

UInt16 FrmCustomAlert(UInt16 alertId, const Char* s1, const Char* s2, const Char* s3)
{
	return ui_alert(alertId, s1, s2, s3);
}

static FormPtr sScreenForm;
int gFormGeneration;

FormPtr ScreenForm(void)
{
	return sScreenForm;
}

FormPtr FrmGetActiveForm(void)
{
	return sScreenForm;
}

FormPtr SwapScreenForm(FormPtr form)
{
	FormPtr previous = sScreenForm;
	sScreenForm = form;
	return previous;
}

void FrmDrawForm(FormPtr form)
{
}

void FrmGotoForm(UInt16 formId)
{
	if (sScreenForm != NULL)
		FrmDeleteForm(sScreenForm);
	sScreenForm = FrmInitForm(formId);
	gFormGeneration++;
	ClearScreenText();
	ui_goto_form(formId);
}

void FrmHelp(UInt16 stringId)
{
	ui_help(stringId);
}

Char* SysStringByIndex(UInt16 listId, UInt16 index, Char* str, UInt16 maxLen)
{
	const StringListResource* list = FindStringList(listId);
	const char* s = list != NULL && index < list->count ? list->items[index] : "";
	strncpy(str, s, maxLen - 1);
	str[maxLen - 1] = '\0';
	return str;
}

void SysCopyStringResource(Char* str, Int16 stringId)
{
	strcpy(str, FindString(stringId));
}

Char* StrCopy(Char* dst, const Char* src) { return strcpy(dst, src); }
Char* StrNCopy(Char* dst, const Char* src, Int16 n) { return strncpy(dst, src, n); }
Char* StrCat(Char* dst, const Char* src) { return strcat(dst, src); }
UInt16 StrLen(const Char* s) { return strlen(s); }
Int16 StrCompare(const Char* a, const Char* b) { return strcmp(a, b); }
Int16 StrNCompare(const Char* a, const Char* b, Int32 n) { return strncmp(a, b, n); }
Int16 StrCaselessCompare(const Char* a, const Char* b) { return strcasecmp(a, b); }
Int32 StrAToI(const Char* s) { return atol(s); }

Char* StrIToA(Char* s, Int32 i)
{
	sprintf(s, "%ld", (long)i);
	return s;
}

Char* StrToLower(Char* dst, const Char* src)
{
	Char* d = dst;
	while ((*d++ = tolower((unsigned char)*src++)) != '\0')
		;
	return dst;
}

Int16 StrPrintF(Char* s, const Char* format, ...)
{
	va_list args;
	int n;
	va_start(args, format);
	n = vsprintf(s, format, args);
	va_end(args);
	return n;
}

void MemMove(void* dst, const void* src, Int32 n) { memmove(dst, src, n); }
void MemSet(void* dst, Int32 n, UInt8 value) { memset(dst, value, n); }

UInt32 TimGetSeconds(void) { return (UInt32)time(NULL); }

// Palm's SysRandom: 0..0x7fff, reseeded when seed isn't 0
static UInt32 sRandomState = 1;

Int16 SysRandom(Int32 seed)
{
	if (seed != 0)
		sRandomState = (UInt32)seed;
	sRandomState = sRandomState * 1103515245u + 12345u;
	return (sRandomState >> 16) & 0x7fff;
}

// Dialog forms (PalmForm.h)

#define MAX_LIVE_FORMS 4
static FormPtr sLiveForms[MAX_LIVE_FORMS];

const FormResource* FindForm(int id)
{
	int i;
	for (i = 0; i < kFormCount; i++)
		if (kForms[i].id == id)
			return &kForms[i];
	return NULL;
}

FormPtr FrmInitForm(UInt16 formId)
{
	int i;
	FormPtr form = calloc(1, sizeof(struct FormType));
	form->resource = FindForm(formId);
	for (i = 0; i < form->resource->objectCount && i < MAX_FORM_OBJECTS; i++)
		form->hidden[i] = !form->resource->objects[i].usable;
	for (i = 0; i < MAX_LIVE_FORMS; i++)
		if (sLiveForms[i] == NULL) {
			sLiveForms[i] = form;
			break;
		}
	return form;
}

void FrmDeleteForm(FormPtr form)
{
	int i;
	for (i = 0; i < MAX_FORM_OBJECTS; i++)
		free(form->text[i]);
	for (i = 0; i < MAX_LIVE_FORMS; i++)
		if (sLiveForms[i] == form)
			sLiveForms[i] = NULL;
	free((void*)form->title);
	free(form);
}

UInt16 FrmDoDialog(FormPtr form)
{
	return ui_do_dialog(form);
}

UInt16 FrmGetObjectIndex(FormPtr form, UInt16 id)
{
	int i;
	for (i = 0; i < form->resource->objectCount; i++)
		if (form->resource->objects[i].id == id)
			return i;
	return 0xffff;
}

void FrmShowObject(FormPtr form, UInt16 index)
{
	if (index < MAX_FORM_OBJECTS)
		form->hidden[index] = false;
}

void FrmHideObject(FormPtr form, UInt16 index)
{
	if (index < MAX_FORM_OBJECTS)
		form->hidden[index] = true;
}

const char* FormObjectText(FormPtr form, int index)
{
	return form->text[index] != NULL ? form->text[index] : form->resource->objects[index].text;
}

void FormSetObjectText(FormPtr form, int index, const char* text)
{
	if (index >= MAX_FORM_OBJECTS)
		return;
	free(form->text[index]);
	form->text[index] = strdup(text);
}

void setLabelText(FormPtr form, int id, CharPtr s)
{
	FormSetObjectText(form, FrmGetObjectIndex(form, id), s);
}

void SetControlLabel(FormPtr form, int id, Char* label)
{
	FormSetObjectText(form, FrmGetObjectIndex(form, id), label);
}

void FrmSetTitle(FormPtr form, Char* title)
{
	free((void*)form->title);
	form->title = strdup(title);
}

// The original sets the title of an open dialog by its form ID
void setFormTitle(int formId, CharPtr s)
{
	int i;
	for (i = 0; i < MAX_LIVE_FORMS; i++)
		if (sLiveForms[i] != NULL && sLiveForms[i]->resource->id == formId)
			FrmSetTitle(sLiveForms[i], s);
}

Handle SetField(FormPtr form, int id, char* value, int size, Boolean focus)
{
	FormSetObjectText(form, FrmGetObjectIndex(form, id), value);
	if (focus)
		form->focus = id;
	return (Handle)form;
}

void GetField(FormPtr form, int id, char* value, Handle handle)
{
	strcpy(value, FormObjectText(form, FrmGetObjectIndex(form, id)));
}

void SetCheckBox(FormPtr form, int id, Boolean value)
{
	UInt16 index = FrmGetObjectIndex(form, id);
	if (index < MAX_FORM_OBJECTS)
		form->value[index] = value;
}

Boolean GetCheckBox(FormPtr form, int id)
{
	UInt16 index = FrmGetObjectIndex(form, id);
	return index < MAX_FORM_OBJECTS ? form->value[index] : false;
}

void SetTriggerList(FormPtr form, int id, int selection)
{
	SetCheckBox(form, id, selection);
}

int GetTriggerList(FormPtr form, int id)
{
	return GetCheckBox(form, id);
}

// Dialogs with their own event handler (DumpCargoForm) are native dialogs
// in the front end, chosen by form ID in ui_do_dialog
void FrmSetEventHandler(FormPtr form, void* handler)
{
}

// Text drawn on the screen (PalmForm.h)

ScreenTextItem gScreenText[MAX_SCREEN_TEXT];
int gScreenTextCount;
static Boolean sBold;

void ClearScreenText(void)
{
	gScreenTextCount = 0;
}

void FntSetFont(FontID font)
{
	sBold = font == boldFont;
}

void DrawChars(char* text, int x, int y)
{
	ScreenTextItem* item;
	if (gScreenTextCount == MAX_SCREEN_TEXT)
		return;
	item = &gScreenText[gScreenTextCount++];
	item->x = x;
	item->y = y;
	item->bold = sBold;
	strncpy(item->text, text, sizeof(item->text) - 1);
	item->text[sizeof(item->text) - 1] = '\0';
}

void DrawCharsCentered(char* text, int y, Boolean useBold)
{
	Boolean bold = sBold;
	sBold = useBold;
	DrawChars(text, -1, y);
	sBold = bold;
}

void EraseRectangle(int x, int y, int width, int height)
{
	int i, n = 0;
	for (i = 0; i < gScreenTextCount; i++) {
		ScreenTextItem* item = &gScreenText[i];
		if (item->x >= x && item->x < x + width && item->y >= y && item->y < y + height)
			continue;
		gScreenText[n++] = *item;
	}
	gScreenTextCount = n;
}

// The row of B/S/Y/W shortcut buttons at the top of the Palm screens; the
// front end has its own navigation
void RectangularShortcuts(FormPtr form, int first)
{
}
