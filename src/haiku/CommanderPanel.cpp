// The Commander tab: the original's Commander Status, Current Ship, Quests
// and Special Cargo screens, as tabs of their own. The original code fills
// them in, offscreen.
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <SpaceLayoutItem.h>
#include <Window.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "Hooks.h"
#include "OffscreenForm.h"
#include "Panel.h"
#include "ShipArt.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

enum { kStatusTab, kShipTab, kQuestsTab, kCargoTab };

Label*
Cell(const char* text = "", bool bold = false, Style style = kStyleWhite)
{
	Label* view = new Label("cell", text, style, bold);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	view->SetExplicitMinSize(BSize(Px(40), B_SIZE_UNSET));
	return view;
}


Label*
Caption(const char* text)
{
	Label* view = new Label("caption", text, kStyleSoft);
	view->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
	return view;
}


// Paragraphs of text on glass, each after a lamp, wrapped to the width
class ListView : public BView {
public:
	ListView(const char* empty)
		:
		BView("list", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fEmpty(empty)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(Px(200), Px(100)));
	}

	void SetParagraphs(const std::vector<std::string>& paragraphs)
	{
		if (paragraphs == fParagraphs)
			return;
		fParagraphs = paragraphs;
		Invalidate();
	}

	const std::vector<std::string>& Paragraphs() const
	{
		return fParagraphs;
	}

	virtual void Draw(BRect updateRect)
	{
		DrawBackground(this, updateRect);
		BRect bounds = Bounds().InsetByCopy(Px(12), Px(10));
		font_height fh;
		GetFontHeight(&fh);
		float lineHeight = ceilf(fh.ascent + fh.descent + fh.leading + Px(3));
		float indent = Px(18);
		float y = bounds.top + fh.ascent;
		if (fParagraphs.empty())
			DrawStyledString(this, fEmpty, BPoint(bounds.left, y), kStyleDim);
		for (const std::string& paragraph : fParagraphs) {
			DrawLamp(this, BPoint(bounds.left + Px(5), y - fh.ascent / 2 + 1), Px(4), kAmber, true);
			// Word wrap
			std::string line;
			size_t start = 0;
			while (start <= paragraph.size()) {
				size_t end = paragraph.find(' ', start);
				if (end == std::string::npos)
					end = paragraph.size();
				std::string word = paragraph.substr(start, end - start);
				std::string candidate = line.empty() ? word : line + " " + word;
				if (!line.empty() && StringWidth(candidate.c_str()) > bounds.Width() - indent) {
					DrawStyledString(this, line.c_str(), BPoint(bounds.left + indent, y), kStyleWhite);
					y += lineHeight;
					line = word;
				} else
					line = candidate;
				start = end + 1;
			}
			DrawStyledString(this, line.c_str(), BPoint(bounds.left + indent, y), kStyleWhite);
			y += lineHeight + Px(8);
		}
	}

private:
	const char* fEmpty;
	std::vector<std::string> fParagraphs;
};


// The commander's ship as a hologram, a little scorched when the hull is
// damaged
class ShipPicture : public HologramView {
public:
	ShipPicture()
		:
		HologramView("ship")
	{
	}

	virtual void DrawContent(BRect frame)
	{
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
			BView*		_Page(const char* name);
			void		_ShowStatus();
			void		_ShowShip();
			void		_ShowList(ListView* view, int formId, void (*draw)(void), int gap);

			SelectorView*	fTabs;
			struct Fact {
				int label;
				Label* view;
			};
			std::vector<Fact>	fFacts;
			ShipPicture*	fPicture;
			BGridLayout*	fEquipment;
			std::vector<std::pair<std::string, std::string> >	fShownEquipment;
			ListView*	fQuests;
			ListView*	fCargo;
};


CommanderPanel::CommanderPanel()
	:
	Panel("Commander")
{
	// Commander Status: the labels ShowCommanderStatus fills in, in four
	// insets
	struct { const char* caption; int label; Style style; } facts[] = {
		{ "Name:", CommanderStatusNameLabel, kStyleWhite },
		{ "Difficulty:", CommanderStatusLevelLabel, kStyleWhite },
		{ "Time:", CommanderStatusDaysLabel, kStyleWhite },
		{ NULL, 0, kStyleWhite },
		{ "Pilot:", CommanderStatusPilotLabel, kStyleCyan },
		{ "Fighter:", CommanderStatusFighterLabel, kStyleCyan },
		{ "Trader:", CommanderStatusTraderLabel, kStyleCyan },
		{ "Engineer:", CommanderStatusEngineerLabel, kStyleCyan },
		{ NULL, 0, kStyleWhite },
		{ "Cash:", CommanderStatusCreditsLabel, kStyleGreen },
		{ "Debt:", CommanderStatusDebtLabel, kStyleRed },
		{ "Net worth:", CommanderStatusNetWorthLabel, kStyleAmber },
		{ NULL, 0, kStyleWhite },
		{ "Kills:", CommanderStatusKillsLabel, kStyleWhite },
		{ "Reputation:", CommanderStatusReputationLabel, kStyleWhite },
		{ "Police record:", CommanderStatusPoliceRecordLabel, kStyleWhite },
	};
	const char* titles[] = { "Commander", "Skills", "Finances", "Record" };
	InsetView* insets[4];
	BGridLayout* grids[4];
	for (int i = 0; i < 4; i++) {
		insets[i] = new InsetView("status inset", titles[i]);
		BLayoutBuilder::Grid<>(insets[i], Px(10), Px(5))
			.GetLayout(&grids[i])
			.SetInsets(Px(14), insets[i]->TitleHeight(), Px(14), Px(12))
			.SetColumnWeight(1, 1);
		insets[i]->SetLamp(true, i == 0 ? kAmber : i == 1 ? kCyan : i == 2 ? kGreen : kRed);
	}
	int group = 0, row = 0;
	for (auto& fact : facts) {
		if (fact.caption == NULL) {
			grids[group]->AddItem(BSpaceLayoutItem::CreateGlue(), 0, row);
			group++;
			row = 0;
			continue;
		}
		Label* value = Cell("", true, fact.style);
		grids[group]->AddView(Caption(fact.caption), 0, row);
		grids[group]->AddView(value, 1, row++);
		fFacts.push_back(Fact{fact.label, value});
	}
	grids[group]->AddItem(BSpaceLayoutItem::CreateGlue(), 0, row);
	BView* status = _Page("Status");
	BLayoutBuilder::Grid<>(status, Px(12), Px(12))
		.Add(insets[0], 0, 0)
		.Add(insets[1], 1, 0)
		.Add(insets[2], 0, 1)
		.Add(insets[3], 1, 1)
		.SetColumnWeight(0, 1)
		.SetColumnWeight(1, 1);

	// Current Ship
	BView* ship = _Page("Ship");
	fPicture = new ShipPicture();
	GlassView* equipment = new GlassView("equipment");
	BLayoutBuilder::Grid<>(equipment, Px(10), Px(3))
		.GetLayout(&fEquipment)
		.SetInsets(Px(14), Px(10), Px(14), Px(10));
	fEquipment->SetColumnWeight(1, 1);
	BLayoutBuilder::Group<>(ship, B_VERTICAL, Px(12))
		.Add(fPicture)
		.Add(equipment, 1);

	fQuests = new ListView("No open quests.");
	GlassView* quests = new GlassView("quests glass");
	BLayoutBuilder::Group<>(quests, B_VERTICAL, 0)
		.Add(fQuests);
	BView* questsPage = _Page("Quests");
	BLayoutBuilder::Group<>(questsPage, B_VERTICAL, 0)
		.Add(quests);

	fCargo = new ListView("No special items.");
	GlassView* cargo = new GlassView("cargo glass");
	BLayoutBuilder::Group<>(cargo, B_VERTICAL, 0)
		.Add(fCargo);
	BView* cargoPage = _Page("Special cargo");
	BLayoutBuilder::Group<>(cargoPage, B_VERTICAL, 0)
		.Add(cargo);

	fTabs = new SelectorView("commander tabs", true);
	fTabs->AddTab("Status", status);
	fTabs->AddTab("Ship", ship);
	fTabs->AddTab("Quests", questsPage);
	fTabs->AddTab("Special cargo", cargoPage);

	BLayoutBuilder::Group<>(this, B_VERTICAL, Px(10))
		.SetInsets(Px(14), Px(14), Px(14), Px(17))
		.Add(fTabs)
		.Add(fTabs->Pages(), 1);
}


BView*
CommanderPanel::_Page(const char* name)
{
	return new ClearView(name);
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
		Label* heading = Cell(rows[i].first.c_str(), true, kStyleAmber);
		heading->SetAlignment(B_ALIGN_RIGHT);
		heading->SetExplicitAlignment(BAlignment(B_ALIGN_RIGHT, B_ALIGN_VERTICAL_CENTER));
		fEquipment->AddView(heading, 0, i);
		fEquipment->AddView(Cell(rows[i].second.c_str()), 1, i);
	}
	fEquipment->AddItem(BSpaceLayoutItem::CreateGlue(), 0, rows.size(), 2, 1);
	fShownEquipment = rows;
}


void
CommanderPanel::_ShowList(ListView* view, int formId, void (*draw)(void), int gap)
{
	OffscreenForm form(formId);
	draw();
	view->SetParagraphs(Paragraphs(form.Text(), gap));
}

}	// namespace


Panel*
CreateCommanderPanel()
{
	return new CommanderPanel();
}
