// The front end's side of the core's ui_* hooks (src/core/UiHooks.h)
#ifndef HOOKS_H
#define HOOKS_H

#include <Autolock.h>
#include <Locker.h>
#include <Messenger.h>

// Every call into the game core holds this lock: the main window and the
// encounter window run in threads of their own.
extern BLocker gCoreLock;
typedef BAutolock CoreLocker;

// Where ui_goto_form sends kMsgShowForm
extern BMessenger gMainWindow;
class BWindow;
extern BWindow* gMainWindowPointer;

class EncounterView;
// The encounter view that animates ui_shot, while an encounter is shown
extern EncounterView* gEncounterView;

// A window whose content shows game state and can redraw it at once, so an
// alert never covers a screen that is out of date
class GameWindow {
public:
	virtual			~GameWindow() {}
	virtual	void	UpdateFromGame() = 0;
};

// A screen the game opens over the main window (an encounter, the new
// commander…): while one is open the main window takes no input
class OverWindow {
public:
	virtual			~OverWindow() {}
};

// Puts `window` over `parent`: centred across it, a little below its top,
// and moved up and left as far as needed to stay on the screen
void PlaceOverWindow(BWindow* window, BWindow* parent);

#endif
