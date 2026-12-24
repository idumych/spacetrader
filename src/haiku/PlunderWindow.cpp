// The Plunder screen: taking the cargo of a ship the commander beat
#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Screens.h"
#include "Game.h"

namespace {

enum Action { kSteal, kStealAll, kDump, kDone };


BStringView*
Cell(const char* text = "", bool right = true)
{
	BStringView* view = new BStringView("cell", text);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_CENTER));
	return view;
}


BStringView*
Heading(const char* text, bool right = true)
{
	BStringView* view = Cell(text, right);
	BFont bold(be_bold_font);
	view->SetFont(&bold);
	return view;
}


class PlunderWindow : public BWindow, public OverWindow, public GameWindow {
public:
						PlunderWindow(BWindow* parent);

	virtual	void		UpdateFromGame();
	virtual	void		MessageReceived(BMessage* message);

private:
			BButton*	_Button(const char* label, Action action, int item = 0);
			bool		_Act(Action action, int item);

			int			fNarcotics;
			BStringView*	fVictim[MAXTRADEITEM];
			BStringView*	fCargo[MAXTRADEITEM];
			BButton*	fSteal[MAXTRADEITEM];
			BButton*	fStealAll[MAXTRADEITEM];
			BStringView*	fBays;
};


PlunderWindow::PlunderWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 100, 100), FindForm(PlunderForm)->title, B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	fBays = Cell("", false);
	BButton* done = _Button("Done", kDone);

	BGridLayout* grid;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
			.Add(Heading("Goods", false), 0, 0)
			.Add(Heading("Victim has"), 1, 0)
			.Add(Heading("In hold"), 4, 0)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fBays)
			.AddGlue()
			.Add(_Button("Jettison cargo" B_UTF8_ELLIPSIS, kDump))
			.Add(done)
		.End();

	for (int i = 0; i < MAXTRADEITEM; i++) {
		fVictim[i] = Cell();
		fCargo[i] = Cell();
		fSteal[i] = _Button("Steal" B_UTF8_ELLIPSIS, kSteal, i);
		fStealAll[i] = _Button("All", kStealAll, i);
		grid->AddView(Cell(Tradeitem[i].Name, false), 0, i + 1);
		grid->AddView(fVictim[i], 1, i + 1);
		grid->AddView(fSteal[i], 2, i + 1);
		grid->AddView(fStealAll[i], 3, i + 1);
		grid->AddView(fCargo[i], 4, i + 1);
	}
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


BButton*
PlunderWindow::_Button(const char* label, Action action, int item)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	return new BButton(label, message);
}


// The original's DrawPlunderForm
void
PlunderWindow::UpdateFromGame()
{
	for (int i = 0; i < MAXTRADEITEM; i++) {
		fVictim[i]->SetText(std::to_string(Opponent.Cargo[i]).c_str());
		fCargo[i]->SetText(std::to_string(Ship.Cargo[i]).c_str());
		fSteal[i]->SetEnabled(Opponent.Cargo[i] > 0);
		fStealAll[i]->SetEnabled(Opponent.Cargo[i] > 0);
	}
	fBays->SetText(("Cargo bays: " + std::to_string(FilledCargoBays()) + "/"
		+ std::to_string(TotalCargoBays())).c_str());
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
