// Screens that open over the main window, one per Palm form the game goes
// to. Each runs its game actions holding gCoreLock.
#ifndef SCREENS_H
#define SCREENS_H

class BWindow;

void ShowNewCommander(BWindow* parent);			// NewCommanderForm
void ShowSpecialEvent(BWindow* parent);			// SpecialEventForm
void ShowPlunder(BWindow* parent);				// PlunderForm
void ShowGameOver(BWindow* parent, int formId);	// DestroyedForm, RetireForm, UtopiaForm
void ShowSettings(BWindow* parent);				// the original's Options and Options 2
void ShowNewspaper(BWindow* parent);			// NewspaperForm

#endif
