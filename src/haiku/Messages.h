#ifndef MESSAGES_H
#define MESSAGES_H

#include <SupportDefs.h>

enum {
	kMsgShowForm		= 'shfm',	// "form": the Palm form ID the game went to
	kMsgUpdate			= 'updt',	// game state changed: redraw
	kMsgNewGame			= 'nwgm',
	kMsgSnapshot		= 'snap',
	kMsgSwitchGame		= 'swgm',
	kMsgRetire			= 'rtre',
	kMsgHighScores		= 'hisc',
	kMsgClearHighScores	= 'clhs',
	kMsgSettings		= 'sets',
	kMsgShowTab			= 'stab',	// "tab"
	kMsgHelp			= 'help',	// "string": a help text ID
	kMsgSelectSystem	= 'slsy',	// "system"
	kMsgWarp			= 'warp',
	kMsgTrackSystem		= 'trck',
	kMsgEncounterButton	= 'encb',	// "id": an Encounter*Button
	kMsgAutoRound		= 'auto',
	kMsgAnimate			= 'anim',
	kMsgPanelButton		= 'pnlb',	// "id", for the panels' own buttons
	// To the encounter window, posted so neither window waits for the other
	kMsgStartEncounter	= 'sten',
	kMsgEndEncounter	= 'enen'
};

#endif
