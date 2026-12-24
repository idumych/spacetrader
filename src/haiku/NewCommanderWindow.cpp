// The new commander: the original's New Commander screen, where the player
// names the commander, picks the difficulty and spreads the skill points
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <TextControl.h>
#include <Window.h>

#include <math.h>
#include <string.h>

#include <algorithm>

#include "Hooks.h"
#include "Screens.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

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
			Key*		_StepButton(const char* label, int id);
			void		_Step(int id);
			bool		_OK();
			void		_ShowSkills();

			BTextControl*	fName;
			SevenSegmentView*	fRemaining;
			Label*		fDifficulty;
			SevenSegmentView*	fSkill[kRowCount];
};


NewCommanderWindow::NewCommanderWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 100, 100), "New commander", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	{
		CoreLocker lock(gCoreLock);
		fName = new BTextControl("name", NULL, NameCommander, NULL);
	}
	fName->TextView()->SetMaxBytes(NAMELEN);
	// The field's frame is drawn over the module's enamel
	fName->SetViewColor(make_color(0x22, 0x31, 0x50));
	fName->SetLowColor(fName->ViewColor());
	fName->SetExplicitMinSize(BSize(Px(220), B_SIZE_UNSET));
	fRemaining = new SevenSegmentView("remaining", 2, kGreen, 24);

	static const struct { const char* label; int decrease, increase; } kRows[kRowCount] = {
		{ "Difficulty", NewCommanderDecDifficultyButton, NewCommanderIncDifficultyButton },
		{ "Pilot", NewCommanderDecPilotButton, NewCommanderIncPilotButton },
		{ "Fighter", NewCommanderDecFighterButton, NewCommanderIncFighterButton },
		{ "Trader", NewCommanderDecTraderButton, NewCommanderIncTraderButton },
		{ "Engineer", NewCommanderDecEngineerButton, NewCommanderIncEngineerButton },
	};

	// The difficulty on an LCD, with room for the longest name so the
	// window keeps its size
	fDifficulty = new Label("difficulty", "", kStyleLcd, true);
	fDifficulty->SetAlignment(B_ALIGN_CENTER);
	fDifficulty->SetExplicitMinSize(
		BSize(be_bold_font->StringWidth("Impossible") + Px(8), B_SIZE_UNSET));
	fDifficulty->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	LcdView* lcd = new LcdView("difficulty lcd");
	BLayoutBuilder::Group<>(lcd, B_HORIZONTAL)
		.SetInsets(Px(10), Px(5), Px(10), Px(5))
		.Add(fDifficulty);

	Key* ok = new Key("OK", new BMessage(kMsgOK), kKeyGreen);
	ok->SetExplicitMinSize(BSize(std::max(ceilf(Px(96)), ok->PreferredSize().width),
		ceilf(Px(28))));

	ModuleView* module = new ModuleView("module");
	BGridLayout* grid;
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(14))
		.SetInsets(Px(22), Px(20), Px(22), Px(20))
		.AddGrid(Px(10), Px(8))
			.GetLayout(&grid)
			.Add(new Label("label", "Name", kStyleEngraved, true), 0, 0)
			.Add(fName, 1, 0, 3, 1)
			.Add(new Label("label", "Skill points left", kStyleEngraved, true), 0, 2)
			.Add(fRemaining, 2, 2)
		.End()
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(ok)
		.End();
	grid->SetMinRowHeight(1, Px(34));

	for (int i = 0; i < kRowCount; i++) {
		// Difficulty first, then a row for the points left, then the skills
		int row = i == kDifficulty ? 1 : i + 2;
		grid->AddView(new Label("label", kRows[i].label, kStyleEngraved, true), 0, row);
		grid->AddView(_StepButton("−", kRows[i].decrease), 1, row);
		fSkill[i] = NULL;
		if (i == kDifficulty)
			grid->AddView(lcd, 2, row);
		else {
			fSkill[i] = new SevenSegmentView("skill", 2, kAmber, 24);
			fSkill[i]->SetExplicitAlignment(BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE));
			grid->AddView(fSkill[i], 2, row);
		}
		grid->AddView(_StepButton("+", kRows[i].increase), 3, row);
	}
	fRemaining->SetExplicitAlignment(BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE));

	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);

	SetDefaultButton(ok);
	fName->MakeFocus(true);
	_ShowSkills();

	ResizeToPreferred();
	if (parent != NULL)
		CenterIn(parent->Frame());
	else
		CenterOnScreen();
}


Key*
NewCommanderWindow::_StepButton(const char* label, int id)
{
	BMessage* message = new BMessage(kMsgStep);
	message->AddInt32("id", id);
	Key* key = new Key(label, message);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 16 / 12);
	key->SetFont(&font);
	// Square keys, not as wide as a label key
	float size = ceilf(Px(30));
	key->SetExplicitSize(BSize(size, size));
	return key;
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
	fDifficulty->SetText(DifficultyLevel[(int)Difficulty]);
	fSkill[kPilot]->SetValue(COMMANDER.Pilot);
	fSkill[kFighter]->SetValue(COMMANDER.Fighter);
	fSkill[kTrader]->SetValue(COMMANDER.Trader);
	fSkill[kEngineer]->SetValue(COMMANDER.Engineer);
	fRemaining->SetValue(RemainingSkillPoints());
}

}	// namespace


void
ShowNewCommander(BWindow* parent)
{
	(new NewCommanderWindow(parent))->Show();
}
