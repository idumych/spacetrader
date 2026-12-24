// What the main window shows when no game is running: the original's title
// screen, which started a new game when tapped
#ifndef WELCOME_VIEW_H
#define WELCOME_VIEW_H

#include <View.h>

class BButton;

class WelcomeView : public BView {
public:
						WelcomeView();

	virtual	void		AttachedToWindow();
	virtual	void		Draw(BRect updateRect);

private:
			BButton*	fNewGame;
};

#endif
