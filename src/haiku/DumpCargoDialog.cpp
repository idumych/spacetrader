#include "DumpCargoDialog.h"

#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <Window.h>

#include <string>

#include "FormDialog.h"
#include "Hooks.h"
#include "Messages.h"
#include "Game.h"

namespace {

enum Action { kDump, kDumpAll, kDone };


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


// The window only reports which button was pressed: the caller holds
// gCoreLock while the dialog is up, so the game actions run in its thread.
class DumpCargoDialog : public BWindow {
public:
						DumpCargoDialog();
	virtual				~DumpCargoDialog();

			int			Go();

	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			BButton*	_Button(const char* label, Action action, int item);
			void		_Choose(Action action, int item);
			void		_Act(Action action, int item);
			void		_Update();

			sem_id		fChosen;
			bool		fBusy;
			Action		fAction;
			int			fItem;
			BStringView*	fCargo[MAXTRADEITEM];
			BButton*	fDump[MAXTRADEITEM];
			BButton*	fDumpAll[MAXTRADEITEM];
			BStringView*	fBays;
};


DumpCargoDialog::DumpCargoDialog()
	:
	BWindow(BRect(0, 0, 100, 100), SentenceCase(FindForm(DumpCargoForm)->title),
		B_TITLED_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fChosen(create_sem(0, "dump cargo")),
	fBusy(false),
	fAction(kDone),
	fItem(0)
{
	fBays = Cell("", false);
	BButton* done = _Button("Done", kDone, 0);

	BGridLayout* grid;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
			.Add(Heading("Goods", false), 0, 0)
			.Add(Heading("In hold"), 1, 0)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fBays)
			.AddGlue()
			.Add(done)
		.End();

	for (int i = 0; i < MAXTRADEITEM; i++) {
		fCargo[i] = Cell();
		fDump[i] = _Button("Dump" B_UTF8_ELLIPSIS, kDump, i);
		fDumpAll[i] = _Button("All", kDumpAll, i);
		grid->AddView(Cell(Tradeitem[i].Name, false), 0, i + 1);
		grid->AddView(fCargo[i], 1, i + 1);
		grid->AddView(fDump[i], 2, i + 1);
		grid->AddView(fDumpAll[i], 3, i + 1);
	}
	SetDefaultButton(done);
	_Update();
}


DumpCargoDialog::~DumpCargoDialog()
{
	delete_sem(fChosen);
}


BButton*
DumpCargoDialog::_Button(const char* label, Action action, int item)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	return new BButton(label, message);
}


void
DumpCargoDialog::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton)
		_Choose((Action)message->GetInt32("action", kDone), message->GetInt32("item", 0));
	else
		BWindow::MessageReceived(message);
}


bool
DumpCargoDialog::QuitRequested()
{
	// Closing the window is Done; Go() quits it
	_Choose(kDone, 0);
	return false;
}


void
DumpCargoDialog::_Choose(Action action, int item)
{
	if (fBusy)
		return;
	fBusy = true;
	fAction = action;
	fItem = item;
	release_sem(fChosen);
}


int
DumpCargoDialog::Go()
{
	CenterOnScreen();
	StayAboveCaller(this);
	Show();
	OpenDialog open(this);
	for (;;) {
		WaitKeepingWindowDrawn(fChosen);
		if (fAction == kDone)
			break;
		_Act(fAction, fItem);
		Lock();
		_Update();
		fBusy = false;
		Unlock();
	}
	Lock();
	Quit();
	return DumpCargoDoneButton;
}


// The original's DiscardCargoFormHandleEvent
void
DumpCargoDialog::_Act(Action action, int item)
{
	CoreLocker lock(gCoreLock);
	if (Ship.Cargo[item] <= 0) {
		FrmAlert(NothingToDumpAlert);
		return;
	}
	if (action == kDumpAll) {
		StrIToA(SBuf, BuyingPrice[item]);
		if (FrmCustomAlert(DumpAllAlert, SBuf, NULL, NULL) == DumpAllYes)
			SellCargo(item, 999, JETTISONCARGO);
	} else {
		int amount = GetAmountToSell(item, JETTISONCARGO);
		if (amount > 0)
			SellCargo(item, amount, JETTISONCARGO);
	}
}


// The original's ShowDumpCargo
void
DumpCargoDialog::_Update()
{
	for (int i = 0; i < MAXTRADEITEM; i++) {
		fCargo[i]->SetText(std::to_string(Ship.Cargo[i]).c_str());
		fDump[i]->SetEnabled(Ship.Cargo[i] > 0);
		fDumpAll[i]->SetEnabled(Ship.Cargo[i] > 0);
	}
	fBays->SetText(("Cargo bays: " + std::to_string(FilledCargoBays()) + "/"
		+ std::to_string(TotalCargoBays())).c_str());
}

}	// namespace


int
DoDumpCargoDialog()
{
	return (new DumpCargoDialog())->Go();
}
