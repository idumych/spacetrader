// What the main window shows when no game is running: the original's title
// screen, which started a new game when tapped, as the console's viewport
#ifndef WELCOME_VIEW_H
#define WELCOME_VIEW_H

#include "Skin.h"

class BButton;

class WelcomeView : public Skin::ConsoleView {
public:
						WelcomeView();

	virtual	void		AttachedToWindow();

private:
			BButton*	fNewGame;
};

#endif
