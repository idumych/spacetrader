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

Panel* CreateSystemPanel() { return new PlaceholderPanel("System", SystemInformationString); }
Panel* CreateShipyardPanel() { return new PlaceholderPanel("Shipyard", ShipYardString); }
Panel* CreateBankPanel() { return new PlaceholderPanel("Bank", BankString); }
Panel* CreateCommanderPanel() { return new PlaceholderPanel("Commander", CommanderStatusString); }

// The new commander: the skills the game rolled, accepted as they are
void
ShowNewCommander(BWindow* parent)
{
	CoreLocker lock(gCoreLock);
	DeterminePrices(COMMANDER.CurSystem);
	CurForm = SystemInformationForm;
	FrmGotoForm(CurForm);
}

void
ShowSpecialEvent(BWindow* parent)
{
	CoreLocker lock(gCoreLock);
	SpecialEventAction(SpecialEventNoButton);
}

void
ShowPlunder(BWindow* parent)
{
	CoreLocker lock(gCoreLock);
	Travel();
}

void
ShowGameOver(BWindow* parent, int formId)
{
	CoreLocker lock(gCoreLock);
	CurForm = MainForm;
	FrmGotoForm(CurForm);
}

void ShowSettings(BWindow* parent) {}
void ShowNewspaper(BWindow* parent) {}
