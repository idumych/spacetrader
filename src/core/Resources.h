// Text resources of the Palm original (alerts, strings, string lists),
// generated into Resources.c by tools/extract-resources.py.
#ifndef RESOURCES_H
#define RESOURCES_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Palm alert types
enum { kAlertInformation = 0, kAlertConfirmation = 1, kAlertWarning = 2, kAlertError = 3 };

typedef struct {
	int id;
	int type;
	int helpId;		// a kStrings id, or 0
	int buttonCount;
	int defaultButton;
	const char* title;
	const char* message;	// ^1, ^2 and ^3 are replaced by FrmCustomAlert's arguments
	const char* buttons[3];
} AlertResource;

typedef struct {
	int id;
	const char* text;
} StringResource;

typedef struct {
	int id;
	int count;
	const char* const* items;
} StringListResource;

enum { kObjButton, kObjLabel, kObjCheckbox, kObjField, kObjPopTrigger, kObjList };

typedef struct {
	int kind;
	int id;
	int x, y, width, height;	// in the 160x160 Palm screen
	int maxChars;				// fields
	const char* text;			// label, button or check box text
	int usable;					// shown when the form opens
} FormObject;

typedef struct {
	int id;
	const char* title;
	int x, y, width, height;
	int helpId;
	int defaultButton;
	int objectCount;
	const FormObject* objects;
} FormResource;

extern const AlertResource kAlerts[];
extern const int kAlertCount;
extern const StringResource kStrings[];
extern const int kStringCount;
extern const StringListResource kStringLists[];
extern const int kStringListCount;
extern const FormResource kForms[];
extern const int kFormCount;

const AlertResource* FindAlert(int id);
const char* FindString(int id);
const StringListResource* FindStringList(int id);
const FormResource* FindForm(int id);

#ifdef __cplusplus
}
#endif

#endif
