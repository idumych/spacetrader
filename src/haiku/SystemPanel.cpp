// The System tab: the original's System Information screen with its News
// and Special buttons, and the Personnel Roster (hiring and firing
// mercenaries) below it instead of on a screen of its own
#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "OffscreenForm.h"
#include "Panel.h"
#include "Game.h"

namespace {

enum Action { kNews, kSpecial, kFire0, kFire1, kHire };

// The rows of the crew table: two quarters, and who's for hire
enum { kCrewRows = 3, kHireRow = 2 };

BStringView*
Cell(const char* text = "", bool right = false)
{
	BStringView* view = new BStringView("cell", text);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_CENTER));
	return view;
}


BStringView*
Heading(const char* text, bool right = false)
{
	BStringView* view = Cell(text, right);
	BFont bold(be_bold_font);
	view->SetFont(&bold);
	return view;
}


void
SetVisible(BView* view, bool visible)
{
	if (visible && view->IsHidden(view))
		view->Show();
	else if (!visible && !view->IsHidden(view))
		view->Hide();
}


class SystemPanel : public Panel {
public:
						SystemPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const { return SystemInformationString; }
	virtual	void		ShowSubScreen(int formId);

private:
			BButton*	_Button(const char* label, Action action);
			void		_Act(Action action);
			void		_Opened();
			void		_ShowFacts();
			void		_ShowCrew();
			void		_ShowMercenary(int row, int index);
			void		_ShowNobody(int row, const char* text);

			BStringView*	fName;
			BStringView*	fSize;
			BStringView*	fTechLevel;
			BStringView*	fGovernment;
			BStringView*	fResources;
			BStringView*	fPolice;
			BStringView*	fPirates;
			BStringView*	fStatus;
			BButton*	fNews;
			BButton*	fSpecial;

			BStringView*	fCrewName[kCrewRows];
			BStringView*	fPilot[kCrewRows];
			BStringView*	fFighter[kCrewRows];
			BStringView*	fTrader[kCrewRows];
			BStringView*	fEngineer[kCrewRows];
			BStringView*	fPay[kCrewRows];
			BButton*	fCrewButton[kCrewRows];
};


SystemPanel::SystemPanel()
	:
	Panel("System")
{
	fName = Heading("");
	BFont big(be_bold_font);
	big.SetSize(be_bold_font->Size() * 1.4f);
	fName->SetFont(&big);
	fSize = Cell();
	fTechLevel = Cell();
	fGovernment = Cell();
	fResources = Cell();
	fPolice = Cell();
	fPirates = Cell();
	fStatus = Cell();
	fNews = _Button("Newspaper", kNews);
	fSpecial = _Button("Special event", kSpecial);

	BGridLayout* crew;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fName)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(Cell("Size:"), 0, 0)
			.Add(fSize, 1, 0)
			.Add(Cell("Tech level:"), 0, 1)
			.Add(fTechLevel, 1, 1)
			.Add(Cell("Government:"), 0, 2)
			.Add(fGovernment, 1, 2)
			.Add(Cell("Resources:"), 0, 3)
			.Add(fResources, 1, 3)
			.Add(Cell("Police:"), 0, 4)
			.Add(fPolice, 1, 4)
			.Add(Cell("Pirates:"), 0, 5)
			.Add(fPirates, 1, 5)
			.SetColumnWeight(1, 1)
		.End()
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL)
			.Add(fNews)
			.Add(fSpecial)
			.AddGlue()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&crew)
			.Add(Heading("Crew"), 0, 0)
			.Add(Heading("Pilot", true), 1, 0)
			.Add(Heading("Fighter", true), 2, 0)
			.Add(Heading("Trader", true), 3, 0)
			.Add(Heading("Engineer", true), 4, 0)
			.Add(Heading("Daily pay", true), 5, 0)
			.Add(Heading("For hire"), 0, 3)
		.End()
		.AddGlue();

	for (int row = 0; row < kCrewRows; row++) {
		int gridRow = row == kHireRow ? 4 : row + 1;
		fCrewName[row] = Cell();
		fPilot[row] = Cell("", true);
		fFighter[row] = Cell("", true);
		fTrader[row] = Cell("", true);
		fEngineer[row] = Cell("", true);
		fPay[row] = Cell("", true);
		fCrewButton[row] = row == kHireRow ? _Button("Hire", kHire)
			: _Button("Fire", row == 0 ? kFire0 : kFire1);
		crew->AddView(fCrewName[row], 0, gridRow);
		crew->AddView(fPilot[row], 1, gridRow);
		crew->AddView(fFighter[row], 2, gridRow);
		crew->AddView(fTrader[row], 3, gridRow);
		crew->AddView(fEngineer[row], 4, gridRow);
		crew->AddView(fPay[row], 5, gridRow);
		crew->AddView(fCrewButton[row], 6, gridRow);
	}
}


BButton*
SystemPanel::_Button(const char* label, Action action)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	return new BButton(label, message);
}


void
SystemPanel::AttachedToWindow()
{
	fNews->SetTarget(this);
	fSpecial->SetTarget(this);
	for (int row = 0; row < kCrewRows; row++)
		fCrewButton[row]->SetTarget(this);
	UpdateFromGame();
}


void
SystemPanel::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton) {
		_Act((Action)message->GetInt32("action", 0));
		Window()->PostMessage(kMsgUpdate);
		return;
	}
	Panel::MessageReceived(message);
}


// The original's SystemInformationFormHandleEvent and
// PersonnelRosterFormHandleEvent (ctlSelectEvent)
void
SystemPanel::_Act(Action action)
{
	CoreLocker lock(gCoreLock);
	switch (action) {
		case kSpecial:
			CurForm = SpecialEventForm;
			FrmGotoForm(CurForm);
			break;

		case kNews:
		{
			char price[16];
			StrIToA(price, Difficulty + 1);
			if (!AlreadyPaidForNewspaper && ToSpend() < (long)(Difficulty + 1.0)) {
				FrmCustomAlert(CantAffordPaperAlert, price, NULL, NULL);
				break;
			}
			if (!NewsAutoPay && !AlreadyPaidForNewspaper
				&& FrmCustomAlert(BuyNewspaperAlert, price, NULL, NULL) == BuyNewspaperCancel)
				break;
			if (!AlreadyPaidForNewspaper) {
				Credits -= Difficulty + 1;
				AlreadyPaidForNewspaper = true;
			}
			CurForm = NewspaperForm;
			FrmGotoForm(CurForm);
			break;
		}

		case kFire0:
		case kFire1:
		case kHire:
		{
			bool sale = true;
			int oldTraderSkill = TraderSkill(&Ship);
			if (action == kFire0) {
				if (FrmAlert(FireMercenaryAlert) == 0) {
					Ship.Crew[1] = Ship.Crew[2];
					Ship.Crew[2] = -1;
				}
			} else if (action == kFire1) {
				if (FrmAlert(FireMercenaryAlert) == 0)
					Ship.Crew[2] = -1;
			} else {
				int forHire = GetForHire();
				int firstFree = -1;
				if (Ship.Crew[1] == -1)
					firstFree = 1;
				else if (Ship.Crew[2] == -1)
					firstFree = 2;
				if (firstFree < 0 || AvailableQuarters() <= firstFree) {
					FrmAlert(NoFreeQuartersAlert);
					sale = false;
				} else
					Ship.Crew[firstFree] = forHire;
			}
			if (sale && oldTraderSkill != TraderSkill(&Ship))
				RecalculateBuyPrices(COMMANDER.CurSystem);
			break;
		}
	}
}


void
SystemPanel::ShowSubScreen(int formId)
{
	if (formId == SystemInformationForm)
		_Opened();
	else if (formId == PersonnelRosterForm
		&& !fCrewButton[kHireRow]->IsHidden(fCrewButton[kHireRow]))
		fCrewButton[kHireRow]->MakeFocus(true);
}


// The frmOpenEvent of the original's SystemInformationFormHandleEvent: the
// news of what happened here, and the system counts as visited
void
SystemPanel::_Opened()
{
	{
		CoreLocker lock(gCoreLock);
		if (NameCommander[0] == '\0' || CurForm == MainForm)
			return;
		if (CURSYSTEM.Special > -1) {
			if (CURSYSTEM.Special == MONSTERKILLED && MonsterStatus == 2)
				addNewsEvent(MONSTERKILLED);
			else if (CURSYSTEM.Special == DRAGONFLY)
				addNewsEvent(DRAGONFLY);
			else if (CURSYSTEM.Special == SCARAB)
				addNewsEvent(SCARAB);
			else if (CURSYSTEM.Special == SCARABDESTROYED && ScarabStatus == 2)
				addNewsEvent(SCARABDESTROYED);
			else if (CURSYSTEM.Special == FLYBARATAS && DragonflyStatus == 1)
				addNewsEvent(FLYBARATAS);
			else if (CURSYSTEM.Special == FLYMELINA && DragonflyStatus == 2)
				addNewsEvent(FLYMELINA);
			else if (CURSYSTEM.Special == FLYREGULAS && DragonflyStatus == 3)
				addNewsEvent(FLYREGULAS);
			else if (CURSYSTEM.Special == DRAGONFLYDESTROYED && DragonflyStatus == 5)
				addNewsEvent(DRAGONFLYDESTROYED);
			else if (CURSYSTEM.Special == MEDICINEDELIVERY && JaporiDiseaseStatus == 1)
				addNewsEvent(MEDICINEDELIVERY);
			else if (CURSYSTEM.Special == ARTIFACTDELIVERY && ArtifactOnBoard)
				addNewsEvent(ARTIFACTDELIVERY);
			else if (CURSYSTEM.Special == JAPORIDISEASE && JaporiDiseaseStatus == 0)
				addNewsEvent(JAPORIDISEASE);
			else if (CURSYSTEM.Special == JAREKGETSOUT && JarekStatus == 1)
				addNewsEvent(JAREKGETSOUT);
			else if (CURSYSTEM.Special == WILDGETSOUT && WildStatus == 1)
				addNewsEvent(WILDGETSOUT);
			else if (CURSYSTEM.Special == GEMULONRESCUED && InvasionStatus > 0 && InvasionStatus < 8)
				addNewsEvent(GEMULONRESCUED);
			else if (CURSYSTEM.Special == ALIENINVASION)
				addNewsEvent(ALIENINVASION);
			else if (CURSYSTEM.Special == EXPERIMENTSTOPPED && ExperimentStatus > 0
				&& ExperimentStatus < 12)
				addNewsEvent(EXPERIMENTSTOPPED);
			else if (CURSYSTEM.Special == EXPERIMENTNOTSTOPPED)
				addNewsEvent(EXPERIMENTNOTSTOPPED);
		}
		CURSYSTEM.Visited = true;
	}
	Window()->PostMessage(kMsgUpdate);
}


void
SystemPanel::UpdateFromGame()
{
	if (NameCommander[0] == '\0' || CurForm == MainForm)
		return;
	// The encounter window may be busy in the game; it ends on a new screen,
	// which updates this tab again
	if (gCoreLock.LockWithTimeout(0) != B_OK)
		return;
	_ShowFacts();
	_ShowCrew();
	gCoreLock.Unlock();
}


void
SystemPanel::_ShowFacts()
{
	fName->SetText(SolarSystemName[CURSYSTEM.NameIndex]);
	fSize->SetText(SystemSize[CURSYSTEM.Size]);
	fTechLevel->SetText(TechLevel[CURSYSTEM.TechLevel]);
	fGovernment->SetText(Politics[CURSYSTEM.Politics].Name);
	fResources->SetText(SpecialResources[CURSYSTEM.SpecialResources]);
	fPolice->SetText(Activity[Politics[CURSYSTEM.Politics].StrengthPolice]);
	fPirates->SetText(Activity[Politics[CURSYSTEM.Politics].StrengthPirates]);
	fStatus->SetText((std::string("The system is currently ") + Status[CURSYSTEM.Status]
		+ ".").c_str());

	// The original decides whether there is a special event to show
	OffscreenForm form(SystemInformationForm);
	DrawSystemInformationForm();
	SetVisible(fSpecial, form.IsVisible(SystemInformationSpecialButton));
}


// The original's DrawPersonnelRoster
void
SystemPanel::_ShowCrew()
{
	int quarters = Shiptype[Ship.Type].CrewQuarters;
	for (int i = 0; i < 2; i++) {
		if (i == quarters - 2 && (JarekStatus == 1 || WildStatus == 1))
			_ShowNobody(i, JarekStatus == 1 ? "Jarek's quarters" : "Wild's quarters");
		else if (quarters <= i + 1)
			_ShowNobody(i, "No quarters available");
		else if (Ship.Crew[i + 1] < 0)
			_ShowNobody(i, "Vacancy");
		else
			_ShowMercenary(i, Ship.Crew[i + 1]);
	}

	int forHire = GetForHire();
	if (forHire < 0)
		_ShowNobody(kHireRow, "No one for hire");
	else
		_ShowMercenary(kHireRow, forHire);
}


void
SystemPanel::_ShowMercenary(int row, int index)
{
	const CREWMEMBER& mercenary = Mercenary[index];
	fCrewName[row]->SetText(MercenaryName[mercenary.NameIndex]);
	fPilot[row]->SetText(std::to_string(mercenary.Pilot).c_str());
	fFighter[row]->SetText(std::to_string(mercenary.Fighter).c_str());
	fTrader[row]->SetText(std::to_string(mercenary.Trader).c_str());
	fEngineer[row]->SetText(std::to_string(mercenary.Engineer).c_str());
	fPay[row]->SetText((std::to_string(MERCENARYHIREPRICE(index)) + " cr.").c_str());
	SetVisible(fCrewButton[row], true);
}


void
SystemPanel::_ShowNobody(int row, const char* text)
{
	fCrewName[row]->SetText(text);
	fPilot[row]->SetText("");
	fFighter[row]->SetText("");
	fTrader[row]->SetText("");
	fEngineer[row]->SetText("");
	fPay[row]->SetText("");
	SetVisible(fCrewButton[row], false);
}

}	// namespace


Panel*
CreateSystemPanel()
{
	return new SystemPanel();
}
