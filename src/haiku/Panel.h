// A tab of the main window, an enamel module. Panels read the game's globals when asked to
// update, and call into the game holding gCoreLock.
#ifndef PANEL_H
#define PANEL_H

#include "Skin.h"

class Panel : public Skin::ModuleView {
public:
						Panel(const char* name)
							: Skin::ModuleView(name, true) {}

	// Show the game's current state
	virtual	void		UpdateFromGame() = 0;
	// The help text for this tab (a kStrings ID)
	virtual	int			HelpString() const = 0;
	// Show the sub-screen a Palm form ID stands for (BuyShipForm on the
	// Shipyard tab, say)
	virtual	void		ShowSubScreen(int formId) {}
};

// The tabs, in order (MainWindow.cpp)
enum {
	kTabSystem,
	kTabMarket,
	kTabShipyard,
	kTabBank,
	kTabCommander,
	kTabCount
};

Panel* CreateSystemPanel();
Panel* CreateMarketPanel();
Panel* CreateShipyardPanel();
Panel* CreateBankPanel();
Panel* CreateCommanderPanel();

#endif
