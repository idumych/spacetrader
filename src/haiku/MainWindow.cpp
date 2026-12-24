#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <CardLayout.h>
#include <LayoutBuilder.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <StringView.h>
#include <TabView.h>

#include <string>

#include "ChartView.h"
#include "EncounterWindow.h"
#include "Messages.h"
#include "Screens.h"
#include "Settings.h"
#include "WelcomeView.h"
#include "Game.h"


MainWindow::MainWindow(BRect frame)
	:
	BWindow(frame, "Space Trader", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fEncounter(NULL)
{
	_BuildMenu();

	fChart = new ChartView();
	fTarget = new TargetView();
	fTabs = new BTabView("tabs", B_WIDTH_FROM_LABEL);
	fPanels[kTabSystem] = CreateSystemPanel();
	fPanels[kTabMarket] = CreateMarketPanel();
	fPanels[kTabShipyard] = CreateShipyardPanel();
	fPanels[kTabBank] = CreateBankPanel();
	fPanels[kTabCommander] = CreateCommanderPanel();
	for (int i = 0; i < kTabCount; i++)
		fTabs->AddTab(fPanels[i]);
	// The pages and the status line take any width: the window can be
	// resized, and doesn't narrow itself when a page with shorter text comes up
	fTabs->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	fStatus = new BStringView("status", "");
	fStatus->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));

	BView* game = new BView("game", 0);
	BLayoutBuilder::Group<>(game, B_VERTICAL, 0)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS, B_USE_WINDOW_INSETS, B_USE_WINDOW_INSETS, 0)
			.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING, 5)
				.Add(fChart, 3)
				.Add(fTarget)
			.End()
			.Add(fTabs, 4)
		.End()
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(B_USE_WINDOW_INSETS, B_USE_HALF_ITEM_SPACING, B_USE_WINDOW_INSETS,
				B_USE_HALF_ITEM_SPACING)
			.Add(fStatus)
		.End();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(KeyMenuBar())
		.AddCards()
			.GetLayout(&fCards)
			.Add(new WelcomeView())
			.Add(game)
		.End();
	fCards->SetVisibleItem((int32)0);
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
	game->AddItem(new BMenuItem("About Space Trader", new BMessage(B_ABOUT_REQUESTED)));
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
	if (NameCommander[0] == '\0' || CurForm == MainForm) {
		fStatus->SetText("");
		return;
	}
	std::string status = std::string("Commander ") + NameCommander + "  ·  Day "
		+ std::to_string(Days) + "  ·  " + std::to_string(Credits) + " credits";
	if (Debt > 0)
		status += "  ·  debt " + std::to_string(Debt);
	status += "  ·  fuel " + std::to_string(GetFuel()) + " parsecs  ·  hull "
		+ std::to_string(GetHullStrength() > 0 ? Ship.Hull * 100 / GetHullStrength() : 0) + "%";
	if (CurForm == EncounterForm)
		status += std::string("  ·  on the way to ") + SolarSystemName[SolarSystem[WarpSystem].NameIndex];
	else
		status += std::string("  ·  docked at ") + SolarSystemName[CURSYSTEM.NameIndex];
	fStatus->SetText(status.c_str());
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
		{
			BAlert* about = new BAlert("About Space Trader",
				"Space Trader\n\n"
				"A port of Space Trader 1.2.2 for Palm OS by Pieter Spronck, "
				"with code by Sam Anderson and Samuel Goldstein.\n\n"
				"Renku OS port: Ian Dumych, with new artwork.\n\n"
				"Distributed under the GNU General Public License, version 2 or later.",
				"OK");
			about->Go(NULL);
			break;
		}
		default:
			BWindow::MessageReceived(message);
	}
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
