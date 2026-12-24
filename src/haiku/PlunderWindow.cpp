// The Plunder screen: taking the cargo of a ship the commander beat, on the
// console's glass
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <Window.h>

#include <math.h>

#include <algorithm>
#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Screens.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

enum Action { kSteal, kStealAll, kDump, kDone };


// A table cell, at least as wide as `widest`
Label*
Cell(const char* widest, bool right = true, Style style = kStyleWhite)
{
	Label* view = new Label("cell", "", style, true);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_CENTER));
	BFont font;
	view->GetFont(&font);
	view->SetExplicitMinSize(BSize(ceilf(font.StringWidth(widest)), B_SIZE_UNSET));
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return view;
}


Label*
Heading(const char* text, bool right = true)
{
	Label* view = new Label("heading", text, kStyleHeading);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_BOTTOM));
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return view;
}


class PlunderWindow : public BWindow, public OverWindow, public GameWindow {
public:
						PlunderWindow(BWindow* parent);

	virtual	void		UpdateFromGame();
	virtual	void		MessageReceived(BMessage* message);

private:
			Key*		_Button(const char* label, Action action, int item = 0,
							KeyColor color = kKeyPlain);
			bool		_Act(Action action, int item);

			int			fNarcotics;
			TableView*	fTable;
			Label*		fName[MAXTRADEITEM];
			Label*		fVictim[MAXTRADEITEM];
			Label*		fCargo[MAXTRADEITEM];
			Key*		fSteal[MAXTRADEITEM];
			Key*		fStealAll[MAXTRADEITEM];
			Label*		fBays;
			LedBarView*	fBayBar;
};


PlunderWindow::PlunderWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 100, 100), FindForm(PlunderForm)->title, B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	fBays = new Label("bays", "", kStyleEngraved);
	fBays->SetExplicitMinSize(BSize(Px(100), B_SIZE_UNSET));
	fBayBar = new LedBarView("bay bar", 15, 210, 16);
	Key* done = _Button("Done", kDone);

	// What the opponent carries gets a cyan wash
	fTable = new TableView("table", Rgba(79, 220, 255), 26, 6);
	BGridLayout* grid;
	BLayoutBuilder::Grid<>(fTable, Px(8), Px(7))
		.GetLayout(&grid)
		.SetInsets(Px(10), Px(10), Px(12), Px(10))
		.Add(Heading("Goods", false), 0, 0)
		.Add(Heading("Victim has"), 1, 0)
		.Add(Heading("In hold"), 4, 0);

	for (int i = 0; i < MAXTRADEITEM; i++) {
		int row = i + 1;
		fName[i] = Cell("Narcotics", false, kStyleText);
		fName[i]->SetText(Tradeitem[i].Name);
		fVictim[i] = Cell("888");
		fCargo[i] = Cell("888");
		fSteal[i] = _Button("Steal" B_UTF8_ELLIPSIS, kSteal, i, kKeyGreen);
		fStealAll[i] = _Button("All", kStealAll, i, kKeyGreen);
		grid->AddView(fName[i], 0, row);
		grid->AddView(fVictim[i], 1, row);
		grid->AddView(fSteal[i], 2, row);
		grid->AddView(fStealAll[i], 3, row);
		grid->AddView(fCargo[i], 4, row);
		fTable->SetRow(i, fName[i]);
	}
	grid->SetColumnWeight(0, 1.2f);

	ModuleView* module = new ModuleView("plunder");
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(10))
		.SetInsets(Px(14), Px(16), Px(14), Px(16))
		.Add(fTable)
		.AddGroup(B_HORIZONTAL, Px(12))
			.AddGroup(B_VERTICAL, Px(4), 0)
				.Add(fBays)
				.Add(fBayBar)
			.End()
			.AddGlue()
			.Add(_Button("Jettison cargo" B_UTF8_ELLIPSIS, kDump, 0, kKeyRed))
			.Add(done)
		.End();
	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);
	SetDefaultButton(done);

	{
		CoreLocker lock(gCoreLock);
		// The original's static narcs, set when the form opened
		fNarcotics = Ship.Cargo[NARCOTICS];
		UpdateFromGame();
	}

	if (parent != NULL) {
		BRect frame = parent->Frame();
		BSize size = GetLayout()->PreferredSize();
		ResizeTo(size.width, size.height);
		MoveTo(frame.left + (frame.Width() - Bounds().Width()) / 2, frame.top + 60);
	} else
		CenterOnScreen();
}


Key*
PlunderWindow::_Button(const char* label, Action action, int item, KeyColor color)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	Key* key = new Key(label, message, color);
	if (action == kSteal || action == kStealAll) {
		// The table's keys, the size of the market's
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size() * 11.5f / 12);
		key->SetFont(&font);
		key->SetExplicitMinSize(BSize(B_SIZE_UNSET, ceilf(Px(26))));
	} else {
		// No narrower than the mockup's keys
		key->SetExplicitMinSize(BSize(std::max(ceilf(Px(96)),
			key->PreferredSize().width), ceilf(Px(28))));
	}
	return key;
}


// The original's DrawPlunderForm
void
PlunderWindow::UpdateFromGame()
{
	for (int i = 0; i < MAXTRADEITEM; i++) {
		bool loot = Opponent.Cargo[i] > 0;
		bool held = Ship.Cargo[i] > 0;
		fVictim[i]->SetText(std::to_string(Opponent.Cargo[i]).c_str());
		fVictim[i]->SetStyle(loot ? kStyleCyan : kStyleDim);
		fCargo[i]->SetText(std::to_string(Ship.Cargo[i]).c_str());
		fCargo[i]->SetStyle(held ? kStyleAmber : kStyleWhite);
		fName[i]->SetStyle(loot ? kStyleWhite : kStyleText);
		fSteal[i]->SetEnabled(loot);
		fStealAll[i]->SetEnabled(loot);
		fTable->SetHighlight(i, loot);
	}
	int bays = TotalCargoBays();
	fBays->SetText(("Cargo bays: " + std::to_string(FilledCargoBays()) + "/"
		+ std::to_string(bays)).c_str());
	fBayBar->SetLevel(bays, std::min(FilledCargoBays(), bays), &kAmber);
}


void
PlunderWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton) {
		if (_Act((Action)message->GetInt32("action", kDone), message->GetInt32("item", 0)))
			Quit();
		return;
	}
	BWindow::MessageReceived(message);
}


// The original's PlunderFormHandleEvent; true when the player is done
bool
PlunderWindow::_Act(Action action, int item)
{
	CoreLocker lock(gCoreLock);
	switch (action) {
		case kStealAll:
			PlunderCargo(item, 999);
			break;
		case kSteal:
			if (Opponent.Cargo[item] <= 0)
				FrmAlert(VictimHasntGotAnyAlert);
			else {
				int amount = GetAmountToPlunder(item);
				if (amount > 0)
					PlunderCargo(item, amount);
			}
			break;
		case kDump:
		{
			// ui_do_dialog shows it as the native jettison dialog
			FormPtr form = FrmInitForm(DumpCargoForm);
			FrmDoDialog(form);
			FrmDeleteForm(form);
			break;
		}
		case kDone:
			if (EncounterType == MARIECELESTEENCOUNTER && Ship.Cargo[NARCOTICS] > fNarcotics)
				JustLootedMarie = true;
			Travel();
			return true;
	}
	UpdateFromGame();
	gMainWindow.SendMessage(kMsgUpdate);
	return false;
}

}	// namespace


void
ShowPlunder(BWindow* parent)
{
	(new PlunderWindow(parent))->Show();
}
