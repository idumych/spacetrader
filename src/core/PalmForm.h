// A Palm form opened with FrmInitForm, as a dialog the front end shows in
// ui_do_dialog(): the resource's objects, with the texts, values and
// visibility the game code set before FrmDoDialog.
#ifndef PALM_FORM_H
#define PALM_FORM_H

#include "palm/PalmOS.h"
#include "Resources.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_FORM_OBJECTS 80

struct FormType {
	const FormResource* resource;
	const char* title;					// NULL: the resource's
	char* text[MAX_FORM_OBJECTS];		// NULL: the resource's text
	Boolean hidden[MAX_FORM_OBJECTS];
	int value[MAX_FORM_OBJECTS];		// check box state, list selection
	int focus;							// ID of the field with the focus, or 0
};

// The object's text as the dialog should show it
const char* FormObjectText(FormPtr form, int index);
// The front end stores what the player typed into a field
void FormSetObjectText(FormPtr form, int index, const char* text);

// The form of the current screen (FrmGotoForm), for the original code that
// shows and hides its buttons; NULL before the first FrmGotoForm
FormPtr ScreenForm(void);
// Makes `form` the active form for a while, so the original's drawing code
// can fill in a screen that isn't the current one; returns the one it
// replaces, to be put back the same way
FormPtr SwapScreenForm(FormPtr form);
// Counts FrmGotoForm calls, so the front end can tell that the game moved on
extern int gFormGeneration;

// Text the original drew on the current screen with DrawChars, in drawing
// order; EraseRectangle removes what it covers. Cleared by FrmGotoForm and
// ClearScreenText.
typedef struct {
	int x, y;		// in the 160x160 Palm screen
	Boolean bold;
	char text[80];
} ScreenTextItem;

#define MAX_SCREEN_TEXT 48
extern ScreenTextItem gScreenText[MAX_SCREEN_TEXT];
extern int gScreenTextCount;
void ClearScreenText(void);

// FrmDoDialog: show the form modally; returns the ID of the button pressed
int ui_do_dialog(FormPtr form);

#ifdef __cplusplus
}
#endif

#endif
