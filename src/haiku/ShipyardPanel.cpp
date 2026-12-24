// The Shipyard tab: the original's Ship Yard, Buy Ship, Ship Information,
// Buy Equipment and Sell Equipment screens, as pages of one tab
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <SpaceLayoutItem.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "ShipArt.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

enum Page { kPageService, kPageShips, kPageBuyEquipment, kPageSellEquipment, kPageCount };

enum Action {
	kBuyFuel, kFillTank, kRepair, kFullRepair, kShowShips, kEscapePod,
	kShipInfo, kBuyShip, kBuyEquipment, kSellEquipment, kTribbles
};

const int kEquipmentTypes = MAXWEAPONTYPE + MAXSHIELDTYPE + MAXGADGETTYPE;
const int kEquipmentSlots = MAXWEAPON + MAXSHIELD + MAXGADGET;


Label*
Cell(const char* text = "", bool right = true, Style style = kStyleWhite, bool bold = false)
{
	Label* view = new Label("cell", text, style, bold);
	view->SetAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT);
	view->SetExplicitAlignment(BAlignment(right ? B_ALIGN_RIGHT : B_ALIGN_LEFT,
		B_ALIGN_VERTICAL_CENTER));
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return view;
}


// A cell at least as wide as `widest`, so the columns keep their width
Label*
FixedCell(const char* widest, bool right = true, Style style = kStyleWhite, bool bold = true)
{
	Label* view = Cell("", right, style, bold);
	BFont font;
	view->GetFont(&font);
	view->SetExplicitMinSize(BSize(ceilf(font.StringWidth(widest)), B_SIZE_UNSET));
	return view;
}


// A line of text in an inset: it takes the inset's width but doesn't ask for it
Label*
Line(Style style = kStyleText)
{
	Label* view = Cell("", false, style);
	view->SetExplicitMinSize(BSize(Px(60), B_SIZE_UNSET));
	return view;
}


Label*
Heading(const char* text, bool right = false)
{
	Label* view = Cell(text, right, kStyleHeading);
	return view;
}


// A section heading in a table: amber, bold
Label*
Section(const char* text)
{
	return Cell(text, false, kStyleAmber, true);
}


// Cash, as on the original's screens: a readout with a label
BView*
CashReadout(SevenSegmentView* readout, bool stacked)
{
	Label* label = new Label("cash label", "Cash", kStyleEngraved);
	Label* cr = new Label("cr", "cr.", kStyleEngraved);
	BView* view = new ClearView("cash");
	if (stacked) {
		label->SetAlignment(B_ALIGN_CENTER);
		cr->SetAlignment(B_ALIGN_CENTER);
		label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		cr->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		BLayoutBuilder::Group<>(view, B_VERTICAL, Px(6))
			.AddGlue()
			.Add(label)
			.AddGroup(B_HORIZONTAL, 0)
				.AddGlue()
				.Add(readout)
				.AddGlue()
			.End()
			.Add(cr)
			.AddGlue();
	} else {
		BLayoutBuilder::Group<>(view, B_HORIZONTAL, Px(6))
			.AddGlue()
			.Add(label)
			.Add(readout)
			.Add(cr);
	}
	return view;
}


std::string
CreditText(long amount)
{
	return std::to_string(amount) + " cr.";
}


std::string
Multiples(long count, const char* word)
{
	return std::to_string(count) + " " + word + (count == 1 ? "" : "s");
}


void
SetVisible(BView* view, bool visible)
{
	if (visible && view->IsHidden(view))
		view->Show();
	else if (!visible && !view->IsHidden(view))
		view->Hide();
}


// What DetermineShipPrices() would set, without changing the game's state
long
ShipPriceFor(int type)
{
	if (Shiptype[type].MinTechLevel > CURSYSTEM.TechLevel)
		return 0;
	long price = BASESHIPPRICE(type) - CurrentShipPrice(false);
	return price == 0 ? 1 : price;
}


long
EquipmentPrice(int i)
{
	if (i < MAXWEAPONTYPE)
		return BASEWEAPONPRICE(i);
	if (i < MAXWEAPONTYPE + MAXSHIELDTYPE)
		return BASESHIELDPRICE(i - MAXWEAPONTYPE);
	return BASEGADGETPRICE(i - MAXWEAPONTYPE - MAXSHIELDTYPE);
}


const char*
EquipmentName(int i)
{
	if (i < MAXWEAPONTYPE)
		return Weapontype[i].Name;
	if (i < MAXWEAPONTYPE + MAXSHIELDTYPE)
		return Shieldtype[i - MAXWEAPONTYPE].Name;
	return Gadgettype[i - MAXWEAPONTYPE - MAXSHIELDTYPE].Name;
}


// A ship as a hologram on the projector
class ShipHologram : public HologramView {
public:
	ShipHologram(ShipColors colors, BHandler* drawn = NULL)
		:
		HologramView("ship"),
		fType(0),
		fColors(colors),
		fDrawn(drawn)
	{
	}

	void SetType(int type)
	{
		if (type != fType) {
			fType = type;
			Invalidate();
		}
	}

	virtual void DrawContent(BRect frame)
	{
		// Your own ship shows its damage, as on the Commander tab
		float damage = 0;
		if (fColors == kShipCommander && GetHullStrength() > 0)
			damage = std::max(0.0f, 1.0f - (float)Ship.Hull / GetHullStrength());
		DrawShip(this, frame, fType, fColors, false, damage);
		// The original warned about tribbles when the Buy Ship screen was drawn
		if (fDrawn != NULL && Ship.Tribbles > 0 && !TribbleMessage) {
			BMessage message(kMsgPanelButton);
			message.AddInt32("action", kTribbles);
			BMessenger(fDrawn).SendMessage(&message);
		}
	}

private:
	int fType;
	ShipColors fColors;
	BHandler* fDrawn;
};


// The Hull inset, with its dial in the top right corner (drawn on the
// inset, so the text below can take the inset's whole width)
class HullInset : public InsetView {
public:
	HullInset()
		:
		InsetView("hull", "Hull"),
		fValue(1)
	{
	}

	void SetValue(float value, const char* readout)
	{
		if (value == fValue && fReadout == readout)
			return;
		fValue = value;
		fReadout = readout;
		InvalidateSurface();
	}

	virtual void DrawSurface(BView* view, BRect updateRect)
	{
		InsetView::DrawSurface(view, updateRect);
		float size = Px(64);
		BRect dial(Bounds().right - Px(10) - size, Px(8), Bounds().right - Px(10), Px(8) + size);
		DrawDial(view, dial, fValue, "Hull", fReadout.c_str());
	}

private:
	float fValue;
	std::string fReadout;
};


class ShipyardPanel : public Panel {
public:
						ShipyardPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const;
	virtual	void		ShowSubScreen(int formId);

private:
			Key*		_Key(const char* label, Action action, int item = 0,
							KeyColor color = kKeyAmber);
			BView*		_Page(const char* name);
			BView*		_ServicePage();
			BView*		_ShipsPage();
			BView*		_BuyEquipmentPage();
			BView*		_SellEquipmentPage();
			void		_UpdateService();
			void		_UpdateShips();
			void		_UpdateEquipment();

			void		_Act(Action action, int item);
			void		_BuyShip(int type);
			void		_BuyEquipment(int i);
			void		_SellEquipment(int slot);

			SelectorView*	fPages;
			BList		fButtons;
			SevenSegmentView*	fCash[kPageCount];

			// Ship yard
			ShipHologram*	fOwnShip;
			InsetView*	fFuelInset;
			HullInset*	fHullInset;
			InsetView*	fShipsInset;
			InsetView*	fPodInset;
			LedBarView*	fFuelBar;
			Label*		fFuel;
			Label*		fFuelCost;
			Label*		fHull;
			Label*		fRepairCost;
			Label*		fNewShips;
			Label*		fPod;
			Key*		fBuyFuel;
			Key*		fFillTank;
			Key*		fRepair;
			Key*		fFullRepair;
			Key*		fShowShips;
			Key*		fBuyPod;

			// Buy ship, ship information
			Label*		fShipName[MAXSHIPTYPE];
			Label*		fShipPrice[MAXSHIPTYPE];
			Key*		fBuyShip[MAXSHIPTYPE];
			ShipHologram*	fInfoShip;
			InsetView*	fInfoBox;
			Label*		fInfoSize;
			Label*		fInfoBays;
			Label*		fInfoRange;
			Label*		fInfoHull;
			Label*		fInfoWeapons;
			Label*		fInfoShields;
			Label*		fInfoGadgets;
			Label*		fInfoCrew;

			// Buy equipment
			Label*		fEquipmentPrice[kEquipmentTypes];
			Key*		fBuyEquipment[kEquipmentTypes];
			Label*		fSlots[3];

			// Sell equipment
			Label*		fNone[3];
			Label*		fSlotName[kEquipmentSlots];
			Label*		fSlotPrice[kEquipmentSlots];
			Key*		fSell[kEquipmentSlots];
};


ShipyardPanel::ShipyardPanel()
	:
	Panel("Shipyard")
{
	for (int i = 0; i < kPageCount; i++)
		fCash[i] = new SevenSegmentView("cash", 6, kGreen, i == kPageService ? 24 : 20);
	fPages = new SelectorView("pages", true);
	fPages->AddTab("Ship yard", _ServicePage());
	fPages->AddTab("Ships", _ShipsPage());
	fPages->AddTab("Buy equipment", _BuyEquipmentPage());
	fPages->AddTab("Sell equipment", _SellEquipmentPage());

	BLayoutBuilder::Group<>(this, B_VERTICAL, Px(10))
		.SetInsets(Px(14), Px(14), Px(14), Px(17))
		.Add(fPages)
		.Add(fPages->Pages(), 1);
}


Key*
ShipyardPanel::_Key(const char* label, Action action, int item, KeyColor color)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	Key* key = new Key(label, message, color);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 11.5f / 12);
	key->SetFont(&font);
	fButtons.AddItem(key);
	return key;
}


BView*
ShipyardPanel::_Page(const char* name)
{
	BView* page = new ClearView(name);
	return page;
}


BView*
ShipyardPanel::_ServicePage()
{
	BView* page = _Page("Ship yard");
	fOwnShip = new ShipHologram(kShipCommander);
	fFuelBar = new LedBarView("fuel", 14, 206, 12);
	fFuel = Line();
	fFuelCost = Line(kStyleSoft);
	fHull = Line();
	fRepairCost = Line(kStyleSoft);
	fNewShips = Line();
	fPod = Line();
	fBuyFuel = _Key("Buy fuel" B_UTF8_ELLIPSIS, kBuyFuel);
	fFillTank = _Key("Fill tank", kFillTank);
	fRepair = _Key("Repair" B_UTF8_ELLIPSIS, kRepair);
	fFullRepair = _Key("Full repair", kFullRepair);
	fShowShips = _Key("Buy new ship", kShowShips, 0, kKeyBlue);
	fBuyPod = _Key("Buy escape pod", kEscapePod, 0, kKeyGreen);
	Key* keys[] = { fBuyFuel, fFillTank, fRepair, fFullRepair, fShowShips, fBuyPod };
	for (Key* key : keys)
		key->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));

	InsetView* cash = new InsetView("cash inset");
	BLayoutBuilder::Group<>(cash, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(CashReadout(fCash[kPageService], true));

	fFuelInset = new InsetView("fuel inset", "Fuel");
	BLayoutBuilder::Group<>(fFuelInset, B_VERTICAL, Px(4))
		.SetInsets(Px(14), fFuelInset->TitleHeight(), Px(14), Px(12))
		.AddGroup(B_HORIZONTAL, 0)
			.Add(fFuelBar)
			.AddGlue()
		.End()
		.AddStrut(Px(2))
		.Add(fFuel)
		.Add(fFuelCost)
		.AddGlue()
		.AddGroup(B_HORIZONTAL, Px(8))
			.Add(fBuyFuel)
			.Add(fFillTank)
		.End();

	fHullInset = new HullInset();
	BLayoutBuilder::Group<>(fHullInset, B_VERTICAL, Px(4))
		.SetInsets(Px(14), fHullInset->TitleHeight() + Px(12), Px(14), Px(12))
		.Add(fHull)
		.Add(fRepairCost)
		.AddGlue()
		.AddGroup(B_HORIZONTAL, Px(8))
			.Add(fRepair)
			.Add(fFullRepair)
		.End();

	fShipsInset = new InsetView("ships inset", "Ships");
	BLayoutBuilder::Group<>(fShipsInset, B_VERTICAL, Px(4))
		.SetInsets(Px(14), fShipsInset->TitleHeight(), Px(14), Px(12))
		.Add(fNewShips)
		.AddGlue()
		.Add(fShowShips);

	fPodInset = new InsetView("pod inset", "Escape pod");
	BLayoutBuilder::Group<>(fPodInset, B_VERTICAL, Px(4))
		.SetInsets(Px(14), fPodInset->TitleHeight(), Px(14), Px(12))
		.Add(fPod)
		.AddGlue()
		.Add(fBuyPod);

	BLayoutBuilder::Group<>(page, B_VERTICAL, Px(12))
		.AddGroup(B_HORIZONTAL, Px(12), 0)
			.Add(fOwnShip, 2)
			.Add(cash, 1)
		.End()
		.AddGrid(Px(12), Px(12), 1)
			.Add(fFuelInset, 0, 0)
			.Add(fHullInset, 1, 0)
			.Add(fShipsInset, 0, 1)
			.Add(fPodInset, 1, 1)
			.SetColumnWeight(0, 1)
			.SetColumnWeight(1, 1)
		.End();
	return page;
}


BView*
ShipyardPanel::_ShipsPage()
{
	BView* page = _Page("Ships");
	fInfoShip = new ShipHologram(kShipNeutral, this);
	fInfoShip->SetExplicitMinSize(BSize(Px(180), Px(100)));
	fInfoBox = new InsetView("info", "Ship");
	fInfoSize = Cell();
	fInfoBays = Cell();
	fInfoRange = Cell();
	fInfoHull = Cell();
	fInfoWeapons = Cell();
	fInfoShields = Cell();
	fInfoGadgets = Cell();
	fInfoCrew = Cell();

	BLayoutBuilder::Group<>(fInfoBox, B_VERTICAL, Px(8))
		.SetInsets(Px(12), fInfoBox->TitleHeight(), Px(12), Px(12))
		.Add(fInfoShip)
		.AddGrid(Px(8), Px(2))
			.Add(Cell("Size:", false, kStyleSoft), 0, 0)
			.Add(fInfoSize, 1, 0)
			.Add(Cell("Cargo bays:", false, kStyleSoft), 0, 1)
			.Add(fInfoBays, 1, 1)
			.Add(Cell("Range:", false, kStyleSoft), 0, 2)
			.Add(fInfoRange, 1, 2)
			.Add(Cell("Hull strength:", false, kStyleSoft), 0, 3)
			.Add(fInfoHull, 1, 3)
			.Add(Cell("Weapon slots:", false, kStyleSoft), 0, 4)
			.Add(fInfoWeapons, 1, 4)
			.Add(Cell("Shield slots:", false, kStyleSoft), 0, 5)
			.Add(fInfoShields, 1, 5)
			.Add(Cell("Gadget slots:", false, kStyleSoft), 0, 6)
			.Add(fInfoGadgets, 1, 6)
			.Add(Cell("Crew quarters:", false, kStyleSoft), 0, 7)
			.Add(fInfoCrew, 1, 7)
		.End()
		.AddGlue()
		.Add(CashReadout(fCash[kPageShips], false));

	GlassView* table = new GlassView("ships");
	BGridLayout* grid;
	BLayoutBuilder::Grid<>(table, Px(6), Px(4))
		.GetLayout(&grid)
		.SetInsets(Px(10), Px(10), Px(10), Px(10))
		.Add(Heading("Ship"), 0, 0)
		.Add(Heading("Price", true), 1, 0);
	for (int i = 0; i < MAXSHIPTYPE; i++) {
		fShipName[i] = FixedCell("Grasshopper", false, kStyleText);
		fShipName[i]->SetText(Shiptype[i].Name);
		fShipPrice[i] = FixedCell("-888888 cr.");
		fBuyShip[i] = _Key("Buy", kBuyShip, i, kKeyGreen);
		grid->AddView(fShipName[i], 0, i + 1);
		grid->AddView(fShipPrice[i], 1, i + 1);
		grid->AddView(_Key("Info", kShipInfo, i, kKeyBlue), 2, i + 1);
		grid->AddView(fBuyShip[i], 3, i + 1);
	}
	grid->AddItem(BSpaceLayoutItem::CreateGlue(), 0, MAXSHIPTYPE + 1, 4, 1);

	BLayoutBuilder::Group<>(page, B_HORIZONTAL, Px(12))
		.Add(table, 3)
		.Add(fInfoBox, 2);
	return page;
}


BView*
ShipyardPanel::_BuyEquipmentPage()
{
	BView* page = _Page("Buy equipment");
	// Weapons and shields on one glass, gadgets on another
	GlassView* tables[2] = { new GlassView("weapons"), new GlassView("gadgets") };
	BGridLayout* grids[2];
	for (int t = 0; t < 2; t++) {
		BLayoutBuilder::Grid<>(tables[t], Px(6), Px(4))
			.GetLayout(&grids[t])
			.SetInsets(Px(10), Px(10), Px(10), Px(10));
	}

	const char* sections[] = { "Weapons", "Shields", "Gadgets" };
	int rows[2] = { 0, 0 };
	for (int i = 0; i < kEquipmentTypes; i++) {
		int section = i < MAXWEAPONTYPE ? 0 : (i < MAXWEAPONTYPE + MAXSHIELDTYPE ? 1 : 2);
		int t = section == 2 ? 1 : 0;
		BGridLayout* grid = grids[t];
		int& row = rows[t];
		if (i == 0 || i == MAXWEAPONTYPE || i == MAXWEAPONTYPE + MAXSHIELDTYPE) {
			if (row > 0)
				grid->AddItem(BSpaceLayoutItem::CreateVerticalStrut(Px(6)), 0, row++);
			fSlots[section] = Cell("", true, kStyleSoft);
			grid->AddView(Section(sections[section]), 0, row);
			grid->AddView(fSlots[section], 1, row++, 2);
		}
		fEquipmentPrice[i] = FixedCell("88888 cr.", true, kStyleAmber);
		fBuyEquipment[i] = _Key("Buy", kBuyEquipment, i, kKeyGreen);
		grid->AddView(Cell(EquipmentName(i), false, kStyleText, true), 0, row);
		grid->AddView(fEquipmentPrice[i], 1, row);
		grid->AddView(fBuyEquipment[i], 2, row++);
	}
	for (int t = 0; t < 2; t++) {
		grids[t]->AddItem(BSpaceLayoutItem::CreateGlue(), 0, rows[t], 3, 1);
		grids[t]->SetColumnWeight(0, 1);
	}

	BLayoutBuilder::Group<>(page, B_VERTICAL, Px(10))
		.AddGroup(B_HORIZONTAL, Px(12), 1)
			.Add(tables[0])
			.Add(tables[1])
		.End()
		.Add(CashReadout(fCash[kPageBuyEquipment], false));
	return page;
}


BView*
ShipyardPanel::_SellEquipmentPage()
{
	BView* page = _Page("Sell equipment");
	GlassView* tables[2] = { new GlassView("weapons"), new GlassView("gadgets") };
	BGridLayout* grids[2];
	for (int t = 0; t < 2; t++) {
		BLayoutBuilder::Grid<>(tables[t], Px(6), Px(4))
			.GetLayout(&grids[t])
			.SetInsets(Px(10), Px(10), Px(10), Px(10));
	}

	const char* sections[] = { "Weapons", "Shields", "Gadgets" };
	const char* none[] = { "No weapons", "No shields", "No gadgets" };
	int rows[2] = { 0, 0 };
	for (int i = 0; i < kEquipmentSlots; i++) {
		int section = i < MAXWEAPON ? 0 : (i < MAXWEAPON + MAXSHIELD ? 1 : 2);
		int t = section == 2 ? 1 : 0;
		BGridLayout* grid = grids[t];
		int& row = rows[t];
		if (i == 0 || i == MAXWEAPON || i == MAXWEAPON + MAXSHIELD) {
			if (row > 0)
				grid->AddItem(BSpaceLayoutItem::CreateVerticalStrut(Px(6)), 0, row++);
			fNone[section] = Cell(none[section], false, kStyleDim);
			grid->AddView(Section(sections[section]), 0, row++, 3);
			grid->AddView(fNone[section], 0, row++, 3);
		}
		fSlotName[i] = FixedCell("Reflective shield", false, kStyleText);
		fSlotPrice[i] = FixedCell("88888 cr.", true, kStyleCyan);
		fSell[i] = _Key("Sell", kSellEquipment, i, kKeyAmber);
		grid->AddView(fSlotName[i], 0, row);
		grid->AddView(fSlotPrice[i], 1, row);
		grid->AddView(fSell[i], 2, row++);
	}
	for (int t = 0; t < 2; t++) {
		grids[t]->AddItem(BSpaceLayoutItem::CreateGlue(), 0, rows[t], 3, 1);
		grids[t]->SetColumnWeight(0, 1);
	}

	BLayoutBuilder::Group<>(page, B_VERTICAL, Px(10))
		.AddGroup(B_HORIZONTAL, Px(12), 1)
			.Add(tables[0])
			.Add(tables[1])
		.End()
		.Add(CashReadout(fCash[kPageSellEquipment], false));
	return page;
}


void
ShipyardPanel::AttachedToWindow()
{
	Panel::AttachedToWindow();
	for (int32 i = 0; i < fButtons.CountItems(); i++)
		static_cast<BButton*>(fButtons.ItemAt(i))->SetTarget(this);
	UpdateFromGame();
}


int
ShipyardPanel::HelpString() const
{
	switch (fPages->Selection()) {
		case kPageShips:
			return BuyShipString;
		case kPageBuyEquipment:
			return BuyEquipmentString;
		case kPageSellEquipment:
			return SellEquipmentString;
	}
	return ShipYardString;
}


void
ShipyardPanel::ShowSubScreen(int formId)
{
	switch (formId) {
		case ShipYardForm:
			fPages->Select(kPageService);
			break;
		case BuyShipForm:
		case ShiptypeInfoForm:
			fPages->Select(kPageShips);
			break;
		case BuyEquipmentForm:
			fPages->Select(kPageBuyEquipment);
			break;
		case SellEquipmentForm:
			fPages->Select(kPageSellEquipment);
			break;
	}
}


void
ShipyardPanel::MessageReceived(BMessage* message)
{
	if (message->what == kMsgPanelButton) {
		_Act((Action)message->GetInt32("action", 0), message->GetInt32("item", 0));
		Window()->PostMessage(kMsgUpdate);
		return;
	}
	Panel::MessageReceived(message);
}


// The original's ShipYardFormHandleEvent, and the Info buttons of
// BuyShipFormHandleEvent
void
ShipyardPanel::_Act(Action action, int item)
{
	if (action == kShowShips) {
		fPages->Select(kPageShips);
		return;
	}

	CoreLocker lock(gCoreLock);
	int amount;
	switch (action) {
		case kBuyFuel:
			amount = GetAmountForFuel();
			if (amount > 0)
				BuyFuel(amount);
			break;
		case kFillTank:
			BuyFuel(999);
			break;
		case kRepair:
			amount = GetAmountForRepairs();
			if (amount > 0)
				BuyRepairs(amount);
			break;
		case kFullRepair:
			BuyRepairs(9999);
			break;
		case kEscapePod:
			if (FrmAlert(BuyEscapePodAlert) == BuyEscapePodYes) {
				Credits -= 2000;
				EscapePod = true;
			}
			break;
		case kShipInfo:
			SelectedShipType = item;
			break;
		case kBuyShip:
			_BuyShip(item);
			break;
		case kBuyEquipment:
			_BuyEquipment(item);
			break;
		case kSellEquipment:
			_SellEquipment(item);
			break;
		case kTribbles:
			// From DrawBuyShipForm
			if (Ship.Tribbles > 0 && !TribbleMessage) {
				TribbleMessage = true;
				FrmAlert(ShipNotWorthMuchAlert);
			}
			break;
		default:
			break;
	}
}


// The Buy buttons of the original's BuyShipFormHandleEvent
void
ShipyardPanel::_BuyShip(int type)
{
	DetermineShipPrices();
	const SHIPTYPE& newShip = Shiptype[type];

	int crew = 0;
	for (int i = 0; i < MAXCREW; ++i)
		if (Ship.Crew[i] >= 0)
			++crew;

	if (ShipPrice[type] == 0) {
		FrmAlert(ShipNotAvailableAlert);
		return;
	}
	if (ShipPrice[type] > 0 && Debt > 0) {
		FrmAlert(YoureInDebtAlert);
		return;
	}
	if (ShipPrice[type] > ToSpend()) {
		FrmAlert(CantBuyShipAlert);
		return;
	}
	if (JarekStatus == 1 && newShip.CrewQuarters < 2) {
		FrmCustomAlert(PassengerNeedsQuartersAlert, "Ambassador Jarek", NULL, NULL);
		return;
	}
	if (WildStatus == 1 && newShip.CrewQuarters < 2) {
		FrmCustomAlert(PassengerNeedsQuartersAlert, "Jonathan Wild", NULL, NULL);
		return;
	}
	if (ReactorStatus > 0 && ReactorStatus < 21) {
		FrmAlert(CantSellShipWithReactorAlert);
		return;
	}

	long extra = 0;
	bool hasLightning = false, hasCompactor = false, hasMorganLaser = false;
	bool addLightning = false, addCompactor = false, addMorganLaser = false;

	if (HasShield(&Ship, LIGHTNINGSHIELD)) {
		if (newShip.ShieldSlots == 0) {
			FrmCustomAlert(CantTransferSlotAlert, newShip.Name, "Lightning Shield",
				"Shield");
		}
		hasLightning = true;
		extra += 30000;
	}
	if (HasGadget(&Ship, FUELCOMPACTOR)) {
		if (newShip.GadgetSlots == 0) {
			FrmCustomAlert(CantTransferSlotAlert, newShip.Name, "Fuel Compactor",
				"Gadget");
		}
		hasCompactor = true;
		extra += 20000;
	}
	if (HasWeapon(&Ship, MORGANLASERWEAPON, true)) {
		if (newShip.WeaponSlots == 0) {
			FrmCustomAlert(CantTransferSlotAlert, newShip.Name, "Morgan's Laser",
				"Weapon");
		}
		extra += 33333;
		hasMorganLaser = true;
	}

	if (ShipPrice[type] + extra > ToSpend())
		FrmAlert(CantBuyShipWithEquipmentAlert);

	extra = 0;
	if (hasLightning && newShip.ShieldSlots > 0) {
		if (ShipPrice[type] + extra <= ToSpend()) {
			if (FrmAlert(TransferLightningShieldAlert) == 0) {
				addLightning = true;
				extra += 30000;
			}
		} else
			FrmCustomAlert(CantTransferAlert, "Lightning Shield", NULL, NULL);
	}
	if (hasCompactor && newShip.GadgetSlots > 0) {
		if (ShipPrice[type] + extra <= ToSpend()) {
			if (FrmAlert(TransferFuelCompactorAlert) == 0) {
				addCompactor = true;
				extra += 20000;
			}
		} else
			FrmCustomAlert(CantTransferAlert, "Fuel Compactor", NULL, NULL);
	}
	if (hasMorganLaser && newShip.WeaponSlots > 0) {
		if (ShipPrice[type] + extra <= ToSpend()) {
			if (FrmAlert(TransferMorganLaserAlert) == 0) {
				addMorganLaser = true;
				extra += 33333;
			}
		} else
			FrmCustomAlert(CantTransferAlert, "Morgan's Laser", NULL, NULL);
	}

	if (crew > newShip.CrewQuarters) {
		FrmAlert(TooManyCrewmembersAlert);
		return;
	}

	const char* end = addCompactor || addLightning || addMorganLaser
		? ", and transfer your unique equipment to the new ship?" : "?";
	if (FrmCustomAlert(TradeShipAlert, Shiptype[Ship.Type].Name, newShip.Name, end)
			!= TradeShipYes)
		return;

	BuyShip(type);
	Credits -= extra;
	if (addCompactor)
		Ship.Gadget[0] = FUELCOMPACTOR;
	if (addLightning)
		Ship.Shield[0] = LIGHTNINGSHIELD;
	if (addMorganLaser)
		Ship.Weapon[0] = MORGANLASERWEAPON;
	Ship.Tribbles = 0;
}


// The original's BuyEquipmentFormHandleEvent
void
ShipyardPanel::_BuyEquipment(int i)
{
	if (i < MAXWEAPONTYPE) {
		BuyItem(Shiptype[Ship.Type].WeaponSlots, Ship.Weapon, BASEWEAPONPRICE(i),
			Weapontype[i].Name, i);
	} else if (i < MAXWEAPONTYPE + MAXSHIELDTYPE) {
		int shield = i - MAXWEAPONTYPE;
		BuyItem(Shiptype[Ship.Type].ShieldSlots, Ship.Shield, BASESHIELDPRICE(shield),
			Shieldtype[shield].Name, shield);
	} else {
		int gadget = i - MAXWEAPONTYPE - MAXSHIELDTYPE;
		if (HasGadget(&Ship, gadget) && gadget != EXTRABAYS)
			FrmAlert(NoMoreOfItemAlert);
		else {
			BuyItem(Shiptype[Ship.Type].GadgetSlots, Ship.Gadget, BASEGADGETPRICE(gadget),
				Gadgettype[gadget].Name, gadget);
		}
	}
}


// The original's SellEquipmentFormHandleEvent
void
ShipyardPanel::_SellEquipment(int slot)
{
	if (FrmAlert(SellItemAlert) != SellItemYes)
		return;

	if (slot < MAXWEAPON) {
		Credits += WEAPONSELLPRICE(slot);
		for (int i = slot + 1; i < MAXWEAPON; ++i)
			Ship.Weapon[i - 1] = Ship.Weapon[i];
		Ship.Weapon[MAXWEAPON - 1] = -1;
	} else if (slot < MAXWEAPON + MAXSHIELD) {
		slot -= MAXWEAPON;
		Credits += SHIELDSELLPRICE(slot);
		for (int i = slot + 1; i < MAXSHIELD; ++i) {
			Ship.Shield[i - 1] = Ship.Shield[i];
			Ship.ShieldStrength[i - 1] = Ship.ShieldStrength[i];
		}
		Ship.Shield[MAXSHIELD - 1] = -1;
		Ship.ShieldStrength[MAXSHIELD - 1] = 0;
	} else {
		slot -= MAXWEAPON + MAXSHIELD;
		if (Ship.Gadget[slot] == EXTRABAYS && FilledCargoBays() > TotalCargoBays() - 5) {
			FrmAlert(CargoBaysFullAlert);
			return;
		}
		Credits += GADGETSELLPRICE(slot);
		for (int i = slot + 1; i < MAXGADGET; ++i)
			Ship.Gadget[i - 1] = Ship.Gadget[i];
		Ship.Gadget[MAXGADGET - 1] = -1;
	}
}


void
ShipyardPanel::UpdateFromGame()
{
	bool playing = NameCommander[0] != '\0' && CurForm != MainForm;
	if (!playing)
		return;
	_UpdateService();
	_UpdateShips();
	_UpdateEquipment();
	for (int i = 0; i < kPageCount; i++)
		fCash[i]->SetValue(Credits);
}


// The original's ShowShipYard
void
ShipyardPanel::_UpdateService()
{
	fOwnShip->SetType(Ship.Type);
	fOwnShip->Invalidate();

	int tanks = GetFuelTanks();
	bool fuelNeeded = GetFuel() < tanks;
	fFuelBar->SetLevel(tanks, std::min((int)GetFuel(), tanks));
	fFuel->SetText(("You have fuel to fly " + Multiples(GetFuel(), "parsec") + ".").c_str());
	fFuelCost->SetText(fuelNeeded
		? ("A full tank costs " + CreditText((tanks - GetFuel())
			* Shiptype[Ship.Type].CostOfFuel)).c_str()
		: "Your tank cannot hold more fuel.");
	fFuelCost->SetStyle(fuelNeeded ? kStyleAmber : kStyleSoft);
	fBuyFuel->SetEnabled(fuelNeeded);
	fFillTank->SetEnabled(fuelNeeded);
	fFuelInset->SetLamp(true, fuelNeeded ? kAmber : kGreen);

	long hullStrength = GetHullStrength();
	bool repairsNeeded = Ship.Hull < hullStrength;
	int percent = Ship.Hull * 100 / hullStrength;
	fHull->SetText(("Your hull strength is at " + std::to_string(percent) + "%.").c_str());
	fRepairCost->SetText(repairsNeeded
		? ("Full repair will cost " + CreditText((hullStrength - Ship.Hull)
			* Shiptype[Ship.Type].RepairCosts)).c_str()
		: "No repairs are needed.");
	fRepairCost->SetStyle(repairsNeeded ? kStyleAmber : kStyleSoft);
	fRepair->SetEnabled(repairsNeeded);
	fFullRepair->SetEnabled(repairsNeeded);
	fHullInset->SetLamp(true, repairsNeeded ? kAmber : kGreen);
	fHullInset->SetValue(percent / 100.0f, (std::to_string(percent) + "%").c_str());

	bool shipsForSale = CURSYSTEM.TechLevel >= Shiptype[0].MinTechLevel;
	fNewShips->SetText(shipsForSale ? "There are new ships for sale."
		: "No new ships are for sale.");
	fShowShips->SetLabel(shipsForSale ? "Buy new ship" : "Ship information");
	fShipsInset->SetLamp(shipsForSale, kCyan);

	if (EscapePod)
		fPod->SetText("You have an escape pod installed.");
	else if (!shipsForSale)
		fPod->SetText("No escape pods are for sale.");
	else if (ToSpend() < 2000)
		fPod->SetText("You need 2000 cr. for an escape pod.");
	else
		fPod->SetText("You can buy an escape pod for 2000 cr.");
	bool canBuyPod = !EscapePod && ToSpend() >= 2000 && shipsForSale;
	fBuyPod->SetEnabled(canBuyPod);
	fPodInset->SetLamp(EscapePod || canBuyPod, EscapePod ? kGreen : kAmber);
}


// The original's DrawBuyShipForm and DrawShiptypeInfoForm
void
ShipyardPanel::_UpdateShips()
{
	for (int i = 0; i < MAXSHIPTYPE; i++) {
		long price = ShipPriceFor(i);
		if (price == 0) {
			fShipPrice[i]->SetText("not sold");
			fShipPrice[i]->SetStyle(kStyleDim);
		} else if (Ship.Type == i) {
			fShipPrice[i]->SetText("got one");
			fShipPrice[i]->SetStyle(kStyleGreen);
		} else {
			fShipPrice[i]->SetText(CreditText(price).c_str());
			fShipPrice[i]->SetStyle(kStyleAmber);
		}
		fBuyShip[i]->SetEnabled(price != 0 && Ship.Type != i);
		bool selected = i == SelectedShipType;
		fShipName[i]->SetStyle(selected ? kStyleAmber : kStyleText);
		fShipName[i]->SetBold(selected);
	}

	int type = SelectedShipType;
	if (type < 0 || type >= MAXSHIPTYPE)
		type = 0;
	const SHIPTYPE& ship = Shiptype[type];
	fInfoBox->SetTitle(ship.Name);
	fInfoBox->SetLamp(true, kCyan);
	fInfoShip->SetType(type);
	fInfoSize->SetText(SystemSize[ship.Size]);
	fInfoBays->SetText(std::to_string(ship.CargoBays).c_str());
	fInfoRange->SetText(Multiples(ship.FuelTanks, "parsec").c_str());
	fInfoHull->SetText(std::to_string(ship.HullStrength).c_str());
	fInfoWeapons->SetText(std::to_string(ship.WeaponSlots).c_str());
	fInfoShields->SetText(std::to_string(ship.ShieldSlots).c_str());
	fInfoGadgets->SetText(std::to_string(ship.GadgetSlots).c_str());
	fInfoCrew->SetText(std::to_string(ship.CrewQuarters).c_str());
}


int
FilledSlots(const int* items, int count)
{
	int filled = 0;
	for (int i = 0; i < count; i++)
		if (items[i] >= 0)
			filled++;
	return filled;
}


// The original's DrawBuyEquipmentForm and DrawSellEquipment
void
ShipyardPanel::_UpdateEquipment()
{
	const SHIPTYPE& type = Shiptype[Ship.Type];
	int slots[3] = { type.WeaponSlots, type.ShieldSlots, type.GadgetSlots };
	int filled[3] = { FilledSlots(Ship.Weapon, MAXWEAPON),
		FilledSlots(Ship.Shield, MAXSHIELD), FilledSlots(Ship.Gadget, MAXGADGET) };
	for (int s = 0; s < 3; s++) {
		fSlots[s]->SetText((std::to_string(filled[s]) + " of "
			+ Multiples(slots[s], "slot") + " used").c_str());
	}

	for (int i = 0; i < kEquipmentTypes; i++) {
		long price = EquipmentPrice(i);
		fEquipmentPrice[i]->SetText(price > 0 ? CreditText(price).c_str() : "not sold");
		fEquipmentPrice[i]->SetStyle(price > 0 ? kStyleAmber : kStyleDim);
		fBuyEquipment[i]->SetEnabled(price > 0);
	}

	for (int i = 0; i < kEquipmentSlots; i++) {
		const char* name = NULL;
		long price = 0;
		if (i < MAXWEAPON) {
			if (Ship.Weapon[i] >= 0) {
				name = Weapontype[Ship.Weapon[i]].Name;
				price = WEAPONSELLPRICE(i);
			}
		} else if (i < MAXWEAPON + MAXSHIELD) {
			int slot = i - MAXWEAPON;
			if (Ship.Shield[slot] >= 0) {
				name = Shieldtype[Ship.Shield[slot]].Name;
				price = SHIELDSELLPRICE(slot);
			}
		} else {
			int slot = i - MAXWEAPON - MAXSHIELD;
			if (Ship.Gadget[slot] >= 0) {
				name = Gadgettype[Ship.Gadget[slot]].Name;
				price = GADGETSELLPRICE(slot);
			}
		}
		SetVisible(fSlotName[i], name != NULL);
		SetVisible(fSlotPrice[i], name != NULL);
		SetVisible(fSell[i], name != NULL);
		fSlotName[i]->SetText(name != NULL ? name : "");
		fSlotPrice[i]->SetText(name != NULL ? CreditText(price).c_str() : "");
	}
	SetVisible(fNone[0], Ship.Weapon[0] < 0);
	SetVisible(fNone[1], Ship.Shield[0] < 0);
	SetVisible(fNone[2], Ship.Gadget[0] < 0);
}

}	// namespace


Panel*
CreateShipyardPanel()
{
	return new ShipyardPanel();
}
