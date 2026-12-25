#include "MainWindow.h"

#include <Alert.h>
#if defined(APP_VOS) || defined(__HAIKU__)
#	define HAVE_ABOUT_WINDOW 1
#	if defined(APP_VOS) || __has_include(<AboutWindow.h>)
#		include <AboutWindow.h>
#	else
#		include <private/interface/AboutWindow.h>
#	endif
#endif
#include <AppFileInfo.h>
#include <Application.h>
#include <CardLayout.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <LayoutUtils.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollBar.h>
#include <String.h>

#include <stdio.h>

#include <algorithm>
#include <string>

#include "ChartView.h"
#include "Skin.h"
#include "EncounterWindow.h"
#include "Messages.h"
#include "Screens.h"
#include "Settings.h"
#include "WelcomeView.h"
#include "Game.h"


// The steel instrument strip along the bottom: the original's status in
// readouts and gauges
class StatusStrip : public Skin::SteelView {
public:
						StatusStrip();
			void		UpdateFromGame();

private:
			Skin::PlateView*	fName;
			Skin::SevenSegmentView*	fDay;
			Skin::SevenSegmentView*	fCredits;
			Skin::SevenSegmentView*	fDebt;
			Skin::Label*	fFuelLabel;
			Skin::LedBarView*	fFuel;
			Skin::DialView*	fHull;
			Skin::Label*	fLocation;
};


StatusStrip::StatusStrip()
	:
	SteelView("status")
{
	using namespace Skin;
	fName = new PlateView("commander");
	fDay = new SevenSegmentView("day", 3, kAmber);
	fCredits = new SevenSegmentView("credits", 6, kGreen);
	fDebt = new SevenSegmentView("debt", 5, kRed);
	fFuelLabel = new Label("fuel label", "Fuel", kStyleEtched);
	fFuelLabel->SetExplicitMinSize(BSize(Px(60), B_SIZE_UNSET));
	fFuelLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fFuel = new LedBarView("fuel", 14, 100, 18);
	fHull = new DialView("hull", "Hull", 76);
	fLocation = new Label("location", "", kStyleLcd, true);
	fLocation->SetExplicitMinSize(BSize(Px(60), B_SIZE_UNSET));
	fLocation->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	LcdView* lcd = new LcdView("location lcd");
	lcd->SetExplicitMinSize(BSize(Px(120), Px(34)));
	lcd->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, Px(34)));
	BLayoutBuilder::Group<>(lcd, B_HORIZONTAL)
		.SetInsets(Px(10), 0, Px(10), 0)
		.Add(fLocation);

	Label* locationLabel = new Label("label", "Location", kStyleEtched);
	locationLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	float labelGap = Px(3);
	BLayoutBuilder::Group<>(this, B_HORIZONTAL, Px(12))
		.SetInsets(Px(20), Px(9), Px(20), Px(12))
		.AddGroup(B_VERTICAL, labelGap, 0.01f)
			.Add(new Label("label", "Commander", kStyleEtched))
			.Add(fName)
		.End()
		.AddGroup(B_VERTICAL, labelGap, 0.01f)
			.Add(new Label("label", "Day", kStyleEtched))
			.Add(fDay)
		.End()
		.AddGroup(B_VERTICAL, labelGap, 0.01f)
			.Add(new Label("label", "Credits", kStyleEtched))
			.Add(fCredits)
		.End()
		.AddGroup(B_VERTICAL, labelGap, 0.01f)
			.Add(new Label("label", "Debt", kStyleEtched))
			.Add(fDebt)
		.End()
		.AddGroup(B_VERTICAL, labelGap, 0.01f)
			.Add(fFuelLabel)
			.Add(fFuel)
		.End()
		.Add(fHull, 0.01f)
		.AddGroup(B_VERTICAL, labelGap, 100)
			.Add(locationLabel)
			.Add(lcd)
		.End();
}


void
StatusStrip::UpdateFromGame()
{
	fName->SetText(NameCommander);
	fDay->SetValue(Days);
	fCredits->SetValue(Credits);
	fDebt->SetValue(Debt);
	int tanks = GetFuelTanks();
	int fuel = GetFuel();
	fFuelLabel->SetText(("Fuel: " + std::to_string(fuel) + " parsecs").c_str());
	fFuel->SetLevel(tanks, std::min(fuel, tanks));
	int hull = GetHullStrength() > 0 ? Ship.Hull * 100 / GetHullStrength() : 0;
	fHull->SetValue(hull / 100.0f, (std::to_string(hull) + "%").c_str());
	std::string where = CurForm == EncounterForm
		? std::string("On the way to ") + SolarSystemName[SolarSystem[WarpSystem].NameIndex]
		: std::string("Docked at ") + SolarSystemName[CURSYSTEM.NameIndex];
	fLocation->SetText(where.c_str());
}


// What the window shows, at its comfortable size or bigger; a smaller
// window (a small screen, a large font) scrolls it instead of squeezing it
class ScrollPort : public BView {
public:
	ScrollPort(BView* target)
		:
		BView("scroll port", B_FRAME_EVENTS),
		fTarget(target)
	{
		SetViewColor(0x12, 0x1b, 0x30);
		fViewport = new BView(BRect(0, 0, 10, 10), "viewport", B_FOLLOW_NONE, 0);
		fViewport->SetViewColor(ViewColor());
		AddChild(fViewport);
		fTarget->SetResizingMode(B_FOLLOW_NONE);
		fViewport->AddChild(fTarget);
		fHorizontal = new BScrollBar(BRect(0, 0, 10, B_H_SCROLL_BAR_HEIGHT), "horizontal",
			fViewport, 0, 0, B_HORIZONTAL);
		fVertical = new BScrollBar(BRect(0, 0, B_V_SCROLL_BAR_WIDTH, 10), "vertical",
			fViewport, 0, 0, B_VERTICAL);
		fHorizontal->SetResizingMode(B_FOLLOW_NONE);
		fVertical->SetResizingMode(B_FOLLOW_NONE);
		AddChild(fHorizontal);
		AddChild(fVertical);
	}

	virtual BSize MinSize()
	{
		// Small enough for an 800x600 screen at a 12 pt font
		return BLayoutUtils::ComposeSize(ExplicitMinSize(),
			BSize(Skin::Px(600), Skin::Px(400)));
	}

	virtual BSize PreferredSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), fTarget->MinSize());
	}

	virtual BSize MaxSize()
	{
		return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
			BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	virtual void FrameResized(float width, float height)
	{
		BView::FrameResized(width, height);
		_Arrange();
	}

	virtual void DoLayout()
	{
		_Arrange();
	}

	// The mouse wheel over any part of the window scrolls it, when it
	// scrolls; whether it did
	bool ScrollWheel(BMessage* message)
	{
		float dx = message->GetFloat("be:wheel_delta_x", 0);
		float dy = message->GetFloat("be:wheel_delta_y", 0);
		BScrollBar* bar = !fVertical->IsHidden() ? fVertical
			: !fHorizontal->IsHidden() ? fHorizontal : NULL;
		if (bar == NULL)
			return false;
		float delta = bar == fVertical || dx == 0 ? dy : dx;
		bar->SetValue(bar->Value() + delta * Skin::Px(40));
		return true;
	}

private:
	void _Arrange()
	{
		BRect bounds = Bounds();
		BSize min = fTarget->MinSize();
		float barWidth = B_V_SCROLL_BAR_WIDTH;
		float barHeight = B_H_SCROLL_BAR_HEIGHT;
		// Scroll bars only when the content doesn't fit; one takes room the
		// other may then need
		bool vertical = bounds.Height() < min.height;
		// The content gives up the vertical scroll bar's width rather than
		// get a horizontal scroll bar for it
		bool horizontal = bounds.Width() < min.width;
		if (horizontal && !vertical)
			vertical = bounds.Height() - barHeight - 1 < min.height;

		BRect port = bounds;
		if (vertical)
			port.right -= barWidth + 1;
		if (horizontal)
			port.bottom -= barHeight + 1;
		fViewport->MoveTo(port.LeftTop());
		fViewport->ResizeTo(port.Width(), port.Height());

		float width = horizontal ? min.width : port.Width();
		float height = std::max(port.Height(), min.height);
		fTarget->MoveTo(0, 0);
		fTarget->ResizeTo(width, height);
		fTarget->Layout(true);

		_ShowBar(fHorizontal, horizontal);
		_ShowBar(fVertical, vertical);
		if (horizontal) {
			fHorizontal->MoveTo(port.left, port.bottom + 1);
			fHorizontal->ResizeTo(port.Width(), barHeight);
		}
		if (vertical) {
			fVertical->MoveTo(port.right + 1, port.top);
			fVertical->ResizeTo(barWidth, port.Height());
		}
		_SetRange(fHorizontal, width - port.Width(), port.Width());
		_SetRange(fVertical, height - port.Height(), port.Height());
	}

	static void _ShowBar(BScrollBar* bar, bool show)
	{
		if (show && bar->IsHidden())
			bar->Show();
		else if (!show && !bar->IsHidden())
			bar->Hide();
	}

	static void _SetRange(BScrollBar* bar, float range, float page)
	{
		range = std::max(0.0f, range);
		bar->SetRange(0, range);
		bar->SetProportion(range > 0 ? page / (page + range) : 1);
		bar->SetSteps(Skin::Px(20), std::max(Skin::Px(20), page - Skin::Px(20)));
	}

	BView*		fViewport;
	BView*		fTarget;
	BScrollBar*	fHorizontal;
	BScrollBar*	fVertical;
};


MainWindow::MainWindow(BRect frame)
	:
	BWindow(frame.IsValid() ? frame : BRect(8, 32, 808, 632), "Space Trader", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fEncounter(NULL)
{
	using namespace Skin;
	_BuildMenu();

	fChart = new ChartView();
	fTarget = new TargetView();
	fTabs = new SelectorView("tabs");
	fPanels[kTabSystem] = CreateSystemPanel();
	fPanels[kTabMarket] = CreateMarketPanel();
	fPanels[kTabShipyard] = CreateShipyardPanel();
	fPanels[kTabBank] = CreateBankPanel();
	fPanels[kTabCommander] = CreateCommanderPanel();
	const char* names[] = { "System", "Market", "Shipyard", "Bank", "Commander" };
	for (int i = 0; i < kTabCount; i++)
		fTabs->AddTab(names[i], fPanels[i]);
	fStatus = new StatusStrip();

	ConsoleView* game = new ConsoleView("game");
	float gap = Px(10);
	BLayoutBuilder::Group<>(game, B_VERTICAL, gap)
		.SetInsets(gap)
		.AddGroup(B_HORIZONTAL, gap, 1)
			.AddGroup(B_VERTICAL, gap, 0.8f)
				.Add(fChart, 1)
				.Add(fTarget, 0)
			.End()
			.AddGroup(B_VERTICAL, Px(8), 1)
				.Add(fTabs)
				.Add(fTabs->Pages(), 1)
			.End()
		.End()
		.Add(fStatus);
	// What the pages show doesn't push the window wider or taller: the
	// layout's minimum is fixed here, and the size the user picks wins
	BSize min = game->GetLayout()->MinSize();
	game->SetExplicitMinSize(BSize(std::max(min.width, Px(960)), std::max(min.height, Px(640))));

	BView* screens = new BView("screens", 0);
	screens->SetViewColor(0x12, 0x1b, 0x30);
	fCards = new BCardLayout();
	screens->SetLayout(fCards);
	fCards->AddView(new WelcomeView());
	fCards->AddView(game);
	fCards->SetVisibleItem((int32)0);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(KeyMenuBar())
		.Add(fPort = new ScrollPort(screens));

	if (!frame.IsValid()) {
		// The first time: the comfortable size, as much of it as the screen
		// has room for, by the screen's top left corner
		BRect screen = BScreen(this).Frame();
		BSize size = screens->MinSize();
		size.height += KeyMenuBar()->MinSize().height + 1;
		MoveTo(8, 32);
		ResizeTo(std::min(size.width, screen.Width() - 8 - 10),
			std::min(size.height, screen.Height() - 32 - 10));
	}
}


void
MainWindow::_BuildMenu()
{
	BMenuBar* bar = new BMenuBar("menu");
	BMenu* game = new BMenu("Game");
	game->AddItem(new BMenuItem("New game" B_UTF8_ELLIPSIS, new BMessage(kMsgNewGame), 'N'));
	game->AddItem(new BMenuItem("Switch game", new BMessage(kMsgSwitchGame)));
	game->AddItem(new BMenuItem("Save snapshot", new BMessage(kMsgSnapshot), 'S'));
	game->AddItem(new BMenuItem("Retire" B_UTF8_ELLIPSIS, new BMessage(kMsgRetire)));
	game->AddSeparatorItem();
	game->AddItem(new BMenuItem("High scores", new BMessage(kMsgHighScores)));
	game->AddItem(new BMenuItem("Clear high scores" B_UTF8_ELLIPSIS,
		new BMessage(kMsgClearHighScores)));
	game->AddSeparatorItem();
	game->AddItem(new BMenuItem("Settings" B_UTF8_ELLIPSIS, new BMessage(kMsgSettings), ','));
	game->AddSeparatorItem();
#ifdef HAVE_ABOUT_WINDOW
	game->AddItem(new BMenuItem("About Space Trader" B_UTF8_ELLIPSIS,
		new BMessage(B_ABOUT_REQUESTED)));
#else
	game->AddItem(new BMenuItem("About Space Trader", new BMessage(B_ABOUT_REQUESTED)));
#endif
	game->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	bar->AddItem(game);

	BMenu* view = new BMenu("View");
	const char* tabs[] = { "System", "Market", "Shipyard", "Bank", "Commander" };
	for (int i = 0; i < kTabCount; i++) {
		BMessage* message = new BMessage(kMsgShowTab);
		message->AddInt32("tab", i);
		view->AddItem(new BMenuItem(tabs[i], message, '1' + i));
	}
	bar->AddItem(view);

	BMenu* help = new BMenu("Help");
	struct { const char* label; int string; } topics[] = {
		{ "How to play", HowToPlayString },
		{ "First steps", FirstStepsString },
		{ "Trading", TradingString },
		{ "Travelling", TravellingString },
		{ "Ship equipment", ShipEquipmentString },
		{ "Skills", SkillsString },
	};
	for (auto& topic : topics) {
		BMessage* message = new BMessage(kMsgHelp);
		message->AddInt32("string", topic.string);
		help->AddItem(new BMenuItem(topic.label, message));
	}
	help->AddSeparatorItem();
	help->AddItem(new BMenuItem("Help on this tab", new BMessage(kMsgHelp), 'H'));
	BMessage* acknowledgements = new BMessage(kMsgHelp);
	acknowledgements->AddInt32("string", AcknowledgementsString);
	help->AddItem(new BMenuItem("Acknowledgements", acknowledgements));
	bar->AddItem(help);
	SetKeyMenuBar(bar);
}


void
MainWindow::UpdateFromGame()
{
	bool playing = NameCommander[0] != '\0' && CurForm != MainForm;
	fCards->SetVisibleItem(playing ? 1 : (int32)0);
	for (int i = 0; i < kTabCount; i++)
		fPanels[i]->UpdateFromGame();
	fTarget->UpdateFromGame();
	fChart->Invalidate();
	_UpdateStatus();
}


void
MainWindow::_UpdateStatus()
{
	if (NameCommander[0] == '\0' || CurForm == MainForm)
		return;
	fStatus->UpdateFromGame();
}


void
MainWindow::_ShowTab(int tab)
{
	if (tab >= 0 && tab < kTabCount)
		fTabs->Select(tab);
}


// Where the game went (FrmGotoForm), shown in this window or one of its own
void
MainWindow::_ShowForm(int formId)
{
	if (formId == EncounterForm) {
		if (fEncounter == NULL) {
			fEncounter = new EncounterWindow(this);
			fEncounter->Show();
		} else if (fEncounter->IsHidden())
			fEncounter->Show();
		fEncounter->PostMessage(kMsgStartEncounter);
		UpdateFromGame();
		return;
	}
	if (fEncounter != NULL)
		fEncounter->PostMessage(kMsgEndEncounter);
	UpdateFromGame();

	switch (formId) {
		case NewCommanderForm:
			ShowNewCommander(this);
			break;
		case SpecialEventForm:
			ShowSpecialEvent(this);
			break;
		case PlunderForm:
			ShowPlunder(this);
			break;
		case DestroyedForm:
		case RetireForm:
		case UtopiaForm:
			ShowGameOver(this, formId);
			break;
		case NewspaperForm:
			ShowNewspaper(this);
			break;
		case SystemInformationForm:
		case PersonnelRosterForm:
			_ShowTab(kTabSystem);
			fPanels[kTabSystem]->ShowSubScreen(formId);
			break;
		case BuyCargoForm:
		case SellCargoForm:
		case AveragePricesForm:
			_ShowTab(kTabMarket);
			break;
		case ShipYardForm:
		case BuyShipForm:
		case ShiptypeInfoForm:
		case BuyEquipmentForm:
		case SellEquipmentForm:
			_ShowTab(kTabShipyard);
			fPanels[kTabShipyard]->ShowSubScreen(formId);
			break;
		case BankForm:
			_ShowTab(kTabBank);
			break;
		case CommanderStatusForm:
		case CurrentShipForm:
		case QuestsForm:
		case SpecialCargoForm:
			_ShowTab(kTabCommander);
			fPanels[kTabCommander]->ShowSubScreen(formId);
			break;
	}
}


// The original's DockedFormDoCommand, for the Game menu
void
MainWindow::_MenuCommand(uint32 what)
{
	CoreLocker lock(gCoreLock);
	AutoAttack = false;
	AutoFlee = false;
	switch (what) {
		case kMsgNewGame:
			// The title screen starts one at once, as tapping it did
			if (CurForm == MainForm || FrmAlert(NewGameAlert) == NewGameYes)
				StartNewGame();
			break;
		case kMsgSnapshot:
			if (SaveGame(1))
				FrmAlert(GameSavedAlert);
			break;
		case kMsgSwitchGame:
			if (FrmAlert(SwitchGameAlert) != SwitchGameYes)
				break;
			if (SaveGame(2)) {
				if (NameCommander[0] == '\0') {
					FrmAlert(SwitchToNewAlert);
					IdentifyStartup = true;
					StartNewGame();
				} else {
					FrmCustomAlert(SwitchedAlert, NameCommander, "", "");
					FrmGotoForm(CurForm);
				}
			}
			break;
		case kMsgRetire:
			if (FrmAlert(RetireAlert) == RetireYes) {
				CurForm = RetireForm;
				FrmGotoForm(CurForm);
			}
			break;
		case kMsgHighScores:
			ViewHighScores();
			break;
		case kMsgClearHighScores:
			ClearHighScores();
			break;
	}
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgShowForm:
			_ShowForm(message->GetInt32("form", MainForm));
			break;
		case kMsgUpdate:
			UpdateFromGame();
			break;
		case kMsgNewGame:
		case kMsgSnapshot:
		case kMsgSwitchGame:
		case kMsgRetire:
		case kMsgHighScores:
		case kMsgClearHighScores:
			_MenuCommand(message->what);
			UpdateFromGame();
			break;
		case kMsgSettings:
			ShowSettings(this);
			break;
		case kMsgShowTab:
			_ShowTab(message->GetInt32("tab", 0));
			break;
		case kMsgHelp:
		{
			int string = message->GetInt32("string",
				fPanels[fTabs->Selection()]->HelpString());
			ui_help(string);
			break;
		}
		case kMsgSelectSystem:
		{
			int system = message->GetInt32("system", -1);
			if (system >= 0 && system < MAXSOLARSYSTEM && CurForm != EncounterForm) {
				CoreLocker lock(gCoreLock);
				WarpSystem = system;
				GalacticChartSystem = system;
			}
			UpdateFromGame();
			break;
		}
		case kMsgTrackSystem:
		{
			CoreLocker lock(gCoreLock);
			TrackedSystem = TrackedSystem == WarpSystem ? -1 : WarpSystem;
			UpdateFromGame();
			break;
		}
		case kMsgWarp:
		{
			CoreLocker lock(gCoreLock);
			if (WarpSystem >= 0 && WarpSystem != COMMANDER.CurSystem)
				DoWarp(false);
			UpdateFromGame();
			break;
		}
		case B_ABOUT_REQUESTED:
			_ShowAbout();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


// The version in the app's resources, as "0.1.0"; empty if it can't be read
static BString
AppVersion()
{
	app_info info;
	BFile file;
	BAppFileInfo appFileInfo;
	version_info version;
	char text[64] = "";
	if (be_app->GetAppInfo(&info) == B_OK && file.SetTo(&info.ref, B_READ_ONLY) == B_OK
		&& appFileInfo.SetTo(&file) == B_OK
		&& appFileInfo.GetVersionInfo(&version, B_APP_VERSION_KIND) == B_OK)
		snprintf(text, sizeof(text), "%u.%u.%u", (unsigned)version.major,
			(unsigned)version.middle, (unsigned)version.minor);
	return BString(text);
}


void
MainWindow::_ShowAbout()
{
	BString version = AppVersion();
#ifdef HAVE_ABOUT_WINDOW
	// The system's about window, with the app's icon
	BAboutWindow* window = new BAboutWindow("Space Trader",
		"application/x-vnd.idumych-SpaceTrader");
	// All three parts of the version, as the release is called
	if (version != "")
		window->SetVersion(BString("Version ").Append(version).String());
	window->AddDescription("Trade, fight and fly your way to a fortune among "
		"120 star systems. A port of Space Trader 1.2.2 for Palm OS by Pieter "
		"Spronck, with code by Sam Anderson and Samuel Goldstein, and new "
		"artwork.");
	const char* extra[] = { "2000-2002 Pieter Spronck (Space Trader for Palm OS)",
		NULL };
	window->AddCopyright(2026, "Ian Dumych", extra);
	window->AddExtraInfo("Distributed under the GNU General Public License, "
		"version 2 or later.");
	window->Show();
#else
	// No about window here: an alert, with the version and the copyrights
	BString text("Space Trader");
	if (version != "")
		text << " " << version;
	text << "\n\nA port of Space Trader 1.2.2 for Palm OS by Pieter Spronck, "
		"with code by Sam Anderson and Samuel Goldstein, and new artwork.\n\n"
		"Copyright \u00a9 2000-2002 Pieter Spronck (Space Trader for Palm OS)\n"
		"Copyright \u00a9 2026 Ian Dumych\n\n"
		"Distributed under the GNU General Public License, version 2 or later.";
	BAlert* about = new BAlert("About Space Trader", text.String(), "OK");
	about->Go(NULL);
#endif
}


BWindow*
MainWindow::_OpenOverWindow() const
{
	for (int32 i = 0; BWindow* window = be_app->WindowAt(i); i++) {
		if (window != this && !window->IsHidden() && dynamic_cast<OverWindow*>(window) != NULL)
			return window;
	}
	return NULL;
}


// While the game shows a screen over this window, as the Palm showed one
// form at a time, clicks and keys here go to that screen instead
void
MainWindow::DispatchMessage(BMessage* message, BHandler* target)
{
	switch (message->what) {
		case B_MOUSE_DOWN:
		case B_KEY_DOWN:
		case B_UNMAPPED_KEY_DOWN:
		case B_MOUSE_WHEEL_CHANGED:
			if (BWindow* over = _OpenOverWindow()) {
				BMessage activate(B_SET_PROPERTY);
				activate.AddSpecifier("Active");
				activate.AddBool("data", true);
				BMessenger(over).SendMessage(&activate);
				return;
			}
			if (message->what == B_MOUSE_WHEEL_CHANGED && fPort->ScrollWheel(message))
				return;
			break;
	}
	BWindow::DispatchMessage(message, target);
}


bool
MainWindow::QuitRequested()
{
	{
		CoreLocker lock(gCoreLock);
		GameStop();
	}
	SaveWindowFrame(Frame());
	return true;
}
