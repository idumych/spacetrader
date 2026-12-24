// The Market tab: the original's Buy Cargo, Sell Cargo and Average Prices
// screens in one table
#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "Game.h"

namespace {

enum Action { kBuy, kBuyMax, kSell, kSellAll };

class MarketPanel : public Panel {
public:
						MarketPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const { return BuyCargoString; }

private:
			BButton*	_Button(const char* label, Action action, int item);
			void		_Act(Action action, int item);

			BStringView*	fName[MAXTRADEITEM];
			BStringView*	fBuyPrice[MAXTRADEITEM];
			BStringView*	fAvailable[MAXTRADEITEM];
			BStringView*	fCargo[MAXTRADEITEM];
			BStringView*	fSellPrice[MAXTRADEITEM];
			BStringView*	fPaid[MAXTRADEITEM];
			BStringView*	fTarget[MAXTRADEITEM];
			BButton*	fBuy[MAXTRADEITEM];
			BButton*	fBuyMax[MAXTRADEITEM];
			BButton*	fSell[MAXTRADEITEM];
			BButton*	fSellAll[MAXTRADEITEM];
			BStringView*	fTargetHeading;
			BStringView*	fBays;
			BStringView*	fCash;
};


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


MarketPanel::MarketPanel()
	:
	Panel("Market")
{
	fTargetHeading = Heading("Target");
	fBays = Cell("", false);
	fCash = Cell("", true);

	BGridLayout* grid;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
			.Add(Heading("Goods", false), 0, 0)
			.Add(Heading("Price"), 1, 0)
			.Add(Heading("For sale"), 2, 0)
			.Add(Heading("In hold"), 5, 0)
			.Add(Heading("Offer"), 6, 0)
			.Add(Heading("Paid"), 9, 0)
			.Add(fTargetHeading, 10, 0)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fBays)
			.AddGlue()
			.Add(fCash)
		.End()
		.AddGlue();

	for (int i = 0; i < MAXTRADEITEM; i++) {
		int row = i + 1;
		fName[i] = Cell(Tradeitem[i].Name, false);
		fBuyPrice[i] = Cell();
		fAvailable[i] = Cell();
		fBuy[i] = _Button("Buy" B_UTF8_ELLIPSIS, kBuy, i);
		fBuyMax[i] = _Button("Max", kBuyMax, i);
		fCargo[i] = Cell();
		fSellPrice[i] = Cell();
		fSell[i] = _Button("Sell" B_UTF8_ELLIPSIS, kSell, i);
		fSellAll[i] = _Button("All", kSellAll, i);
		fPaid[i] = Cell();
		fTarget[i] = Cell();
		grid->AddView(fName[i], 0, row);
		grid->AddView(fBuyPrice[i], 1, row);
		grid->AddView(fAvailable[i], 2, row);
		grid->AddView(fBuy[i], 3, row);
		grid->AddView(fBuyMax[i], 4, row);
		grid->AddView(fCargo[i], 5, row);
		grid->AddView(fSellPrice[i], 6, row);
		grid->AddView(fSell[i], 7, row);
		grid->AddView(fSellAll[i], 8, row);
		grid->AddView(fPaid[i], 9, row);
		grid->AddView(fTarget[i], 10, row);
	}
}


BButton*
MarketPanel::_Button(const char* label, Action action, int item)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	BButton* button = new BButton(label, message);
	button->SetExplicitMaxSize(BSize(B_SIZE_UNSET, B_SIZE_UNSET));
	return button;
}


void
MarketPanel::AttachedToWindow()
{
	for (int i = 0; i < MAXTRADEITEM; i++) {
		fBuy[i]->SetTarget(this);
		fBuyMax[i]->SetTarget(this);
		fSell[i]->SetTarget(this);
		fSellAll[i]->SetTarget(this);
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
		case kBuyMax:
			BuyCargo(item, 999, true);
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
		case kSellAll:
			SellCargo(item, 999, SELLCARGO);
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

	for (int i = 0; i < MAXTRADEITEM && playing; i++) {
		bool forSale = BuyPrice[i] > 0;
		fBuyPrice[i]->SetText(forSale ? (std::to_string(BuyPrice[i]) + " cr.").c_str() : "not sold");
		fAvailable[i]->SetText(forSale ? std::to_string(CURSYSTEM.Qty[i]).c_str() : "");
		fBuy[i]->SetEnabled(forSale && CURSYSTEM.Qty[i] > 0);
		fBuyMax[i]->SetEnabled(forSale && CURSYSTEM.Qty[i] > 0);

		fCargo[i]->SetText(std::to_string(Ship.Cargo[i]).c_str());
		bool wanted = SellPrice[i] > 0;
		fSellPrice[i]->SetText(wanted ? (std::to_string(SellPrice[i]) + " cr.").c_str()
			: "not wanted");
		fSell[i]->SetLabel(wanted ? "Sell" B_UTF8_ELLIPSIS : "Dump" B_UTF8_ELLIPSIS);
		fSell[i]->SetEnabled(Ship.Cargo[i] > 0);
		fSellAll[i]->SetEnabled(wanted && Ship.Cargo[i] > 0);
		fPaid[i]->SetText(Ship.Cargo[i] > 0
			? (std::to_string(BuyingPrice[i] / Ship.Cargo[i]) + " cr.").c_str() : "");

		// What it sells for at the target (the original's Average Prices)
		std::string price;
		bool better = false;
		if (target) {
			long p = StandardPrice(i, warp.Size, warp.TechLevel, warp.Politics,
				warp.Visited ? warp.SpecialResources : -1);
			if (p > 0) {
				long difference = forSale ? p - BuyPrice[i] : p;
				price = (difference > 0 && forSale ? "+" : "") + std::to_string(difference) + " cr.";
				better = forSale && difference > 0 && CURSYSTEM.Qty[i] > 0;
			}
		}
		fTarget[i]->SetText(price.c_str());
		BFont font(better ? be_bold_font : be_plain_font);
		fName[i]->SetFont(&font);
		fName[i]->Invalidate();
	}

	SBufBays();
	fBays->SetText(playing ? (std::string("Cargo bays: ") + SBuf).c_str() : "");
	fCash->SetText(playing ? ("Cash: " + std::to_string(Credits) + " cr.").c_str() : "");
}

}	// namespace


Panel*
CreateMarketPanel()
{
	return new MarketPanel();
}
