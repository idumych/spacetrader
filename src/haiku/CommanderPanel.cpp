// The Commander tab: the original's Commander Status, Current Ship, Quests
// and Special Cargo screens, as tabs of their own. The original code fills
// them in, offscreen.
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <TabView.h>
#include <TextView.h>
#include <Window.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "Hooks.h"
#include "OffscreenForm.h"
#include "Panel.h"
#include "ShipArt.h"
#include "Game.h"

namespace {

enum { kStatusTab, kShipTab, kQuestsTab, kCargoTab };

BStringView*
Cell(const char* text = "", bool bold = false)
{
	BStringView* view = new BStringView("cell", text);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	if (bold) {
		BFont font(be_bold_font);
		view->SetFont(&font);
	}
	return view;
}


BTextView*
TextList()
{
	BTextView* text = new BTextView("text");
	text->MakeEditable(false);
	text->SetWordWrap(true);
	text->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	text->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	text->SetHighUIColor(B_PANEL_TEXT_COLOR);
	text->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 24, B_SIZE_UNSET));
	return text;
}


std::string
Join(const std::vector<std::string>& lines)
{
	std::string text;
	for (const std::string& line : lines)
		text += (text.empty() ? "" : "\n\n") + line;
	return text;
}


// The commander's ship, a little scorched when the hull is damaged
class ShipPicture : public BView {
public:
	ShipPicture()
		:
		BView("ship", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(180, 108));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 180));
	}

	virtual void Draw(BRect updateRect)
	{
		BRect bounds = Bounds();
		float width = std::min(bounds.Width(), bounds.Height() / 0.6f);
		BRect frame(0, 0, width, width * 0.6f);
		frame.OffsetTo(bounds.left + (bounds.Width() - width) / 2,
			bounds.top + (bounds.Height() - frame.Height()) / 2);
		long strength = GetHullStrength();
		float damage = strength > 0 ? 1.0f - (float)Ship.Hull / strength : 0;
		DrawShip(this, frame, Ship.Type, kShipCommander, false, std::max(damage, 0.0f));
	}
};


class CommanderPanel : public Panel {
public:
						CommanderPanel();

	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const;
	virtual	void		ShowSubScreen(int formId);

private:
			void		_ShowStatus();
			void		_ShowShip();
			void		_ShowList(BTextView* view, int formId, void (*draw)(void), int gap);

			BTabView*	fTabs;
			struct Fact {
				int label;
				BStringView* view;
			};
			std::vector<Fact>	fFacts;
			ShipPicture*	fPicture;
			BGridLayout*	fEquipment;
			std::vector<std::pair<std::string, std::string> >	fShownEquipment;
			BTextView*	fQuests;
			BTextView*	fCargo;
};


CommanderPanel::CommanderPanel()
	:
	Panel("Commander")
{
	// Commander Status: the labels ShowCommanderStatus fills in, in groups
	struct { const char* caption; int label; } facts[] = {
		{ "Name:", CommanderStatusNameLabel },
		{ "Difficulty:", CommanderStatusLevelLabel },
		{ "Time:", CommanderStatusDaysLabel },
		{ NULL, 0 },
		{ "Pilot:", CommanderStatusPilotLabel },
		{ "Fighter:", CommanderStatusFighterLabel },
		{ "Trader:", CommanderStatusTraderLabel },
		{ "Engineer:", CommanderStatusEngineerLabel },
		{ NULL, 0 },
		{ "Cash:", CommanderStatusCreditsLabel },
		{ "Debt:", CommanderStatusDebtLabel },
		{ "Net worth:", CommanderStatusNetWorthLabel },
		{ NULL, 0 },
		{ "Kills:", CommanderStatusKillsLabel },
		{ "Reputation:", CommanderStatusReputationLabel },
		{ "Police record:", CommanderStatusPoliceRecordLabel },
	};
	BView* status = new BView("Status", 0);
	BGridLayout* grid;
	BLayoutBuilder::Group<>(status, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
			.SetColumnWeight(1, 1)
		.End()
		.AddGlue();
	int row = 0;
	for (auto& fact : facts) {
		if (fact.caption == NULL) {
			grid->AddItem(BSpaceLayoutItem::CreateVerticalStrut(B_USE_HALF_ITEM_SPACING),
				0, row++);
			continue;
		}
		BStringView* value = Cell();
		grid->AddView(Cell(fact.caption), 0, row);
		grid->AddView(value, 1, row++);
		fFacts.push_back(Fact{fact.label, value});
	}

	// Current Ship
	BView* ship = new BView("Ship", 0);
	fPicture = new ShipPicture();
	BLayoutBuilder::Group<>(ship, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fPicture)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&fEquipment)
			.SetColumnWeight(1, 1)
		.End()
		.AddGlue();

	fQuests = TextList();
	BView* quests = new BView("Quests", 0);
	BLayoutBuilder::Group<>(quests, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fQuests)
		.AddGlue();

	fCargo = TextList();
	BView* cargo = new BView("Special cargo", 0);
	BLayoutBuilder::Group<>(cargo, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fCargo)
		.AddGlue();

	fTabs = new BTabView("commander tabs", B_WIDTH_FROM_LABEL);
	fTabs->SetBorder(B_NO_BORDER);
	fTabs->AddTab(status);
	fTabs->AddTab(ship);
	fTabs->AddTab(quests);
	fTabs->AddTab(cargo);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(0, B_USE_HALF_ITEM_SPACING, 0, 0)
		.Add(fTabs);
}


int
CommanderPanel::HelpString() const
{
	switch (fTabs->Selection()) {
		case kShipTab:
			return CurrentShipString;
		case kQuestsTab:
			return QuestsString;
		default:
			return CommanderStatusString;
	}
}


void
CommanderPanel::ShowSubScreen(int formId)
{
	switch (formId) {
		case CommanderStatusForm:
			fTabs->Select(kStatusTab);
			break;
		case CurrentShipForm:
			fTabs->Select(kShipTab);
			break;
		case QuestsForm:
			fTabs->Select(kQuestsTab);
			break;
		case SpecialCargoForm:
			fTabs->Select(kCargoTab);
			break;
	}
}


void
CommanderPanel::UpdateFromGame()
{
	if (NameCommander[0] == '\0' || CurForm == MainForm)
		return;
	// The encounter window may be busy in the game; it ends on a new screen,
	// which updates this tab again
	if (gCoreLock.LockWithTimeout(0) != B_OK)
		return;
	_ShowStatus();
	_ShowShip();
	_ShowList(fQuests, QuestsForm, DrawQuestsForm, 12);
	_ShowList(fCargo, SpecialCargoForm, DrawSpecialCargoForm, 0);
	gCoreLock.Unlock();
}


void
CommanderPanel::_ShowStatus()
{
	OffscreenForm form(CommanderStatusForm);
	ShowCommanderStatus();
	for (const Fact& fact : fFacts)
		fact.view->SetText(form.Label(fact.label));
}


// The original's DrawCurrentShipForm draws headings at the left ("Type:",
// "Equipment:", "Unfilled:") and a value per line next to them
void
CommanderPanel::_ShowShip()
{
	std::vector<std::pair<std::string, std::string> > rows;
	{
		OffscreenForm form(CurrentShipForm);
		DrawCurrentShipForm();
		// The original draws the headings first and their values after
		std::vector<ScreenTextItem> items = form.Text();
		std::stable_sort(items.begin(), items.end(),
			[](const ScreenTextItem& a, const ScreenTextItem& b) {
				return a.y != b.y ? a.y < b.y : a.x < b.x;
			});
		for (const ScreenTextItem& item : items) {
			std::string text = item.text;
			while (!text.empty() && text.back() == ' ')
				text.pop_back();
			if (item.x == 0)
				rows.push_back(std::make_pair(text, std::string()));
			else if (!rows.empty() && rows.back().second.empty())
				rows.back().second = text;
			else
				rows.push_back(std::make_pair(std::string(), text));
		}
	}
	fPicture->Invalidate();
	if (rows == fShownEquipment)
		return;

	while (BLayoutItem* item = fEquipment->RemoveItem((int32)0)) {
		delete item->View();
		delete item;
	}
	for (size_t i = 0; i < rows.size(); i++) {
		fEquipment->AddView(Cell(rows[i].first.c_str(), true), 0, i);
		fEquipment->AddView(Cell(rows[i].second.c_str()), 1, i);
	}
	fShownEquipment = rows;
}


void
CommanderPanel::_ShowList(BTextView* view, int formId, void (*draw)(void), int gap)
{
	OffscreenForm form(formId);
	draw();
	std::string text = Join(Paragraphs(form.Text(), gap));
	if (text == view->Text())
		return;
	view->SetText(text.c_str());
	// As tall as its text, so it starts at the top instead of the middle
	float left, top, right, bottom;
	view->GetInsets(&left, &top, &right, &bottom);
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED,
		view->TextHeight(0, view->CountLines()) + top + bottom));
	view->InvalidateLayout();
}

}	// namespace


Panel*
CreateCommanderPanel()
{
	return new CommanderPanel();
}
