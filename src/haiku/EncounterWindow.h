// The Encounter screen, a console: the scene through the canopy, both ships'
// hull and shields, what happens on a teletype, and the keys the game offers
// for this kind of encounter
#ifndef ENCOUNTER_WINDOW_H
#define ENCOUNTER_WINDOW_H

#include <Window.h>

#include "Hooks.h"

class BGroupLayout;
class BMessageRunner;
class EncounterView;
class ShipModule;
class TeletypeView;

class EncounterWindow : public BWindow, public OverWindow, public GameWindow {
public:
						EncounterWindow(BWindow* parent);
	virtual				~EncounterWindow();

	// A new encounter started: show it from the beginning
			void		StartEncounter();

	virtual	void		UpdateFromGame();
	// The hull and shield gauges only, when a shot lands mid-round
			void		UpdateGauges();
	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			void		_Act(int buttonId);
			void		_ShowText();
			void		_ShowButtons();

			EncounterView*	fScene;
			TeletypeView*	fText;
			ShipModule*	fYou;
			ShipModule*	fOpponent;
			BGroupLayout*	fButtons;
			BMessageRunner*	fAutoRound;
			bool		fActing;	// in the middle of a round
};

#endif
