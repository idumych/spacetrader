// Placeholders for the screens that aren't written yet. Each is replaced by
// its own file; this one goes when the last of them is done.
#include <StringView.h>
#include <LayoutBuilder.h>
#include <Window.h>

#include "Hooks.h"
#include "Panel.h"
#include "Screens.h"
#include "Game.h"

namespace {

class PlaceholderPanel : public Panel {
public:
	PlaceholderPanel(const char* name, int help)
		: Panel(name), fHelp(help)
	{
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(new BStringView("todo", "Not written yet"))
			.AddGlue();
	}
	virtual void UpdateFromGame() {}
	virtual int HelpString() const { return fHelp; }
private:
	int fHelp;
};

}	// namespace

Panel* CreateShipyardPanel() { return new PlaceholderPanel("Shipyard", ShipYardString); }
Panel* CreateBankPanel() { return new PlaceholderPanel("Bank", BankString); }

void
ShowPlunder(BWindow* parent)
{
	CoreLocker lock(gCoreLock);
	Travel();
}
