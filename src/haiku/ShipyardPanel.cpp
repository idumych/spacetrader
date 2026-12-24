// The Shipyard tab: the original's Ship Yard, Buy Ship, Ship Information,
// Buy Equipment and Sell Equipment screens, as pages of one tab
#include <Box.h>
#include <Button.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <TabView.h>
#include <Window.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Panel.h"
#include "ShipArt.h"
#include "Game.h"

namespace {

enum Page { kPageService, kPageShips, kPageBuyEquipment, kPageSellEquipment, kPageCount };

enum Action {
	kBuyFuel, kFillTank, kRepair, kFullRepair, kShowShips, kEscapePod,
	kShipInfo, kBuyShip, kBuyEquipment, kSellEquipment, kTribbles
};

const int kEquipmentTypes = MAXWEAPONTYPE + MAXSHIELDTYPE + MAXGADGETTYPE;
const int kEquipmentSlots = MAXWEAPON + MAXSHIELD + MAXGADGET;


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
Heading(const char* text, bool right = false)
{
	BStringView* view = Cell(text, right);
	BFont bold(be_bold_font);
	view->SetFont(&bold);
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


class ShipPicture : public BView {
public:
	ShipPicture(ShipColors colors, BHandler* drawn = NULL)
		:
		BView("ship", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fType(0),
		fColors(colors),
		fDrawn(drawn)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		float size = be_plain_font->Size();
		SetExplicitMinSize(BSize(size * 10, size * 6));
		SetExplicitPreferredSize(BSize(size * 14, size * 8.4f));
	}

	void SetType(int type)
	{
		if (type != fType) {
			fType = type;
			Invalidate();
		}
	}

	virtual void Draw(BRect updateRect)
	{
		DrawShip(this, Bounds().InsetByCopy(4, 4), fType, fColors, false);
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


class ShipyardPanel : public Panel {
public:
						ShipyardPanel();

	virtual	void		AttachedToWindow();
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		UpdateFromGame();
	virtual	int			HelpString() const;
	virtual	void		ShowSubScreen(int formId);

private:
			BButton*	_Button(const char* label, Action action, int item = 0);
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

			BTabView*	fPages;
			BList		fButtons;

			// Ship yard
			ShipPicture*	fOwnShip;
			BStringView*	fFuel;
			BStringView*	fFuelCost;
			BStringView*	fHull;
			BStringView*	fRepairCost;
			BStringView*	fNewShips;
			BStringView*	fPod;
			BButton*	fBuyFuel;
			BButton*	fFillTank;
			BButton*	fRepair;
			BButton*	fFullRepair;
			BButton*	fShowShips;
			BButton*	fBuyPod;

			// Buy ship, ship information
			BStringView*	fShipName[MAXSHIPTYPE];
			BStringView*	fShipPrice[MAXSHIPTYPE];
			BButton*	fBuyShip[MAXSHIPTYPE];
			ShipPicture*	fInfoShip;
			BBox*		fInfoBox;
			BStringView*	fInfoSize;
			BStringView*	fInfoBays;
			BStringView*	fInfoRange;
			BStringView*	fInfoHull;
			BStringView*	fInfoWeapons;
			BStringView*	fInfoShields;
			BStringView*	fInfoGadgets;
			BStringView*	fInfoCrew;

			// Buy equipment
			BStringView*	fEquipmentPrice[kEquipmentTypes];
			BButton*	fBuyEquipment[kEquipmentTypes];
			BStringView*	fSlots[3];

			// Sell equipment
			BStringView*	fNone[3];
			BStringView*	fSlotName[kEquipmentSlots];
			BStringView*	fSlotPrice[kEquipmentSlots];
			BButton*	fSell[kEquipmentSlots];

			BStringView*	fCash;
};


ShipyardPanel::ShipyardPanel()
	:
	Panel("Shipyard")
{
	fPages = new BTabView("pages", B_WIDTH_FROM_LABEL);
	fPages->AddTab(_ServicePage());
	fPages->AddTab(_ShipsPage());
	fPages->AddTab(_BuyEquipmentPage());
	fPages->AddTab(_SellEquipmentPage());
	fCash = Cell();

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fPages)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fCash)
		.End();
}


BButton*
ShipyardPanel::_Button(const char* label, Action action, int item)
{
	BMessage* message = new BMessage(kMsgPanelButton);
	message->AddInt32("action", action);
	message->AddInt32("item", item);
	BButton* button = new BButton(label, message);
	fButtons.AddItem(button);
	return button;
}


BView*
ShipyardPanel::_ServicePage()
{
	BView* page = new BView("Ship yard", 0);
	fOwnShip = new ShipPicture(kShipCommander);
	fFuel = Cell("", false);
	fFuelCost = Cell("", false);
	fHull = Cell("", false);
	fRepairCost = Cell("", false);
	fNewShips = Cell("", false);
	fPod = Cell("", false);
	fBuyFuel = _Button("Buy fuel" B_UTF8_ELLIPSIS, kBuyFuel);
	fFillTank = _Button("Fill tank", kFillTank);
	fRepair = _Button("Repair" B_UTF8_ELLIPSIS, kRepair);
	fFullRepair = _Button("Full repair", kFullRepair);
	fShowShips = _Button("Buy new ship", kShowShips);
	fBuyPod = _Button("Buy escape pod", kEscapePod);

	BLayoutBuilder::Group<>(page, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fOwnShip)
			.AddGlue()
		.End()
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(Heading("Fuel"), 0, 0)
			.Add(fFuel, 0, 1)
			.Add(fFuelCost, 0, 2)
			.Add(fBuyFuel, 1, 1)
			.Add(fFillTank, 2, 1)
			.Add(Heading("Hull"), 0, 3)
			.Add(fHull, 0, 4)
			.Add(fRepairCost, 0, 5)
			.Add(fRepair, 1, 4)
			.Add(fFullRepair, 2, 4)
			.Add(Heading("Ships"), 0, 6)
			.Add(fNewShips, 0, 7)
			.Add(fShowShips, 1, 7, 2)
			.Add(Heading("Escape pod"), 0, 8)
			.Add(fPod, 0, 9)
			.Add(fBuyPod, 1, 9, 2)
		.End()
		.AddGlue();
	return page;
}


BView*
ShipyardPanel::_ShipsPage()
{
	BView* page = new BView("Ships", 0);
	fInfoShip = new ShipPicture(kShipNeutral, this);
	fInfoBox = new BBox("info");
	fInfoSize = Cell();
	fInfoBays = Cell();
	fInfoRange = Cell();
	fInfoHull = Cell();
	fInfoWeapons = Cell();
	fInfoShields = Cell();
	fInfoGadgets = Cell();
	fInfoCrew = Cell();

	BView* info = new BView("info", 0);
	BLayoutBuilder::Group<>(info, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.Add(fInfoShip)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(Cell("Size:", false), 0, 0)
			.Add(fInfoSize, 1, 0)
			.Add(Cell("Cargo bays:", false), 0, 1)
			.Add(fInfoBays, 1, 1)
			.Add(Cell("Range:", false), 0, 2)
			.Add(fInfoRange, 1, 2)
			.Add(Cell("Hull strength:", false), 0, 3)
			.Add(fInfoHull, 1, 3)
			.Add(Cell("Weapon slots:", false), 0, 4)
			.Add(fInfoWeapons, 1, 4)
			.Add(Cell("Shield slots:", false), 0, 5)
			.Add(fInfoShields, 1, 5)
			.Add(Cell("Gadget slots:", false), 0, 6)
			.Add(fInfoGadgets, 1, 6)
			.Add(Cell("Crew quarters:", false), 0, 7)
			.Add(fInfoCrew, 1, 7)
		.End()
		.AddGlue();
	fInfoBox->AddChild(info);

	BGridLayout* grid;
	BLayoutBuilder::Group<>(page, B_HORIZONTAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGroup(B_VERTICAL)
			.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
				.GetLayout(&grid)
				.Add(Heading("Ship"), 0, 0)
				.Add(Heading("Price", true), 1, 0)
			.End()
			.AddGlue()
		.End()
		.AddGroup(B_VERTICAL)
			.Add(fInfoBox)
			.AddGlue()
		.End();

	for (int i = 0; i < MAXSHIPTYPE; i++) {
		fShipName[i] = Cell(Shiptype[i].Name, false);
		fShipPrice[i] = Cell();
		fBuyShip[i] = _Button("Buy", kBuyShip, i);
		grid->AddView(fShipName[i], 0, i + 1);
		grid->AddView(fShipPrice[i], 1, i + 1);
		grid->AddView(_Button("Info", kShipInfo, i), 2, i + 1);
		grid->AddView(fBuyShip[i], 3, i + 1);
	}
	return page;
}


BView*
ShipyardPanel::_BuyEquipmentPage()
{
	BView* page = new BView("Buy equipment", 0);
	BGridLayout* grid;
	BLayoutBuilder::Group<>(page, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
		.End()
		.AddGlue();

	const char* sections[] = { "Weapons", "Shields", "Gadgets" };
	int row = 0;
	for (int i = 0; i < kEquipmentTypes; i++) {
		int section = i < MAXWEAPONTYPE ? 0 : (i < MAXWEAPONTYPE + MAXSHIELDTYPE ? 1 : 2);
		if (i == 0 || i == MAXWEAPONTYPE || i == MAXWEAPONTYPE + MAXSHIELDTYPE) {
			fSlots[section] = Cell();
			grid->AddView(Heading(sections[section]), 0, row);
			grid->AddView(fSlots[section], 1, row++, 2);
		}
		fEquipmentPrice[i] = Cell();
		fBuyEquipment[i] = _Button("Buy", kBuyEquipment, i);
		grid->AddView(Cell(EquipmentName(i), false), 0, row);
		grid->AddView(fEquipmentPrice[i], 1, row);
		grid->AddView(fBuyEquipment[i], 2, row++);
	}
	return page;
}


BView*
ShipyardPanel::_SellEquipmentPage()
{
	BView* page = new BView("Sell equipment", 0);
	BGridLayout* grid;
	BLayoutBuilder::Group<>(page, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
		.End()
		.AddGlue();

	const char* sections[] = { "Weapons", "Shields", "Gadgets" };
	const char* none[] = { "No weapons", "No shields", "No gadgets" };
	int row = 0;
	for (int i = 0; i < kEquipmentSlots; i++) {
		int section = i < MAXWEAPON ? 0 : (i < MAXWEAPON + MAXSHIELD ? 1 : 2);
		if (i == 0 || i == MAXWEAPON || i == MAXWEAPON + MAXSHIELD) {
			fNone[section] = Cell(none[section], false);
			grid->AddView(Heading(sections[section]), 0, row++);
			grid->AddView(fNone[section], 0, row++);
		}
		fSlotName[i] = Cell("", false);
		fSlotPrice[i] = Cell();
		fSell[i] = _Button("Sell", kSellEquipment, i);
		grid->AddView(fSlotName[i], 0, row);
		grid->AddView(fSlotPrice[i], 1, row);
		grid->AddView(fSell[i], 2, row++);
	}
	return page;
}


void
ShipyardPanel::AttachedToWindow()
{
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
	fCash->SetText(("Cash: " + CreditText(Credits)).c_str());
}


// The original's ShowShipYard
void
ShipyardPanel::_UpdateService()
{
	fOwnShip->SetType(Ship.Type);

	bool fuelNeeded = GetFuel() < GetFuelTanks();
	fFuel->SetText(("You have fuel to fly " + Multiples(GetFuel(), "parsec") + ".").c_str());
	fFuelCost->SetText(fuelNeeded
		? ("A full tank costs " + CreditText((GetFuelTanks() - GetFuel())
			* Shiptype[Ship.Type].CostOfFuel)).c_str()
		: "Your tank cannot hold more fuel.");
	fBuyFuel->SetEnabled(fuelNeeded);
	fFillTank->SetEnabled(fuelNeeded);

	long hullStrength = GetHullStrength();
	bool repairsNeeded = Ship.Hull < hullStrength;
	fHull->SetText(("Your hull strength is at " + std::to_string(Ship.Hull * 100 / hullStrength)
		+ "%.").c_str());
	fRepairCost->SetText(repairsNeeded
		? ("Full repair will cost " + CreditText((hullStrength - Ship.Hull)
			* Shiptype[Ship.Type].RepairCosts)).c_str()
		: "No repairs are needed.");
	fRepair->SetEnabled(repairsNeeded);
	fFullRepair->SetEnabled(repairsNeeded);

	bool shipsForSale = CURSYSTEM.TechLevel >= Shiptype[0].MinTechLevel;
	fNewShips->SetText(shipsForSale ? "There are new ships for sale."
		: "No new ships are for sale.");
	fShowShips->SetLabel(shipsForSale ? "Buy new ship" : "Ship information");

	if (EscapePod)
		fPod->SetText("You have an escape pod installed.");
	else if (!shipsForSale)
		fPod->SetText("No escape pods are for sale.");
	else if (ToSpend() < 2000)
		fPod->SetText("You need 2000 cr. for an escape pod.");
	else
		fPod->SetText("You can buy an escape pod for 2000 cr.");
	fBuyPod->SetEnabled(!EscapePod && ToSpend() >= 2000 && shipsForSale);
}


// The original's DrawBuyShipForm and DrawShiptypeInfoForm
void
ShipyardPanel::_UpdateShips()
{
	for (int i = 0; i < MAXSHIPTYPE; i++) {
		long price = ShipPriceFor(i);
		if (price == 0)
			fShipPrice[i]->SetText("not sold");
		else if (Ship.Type == i)
			fShipPrice[i]->SetText("got one");
		else
			fShipPrice[i]->SetText(CreditText(price).c_str());
		fBuyShip[i]->SetEnabled(price != 0 && Ship.Type != i);
		BFont font(i == SelectedShipType ? be_bold_font : be_plain_font);
		fShipName[i]->SetFont(&font);
		fShipName[i]->Invalidate();
	}

	int type = SelectedShipType;
	if (type < 0 || type >= MAXSHIPTYPE)
		type = 0;
	const SHIPTYPE& ship = Shiptype[type];
	fInfoBox->SetLabel(ship.Name);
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
