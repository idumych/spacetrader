#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <Window.h>

#include "Hooks.h"
#include "Panel.h"

class BCardLayout;
class BStringView;
class BTabView;
class ChartView;
class EncounterWindow;
class TargetView;

class MainWindow : public BWindow, public GameWindow {
public:
						MainWindow(BRect frame);

	virtual	void		DispatchMessage(BMessage* message, BHandler* target);
	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();
	virtual	void		UpdateFromGame();

private:
			void		_BuildMenu();
			void		_ShowForm(int formId);
			void		_ShowTab(int tab);
			void		_UpdateStatus();
			void		_MenuCommand(uint32 what);
			BWindow*	_OpenOverWindow() const;

			BCardLayout*	fCards;
			ChartView*	fChart;
			TargetView*	fTarget;
			BTabView*	fTabs;
			Panel*		fPanels[kTabCount];
			BStringView*	fStatus;
			EncounterWindow*	fEncounter;
};


#endif
