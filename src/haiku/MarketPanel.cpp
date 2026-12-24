// The Market tab: the original's Buy Cargo, Sell Cargo and Average Prices
// screens in one glass table
#include <GradientLinear.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <SpaceLayoutItem.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

// The amount dialogs have the original's All and None buttons
enum Action { kBuy, kSell };


// The glass the table is on: a line between rows, and an amber wash on the
// rows with cargo in the hold
class MarketTable : public GlassView {
public:
	MarketTable()
		:
		GlassView("table")
	{
		for (int i = 0; i < MAXTRADEITEM; i++) {
			fRow[i] = NULL;
			fHeld[i] = false;
		}
	}

	void SetRow(int i, BView* first)
	{
		fRow[i] = first;
	}

	void SetHeld(int i, bool held)
	{
		if (held == fHeld[i])
			return;
		fHeld[i] = held;
		InvalidateSurface();
	}

	virtual void DrawSurface(BView* view, BRect updateRect)
	{
		GlassView::DrawSurface(view, updateRect);
		BRect bounds = Bounds();
		view->PushState();
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int i = 0; i < MAXTRADEITEM; i++) {
			if (fRow[i] == NULL)
				continue;
			BRect frame = fRow[i]->Frame();
			float gap = i + 1 < MAXTRADEITEM && fRow[i + 1] != NULL
				? (fRow[i + 1]->Frame().top - frame.bottom) / 2 : Px(4);
			float top = i > 0 && fRow[i - 1] != NULL
				? frame.top - (frame.top - fRow[i - 1]->Frame().bottom) / 2 : frame.top - gap;
			BRect row(bounds.left + Px(4), top, bounds.right - Px(4), frame.bottom + gap);
			if (fHeld[i]) {
				BGradientLinear wash(row.LeftTop(), row.RightTop());
				wash.AddColor(make_color(255, 180, 58, 30), 0);
				wash.AddColor(make_color(255, 180, 58, 8), 255);
				view->FillRect(row, wash);
			}
			if (i > 0) {
				view->SetHighColor(120, 170, 255, 22);
				view->StrokeLine(row.LeftTop(), row.RightTop());
			}
		}
		view->PopState();
	}

private:
	BView*	fRow[MAXTRADEITEM];
	bool	fHeld[MAXTRADEITEM];
};


class MarketPanel : public Panel {
public:
						MarketPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const { return BuyCargoString; }

private:
			Key*		_Key(const char* label, Action action, int item);
			void		_Act(Action action, int item);

			MarketTable*	fTable;
			Label*		fName[MAXTRADEITEM];
			Label*		fBuyPrice[MAXTRADEITEM];
			Label*		fAvailable[MAXTRADEITEM];
			Label*		fCargo[MAXTRADEITEM];
			Label*		fSellPrice[MAXTRADEITEM];
			Label*		fPaid[MAXTRADEITEM];
			Label*		fTarget[MAXTRADEITEM];
			Key*		fBuy[MAXTRADEITEM];
			Key*		fSell[MAXTRADEITEM];
			Label*		fTargetHeading;
			Label*		fBays;
			LedBarView*	fBayBar;
			SevenSegmentView*	fCash;
};


// A table cell, at least as wide as `widest` so the columns don't change
// width (and push the window wider) as the prices change
Label*
Cell(const char* widest, bool right = true, Style style = kStyleWhite, bool bold = true)
{
	Label* view = new Label("cell", "", style, bold);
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


std::string
CreditText(long amount)
{
	return std::to_string(amount) + " cr.";
}


MarketPanel::MarketPanel()
	:
	Panel("Market")
{
	fTargetHeading = Heading("Target");
	fTargetHeading->SetStyle(kStyleAmber);
	BFont font;
	fTargetHeading->GetFont(&font);
	fTargetHeading->SetExplicitMinSize(BSize(ceilf(font.StringWidth("+8888 cr.")), B_SIZE_UNSET));
	fBays = new Label("bays", "", kStyleEngraved);
	fBays->SetExplicitMinSize(BSize(Px(100), B_SIZE_UNSET));
	fBayBar = new LedBarView("bay bar", 15, 210, 16);
	fCash = new SevenSegmentView("cash", 6, kGreen, 26);
	Label* cashLabel = new Label("cash label", "Cash", kStyleEngraved);
	cashLabel->SetAlignment(B_ALIGN_RIGHT);
	cashLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	Label* cr = new Label("cr", "cr.", kStyleEngraved);
	BFont crFont(be_bold_font);
	crFont.SetSize(be_plain_font->Size() * 13 / 12);
	cr->SetFont(&crFont);

	fTable = new MarketTable();
	BGridLayout* grid;
	BLayoutBuilder::Grid<>(fTable, Px(5), Px(7))
		.GetLayout(&grid)
		.SetInsets(Px(8), Px(10), Px(8), Px(10))
		.Add(Heading("Goods", false), 0, 0)
		.Add(Heading("Price"), 1, 0)
		.Add(Heading("For sale"), 2, 0)
		.Add(Heading("In hold"), 4, 0)
		.Add(Heading("Offer"), 5, 0)
		.Add(Heading("Paid"), 7, 0)
		.Add(fTargetHeading, 8, 0);

	for (int i = 0; i < MAXTRADEITEM; i++) {
		int row = i + 1;
		fName[i] = Cell("Narcotics", false, kStyleText);
		fName[i]->SetText(Tradeitem[i].Name);
		fBuyPrice[i] = Cell("not sold ");
		fAvailable[i] = Cell("888");
		fBuy[i] = _Key("Buy" B_UTF8_ELLIPSIS, kBuy, i);
		fCargo[i] = Cell("888");
		fSellPrice[i] = Cell("not wanted");
		fSell[i] = _Key("Sell" B_UTF8_ELLIPSIS, kSell, i);
		fPaid[i] = Cell("8888 cr.", true, kStyleAmber);
		fTarget[i] = Cell("+8888 cr.");
		grid->AddView(fName[i], 0, row);
		grid->AddView(fBuyPrice[i], 1, row);
		grid->AddView(fAvailable[i], 2, row);
		grid->AddView(fBuy[i], 3, row);
		grid->AddView(fCargo[i], 4, row);
		grid->AddView(fSellPrice[i], 5, row);
		grid->AddView(fSell[i], 6, row);
		grid->AddView(fPaid[i], 7, row);
		grid->AddView(fTarget[i], 8, row);
		fTable->SetRow(i, fName[i]);
	}
	grid->SetColumnWeight(0, 1.2f);
	BLayoutItem* glue = BSpaceLayoutItem::CreateGlue();
	grid->AddItem(glue, 0, MAXTRADEITEM + 1, 9, 1);

	BLayoutBuilder::Group<>(this, B_VERTICAL, Px(10))
		.SetInsets(Px(14), Px(16), Px(14), Px(16))
		.Add(fTable, 1)
		.AddGroup(B_HORIZONTAL, Px(12))
			.AddGroup(B_VERTICAL, Px(4), 0)
				.Add(fBays)
				.Add(fBayBar)
			.End()
			.AddGlue()
			.AddGroup(B_VERTICAL, Px(4), 0)
				.Add(cashLabel)
				.AddGroup(B_HORIZONTAL, Px(6))
					.Add(fCash)
					.Add(cr)
				.End()
			.End()
		.End();
}


Key*
MarketPanel::_Key(const char* label, Action action, int item)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	Key* key = new Key(label, message, action == kBuy ? kKeyGreen : kKeyAmber);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 11.5f / 12);
	key->SetFont(&font);
	// As wide as "Dump…", the widest label it gets, and no wider
	key->SetExplicitSize(BSize(ceilf(font.StringWidth("Dump" B_UTF8_ELLIPSIS) + Px(18)),
		ceilf(Px(26))));
	return key;
}


void
MarketPanel::AttachedToWindow()
{
	Panel::AttachedToWindow();
	for (int i = 0; i < MAXTRADEITEM; i++) {
		fBuy[i]->SetTarget(this);
		fSell[i]->SetTarget(this);
	}
	UpdateFromGame();
}


void
MarketPanel::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton) {
		_Act((Action)message->GetInt32("action", 0), message->GetInt32("item", 0));
		Window()->PostMessage(kMsgUpdate);
		return;
	}
	Panel::MessageReceived(message);
}


// The original's BuyCargoFormHandleEvent and SellCargoFormHandleEvent
void
MarketPanel::_Act(Action action, int item)
{
	CoreLocker lock(gCoreLock);
	int amount;
	switch (action) {
		case kBuy:
			amount = GetAmountToBuy(item);
			if (amount > 0)
				BuyCargo(item, amount, true);
			break;
		case kSell:
			if (Ship.Cargo[item] <= 0) {
				FrmAlert(SellPrice[item] > 0 ? NothingForSaleAlert : NothingToDumpAlert);
				break;
			}
			if (SellPrice[item] <= 0) {
				// Nobody buys it here: dump it, for a fee
				amount = GetAmountToSell(item, DUMPCARGO);
				if (amount > 0)
					SellCargo(item, amount, DUMPCARGO);
				break;
			}
			amount = GetAmountToSell(item, SELLCARGO);
			if (amount > 0)
				SellCargo(item, amount, SELLCARGO);
			break;
	}
}


void
MarketPanel::UpdateFromGame()
{
	bool playing = NameCommander[0] != '\0' && CurForm != MainForm;
	bool target = playing && WarpSystem >= 0 && WarpSystem != COMMANDER.CurSystem;
	const SOLARSYSTEM& warp = SolarSystem[target ? WarpSystem : 0];
	std::string heading = target ? SolarSystemName[warp.NameIndex] : "Target";
	fTargetHeading->SetText(heading.c_str());
	fTargetHeading->SetStyle(target ? kStyleAmber : kStyleHeading);

	for (int i = 0; i < MAXTRADEITEM && playing; i++) {
		bool forSale = BuyPrice[i] > 0;
		fBuyPrice[i]->SetText(forSale ? CreditText(BuyPrice[i]).c_str() : "not sold");
		fBuyPrice[i]->SetStyle(forSale ? kStyleAmber : kStyleDim);
		fAvailable[i]->SetText(forSale ? std::to_string(CURSYSTEM.Qty[i]).c_str() : "");
		fBuy[i]->SetEnabled(forSale && CURSYSTEM.Qty[i] > 0);

		bool held = Ship.Cargo[i] > 0;
		fCargo[i]->SetText(std::to_string(Ship.Cargo[i]).c_str());
		fCargo[i]->SetStyle(held ? kStyleAmber : kStyleWhite);
		bool wanted = SellPrice[i] > 0;
		fSellPrice[i]->SetText(wanted ? CreditText(SellPrice[i]).c_str() : "not wanted");
		fSellPrice[i]->SetStyle(wanted ? kStyleCyan : kStyleDim);
		fSell[i]->SetLabel(wanted ? "Sell" B_UTF8_ELLIPSIS : "Dump" B_UTF8_ELLIPSIS);
		fSell[i]->SetKeyColor(wanted ? kKeyAmber : kKeyRed);
		fSell[i]->SetEnabled(held);
		fPaid[i]->SetText(held ? CreditText(BuyingPrice[i] / Ship.Cargo[i]).c_str() : "");

		// What it sells for at the target (the original's Average Prices)
		std::string price;
		Style style = kStyleWhite;
		bool better = false;
		if (target) {
			long p = StandardPrice(i, warp.Size, warp.TechLevel, warp.Politics,
				warp.Visited ? warp.SpecialResources : -1);
			if (p > 0) {
				long difference = forSale ? p - BuyPrice[i] : p;
				price = (difference > 0 && forSale ? "+" : "") + CreditText(difference);
				if (forSale)
					style = difference > 0 ? kStyleGreen : difference < 0 ? kStyleRed : kStyleWhite;
				better = forSale && difference > 0 && CURSYSTEM.Qty[i] > 0;
			}
		}
		fTarget[i]->SetText(price.c_str());
		fTarget[i]->SetStyle(style);
		// A good buy for the target is in bold, what's in the hold in amber
		fName[i]->SetStyle(held ? kStyleAmber : better ? kStyleWhite : kStyleText);
		fTable->SetHeld(i, held);
	}

	SBufBays();
	fBays->SetText(playing ? (std::string("Cargo bays: ") + SBuf).c_str() : "");
	if (playing) {
		int bays = TotalCargoBays();
		fBayBar->SetLevel(bays, std::min(FilledCargoBays(), bays), &kAmber);
		fCash->SetValue(Credits);
	}
}

}	// namespace


Panel*
CreateMarketPanel()
{
	return new MarketPanel();
}
