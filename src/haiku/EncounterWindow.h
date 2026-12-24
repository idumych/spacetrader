// The Encounter screen: the scene, what happens, and the buttons the game
// offers for this kind of encounter
#ifndef ENCOUNTER_WINDOW_H
#define ENCOUNTER_WINDOW_H

#include <Window.h>

#include "Hooks.h"

class BGroupLayout;
class BMessageRunner;
class BTextView;
class EncounterView;

class EncounterWindow : public BWindow, public OverWindow, public GameWindow {
public:
						EncounterWindow(BWindow* parent);
	virtual				~EncounterWindow();

	// A new encounter started: show it from the beginning
			void		StartEncounter();

	virtual	void		UpdateFromGame();
	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			void		_Act(int buttonId);
			void		_ShowText();
			void		_ShowButtons();

			EncounterView*	fScene;
			BTextView*	fText;
			BGroupLayout*	fButtons;
			BMessageRunner*	fAutoRound;
			bool		fActing;	// in the middle of a round
};

#endif
