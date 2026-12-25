// The core's ui_* hooks on the BeAPI
#include "Hooks.h"

#include <Alert.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <Screen.h>
#include <ScrollView.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <string>

#include "DumpCargoDialog.h"
#include "EncounterView.h"
#include "FormDialog.h"
#include "Messages.h"
#include "Game.h"

BLocker gCoreLock("game core");
BMessenger gMainWindow;
BWindow* gMainWindowPointer = NULL;
EncounterView* gEncounterView = NULL;


// Bring the window the game is working in up to date before something
// covers it, and tell the main window
static void
UpdateWindows()
{
	BLooper* looper = BLooper::LooperForThread(find_thread(NULL));
	if (GameWindow* gameWindow = dynamic_cast<GameWindow*>(looper)) {
		gameWindow->UpdateFromGame();
		static_cast<BWindow*>(looper)->UpdateIfNeeded();
	}
	gMainWindow.SendMessage(kMsgUpdate);
}


static std::string
Substitute(const char* text, const char* s1, const char* s2, const char* s3)
{
	std::string result;
	for (const char* p = text; *p != '\0'; p++) {
		if (p[0] == '^' && p[1] >= '1' && p[1] <= '3') {
			const char* s = p[1] == '1' ? s1 : (p[1] == '2' ? s2 : s3);
			if (s != NULL)
				result += s;
			p++;
		} else
			result += *p;
	}
	return result;
}


static BPath
SettingsPath(const char* name)
{
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	path.Append("Space Trader");
	create_directory(path.Path(), 0755);
	path.Append(name);
	return path;
}


int
ui_alert(int alertId, const char* s1, const char* s2, const char* s3)
{
	const AlertResource* alert = FindAlert(alertId);
	if (alert == NULL)
		return 0;
	UpdateWindows();

	alert_type type = B_INFO_ALERT;
	if (alert->type == kAlertConfirmation)
		type = B_IDEA_ALERT;
	else if (alert->type == kAlertWarning)
		type = B_WARNING_ALERT;
	else if (alert->type == kAlertError)
		type = B_STOP_ALERT;

	std::string message = Substitute(alert->message, s1, s2, s3);
	if (alertId == GameSavedAlert) {
		// The Palm's file name isn't where this build keeps it
		message = std::string("For debugging purposes, a snapshot of your current game "
			"has been made and is stored in the file ") + SettingsPath("Snapshot").Path() + ".";
	}
	BString buttons[3];
	for (int i = 0; i < alert->buttonCount && i < 3; i++)
		buttons[i] = SentenceCase(alert->buttons[i]);
	BAlert* box = new BAlert(alert->title, message.c_str(), buttons[0].String(),
		alert->buttonCount > 1 ? buttons[1].String() : NULL,
		alert->buttonCount > 2 ? buttons[2].String() : NULL, B_WIDTH_AS_USUAL,
		B_EVEN_SPACING, type);
	if (alert->buttonCount > 1)
		box->SetShortcut(alert->buttonCount - 1, B_ESCAPE);
	StayAboveCaller(box);
	return box->Go();
}


void
ui_goto_form(int formId)
{
	BMessage message(kMsgShowForm);
	message.AddInt32("form", formId);
	gMainWindow.SendMessage(&message);
}


void
ui_help(int stringId)
{
	BWindow* window = new BWindow(BRect(0, 0, 420, 360), "Help", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE);
	BTextView* text = new BTextView("text");
	text->SetText(FindString(stringId));
	text->MakeEditable(false);
	text->SetWordWrap(true);
	text->SetInsets(8, 8, 8, 8);
	BLayoutBuilder::Group<>(window, B_VERTICAL, 0)
		.Add(new BScrollView("scroll", text, 0, false, true, B_NO_BORDER));
	window->CenterOnScreen();
	window->Show();
}


int
ui_do_dialog(FormPtr form)
{
	UpdateWindows();
	// The one dialog with its own event handler in the original
	if (form->resource->id == DumpCargoForm)
		return DoDumpCargoDialog();
	return (new FormDialog(form))->Go();
}


Boolean
ui_read_file(const char* name, void* data, long size)
{
	BFile file(SettingsPath(name).Path(), B_READ_ONLY);
	off_t fileSize;
	if (file.InitCheck() != B_OK || file.GetSize(&fileSize) != B_OK || fileSize != size)
		return false;
	return file.Read(data, size) == size;
}


Boolean
ui_write_file(const char* name, const void* data, long size)
{
	// Write a new file and replace the old one only when it's complete
	BPath path = SettingsPath(name);
	std::string temporary = std::string(path.Path()) + ".new";
	BFile file(temporary.c_str(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK || file.Write(data, size) != size || file.Sync() != B_OK) {
		BEntry(temporary.c_str()).Remove();
		return false;
	}
	return BEntry(temporary.c_str()).Rename(path.Leaf(), true) == B_OK;
}


void
ui_delete_file(const char* name)
{
	BEntry(SettingsPath(name).Path()).Remove();
}


void
ui_shot(Boolean commanderFires, int outcome, long shieldDamage, long hullDamage)
{
	if (gEncounterView != NULL)
		gEncounterView->PlayShot(commanderFires, outcome, shieldDamage, hullDamage);
}


void
PlaceOverWindow(BWindow* window, BWindow* parent)
{
	BRect frame = parent->Frame();
	BRect bounds = window->Bounds();
	float left = frame.left + (frame.Width() - bounds.Width()) / 2;
	float top = frame.top + 60;
	// The window's border and tab (about the same as the parent's) stay on
	// the screen too
	BRect screen = BScreen(parent).Frame();
	float border = frame.left - parent->DecoratorFrame().left;
	float tab = frame.top - parent->DecoratorFrame().top;
	left = std::max(screen.left + border, std::min(left, screen.right - border - bounds.Width()));
	top = std::max(screen.top + tab, std::min(top, screen.bottom - border - bounds.Height()));
	window->MoveTo(left, top);
}
