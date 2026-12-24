// The new commander: the original's New Commander screen, where the player
// names the commander, picks the difficulty and spreads the skill points
#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include <string.h>

#include <string>

#include "Hooks.h"
#include "Screens.h"
#include "Game.h"

namespace {

const uint32 kMsgOK = 'ok  ';
const uint32 kMsgStep = 'step';		// "id": a NewCommander*Button

enum { kDifficulty, kPilot, kFighter, kTrader, kEngineer, kRowCount };

int
RemainingSkillPoints()
{
	return 2 * MAXSKILL - COMMANDER.Pilot - COMMANDER.Fighter - COMMANDER.Trader
		- COMMANDER.Engineer;
}


class NewCommanderWindow : public BWindow, public OverWindow {
public:
						NewCommanderWindow(BWindow* parent);

	virtual	void		MessageReceived(BMessage* message);

private:
			BButton*	_StepButton(const char* label, int id);
			void		_Step(int id);
			bool		_OK();
			void		_ShowSkills();

			BTextControl*	fName;
			BStringView*	fRemaining;
			BStringView*	fValue[kRowCount];
};


NewCommanderWindow::NewCommanderWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 100, 100), "New commander", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	{
		CoreLocker lock(gCoreLock);
		fName = new BTextControl("name", "Name:", NameCommander, NULL);
	}
	fName->TextView()->SetMaxBytes(NAMELEN);
	fRemaining = new BStringView("remaining", "");

	static const struct { const char* label; int decrease, increase; } kRows[kRowCount] = {
		{ "Difficulty:", NewCommanderDecDifficultyButton, NewCommanderIncDifficultyButton },
		{ "Pilot:", NewCommanderDecPilotButton, NewCommanderIncPilotButton },
		{ "Fighter:", NewCommanderDecFighterButton, NewCommanderIncFighterButton },
		{ "Trader:", NewCommanderDecTraderButton, NewCommanderIncTraderButton },
		{ "Engineer:", NewCommanderDecEngineerButton, NewCommanderIncEngineerButton },
	};

	BButton* ok = new BButton("OK", new BMessage(kMsgOK));
	BGridLayout* grid;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
			.Add(fName->CreateLabelLayoutItem(), 0, 0)
			.Add(fName->CreateTextViewLayoutItem(), 1, 0, 3, 1)
			.Add(new BStringView("label", "Skill points left:"), 0, 2)
			.Add(fRemaining, 2, 2)
		.End()
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(ok)
		.End();

	for (int i = 0; i < kRowCount; i++) {
		// Difficulty first, then a row for the points left, then the skills
		int row = i == kDifficulty ? 1 : i + 2;
		fValue[i] = new BStringView("value", "");
		fValue[i]->SetAlignment(B_ALIGN_CENTER);
		grid->AddView(new BStringView("label", kRows[i].label), 0, row);
		grid->AddView(_StepButton("−", kRows[i].decrease), 1, row);
		grid->AddView(fValue[i], 2, row);
		grid->AddView(_StepButton("+", kRows[i].increase), 3, row);
	}
	// Room for the longest difficulty name, so the window keeps its size
	fValue[kDifficulty]->SetExplicitMinSize(
		BSize(be_plain_font->StringWidth("Impossible") + 8, B_SIZE_UNSET));
	fRemaining->SetAlignment(B_ALIGN_CENTER);
	fRemaining->SetExplicitAlignment(BAlignment(B_ALIGN_CENTER, B_ALIGN_VERTICAL_CENTER));

	SetDefaultButton(ok);
	fName->MakeFocus(true);
	_ShowSkills();

	ResizeToPreferred();
	if (parent != NULL)
		CenterIn(parent->Frame());
	else
		CenterOnScreen();
}


BButton*
NewCommanderWindow::_StepButton(const char* label, int id)
{
	BMessage* message = new BMessage(kMsgStep);
	message->AddInt32("id", id);
	BButton* button = new BButton(label, message);
	// Square buttons, not as wide as a label button
	float height = button->PreferredSize().height;
	button->SetExplicitSize(BSize(height, height));
	return button;
}


void
NewCommanderWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgStep:
			_Step(message->GetInt32("id", 0));
			_ShowSkills();
			break;
		case kMsgOK:
			if (_OK())
				Quit();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


// The skill buttons of the original's NewCommanderFormHandleEvent
void
NewCommanderWindow::_Step(int id)
{
	CoreLocker lock(gCoreLock);
	switch (id) {
		case NewCommanderDecDifficultyButton:
			if (Difficulty > 0)
				--Difficulty;
			break;
		case NewCommanderIncDifficultyButton:
			if (Difficulty < MAXDIFFICULTY - 1)
				++Difficulty;
			break;
		case NewCommanderDecPilotButton:
			if (COMMANDER.Pilot > 1)
				--COMMANDER.Pilot;
			break;
		case NewCommanderIncPilotButton:
			if (COMMANDER.Pilot < MAXSKILL && RemainingSkillPoints() > 0)
				++COMMANDER.Pilot;
			break;
		case NewCommanderDecFighterButton:
			if (COMMANDER.Fighter > 1)
				--COMMANDER.Fighter;
			break;
		case NewCommanderIncFighterButton:
			if (COMMANDER.Fighter < MAXSKILL && RemainingSkillPoints() > 0)
				++COMMANDER.Fighter;
			break;
		case NewCommanderDecTraderButton:
			if (COMMANDER.Trader > 1)
				--COMMANDER.Trader;
			break;
		case NewCommanderIncTraderButton:
			if (COMMANDER.Trader < MAXSKILL && RemainingSkillPoints() > 0)
				++COMMANDER.Trader;
			break;
		case NewCommanderDecEngineerButton:
			if (COMMANDER.Engineer > 1)
				--COMMANDER.Engineer;
			break;
		case NewCommanderIncEngineerButton:
			if (COMMANDER.Engineer < MAXSKILL && RemainingSkillPoints() > 0)
				++COMMANDER.Engineer;
			break;
	}
}


// The OK button of the original's NewCommanderFormHandleEvent
bool
NewCommanderWindow::_OK()
{
	CoreLocker lock(gCoreLock);
	if (RemainingSkillPoints() > 0) {
		FrmAlert(MoreSkillPointsAlert);
		return false;
	}

	// An empty name keeps the one the game chose: the front end takes a
	// commander without a name for no game at all
	if (fName->Text()[0] != '\0') {
		strncpy(NameCommander, fName->Text(), NAMELEN);
		NameCommander[NAMELEN] = '\0';
	}

	DeterminePrices(COMMANDER.CurSystem);
	if (Difficulty < NORMAL && CURSYSTEM.Special < 0)
		CURSYSTEM.Special = LOTTERYWINNER;

	CurForm = SystemInformationForm;
	FrmGotoForm(CurForm);
	return true;
}


// The original's NewCommanderDrawSkills
void
NewCommanderWindow::_ShowSkills()
{
	CoreLocker lock(gCoreLock);
	fValue[kDifficulty]->SetText(DifficultyLevel[(int)Difficulty]);
	fValue[kPilot]->SetText(std::to_string(COMMANDER.Pilot).c_str());
	fValue[kFighter]->SetText(std::to_string(COMMANDER.Fighter).c_str());
	fValue[kTrader]->SetText(std::to_string(COMMANDER.Trader).c_str());
	fValue[kEngineer]->SetText(std::to_string(COMMANDER.Engineer).c_str());
	fRemaining->SetText(std::to_string(RemainingSkillPoints()).c_str());
}

}	// namespace


void
ShowNewCommander(BWindow* parent)
{
	(new NewCommanderWindow(parent))->Show();
}
