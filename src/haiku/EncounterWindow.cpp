#include "EncounterWindow.h"

#include <Button.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <MessageRunner.h>
#include <SpaceLayoutItem.h>
#include <TextView.h>

#include <algorithm>
#include <stdio.h>
#include <string>
#include <vector>

#include "EncounterView.h"
#include "Messages.h"
#include "Game.h"

// The Palm's nilEvent came about once a second during an automatic fight
static const bigtime_t kAutoRoundDelay = 900000;


EncounterWindow::EncounterWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 560, 440), "Encounter", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS),
	fAutoRound(NULL),
	fActing(false)
{
	fScene = new EncounterView();
	fText = new BTextView("text");
	fText->MakeEditable(false);
	fText->MakeSelectable(false);
	fText->SetWordWrap(true);
	fText->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fText->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	fText->SetHighUIColor(B_PANEL_TEXT_COLOR);
	font_height fh;
	be_plain_font->GetHeight(&fh);
	fText->SetExplicitMinSize(BSize(400, (fh.ascent + fh.descent + fh.leading) * 5));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fScene)
		.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS)
			.Add(fText)
			.AddGroup(B_HORIZONTAL)
				.GetLayout(&fButtons)
			.End()
		.End();

	if (parent != NULL) {
		BRect frame = parent->Frame();
		MoveTo(frame.left + (frame.Width() - Bounds().Width()) / 2, frame.top + 60);
	}
}


EncounterWindow::~EncounterWindow()
{
	delete fAutoRound;
}


bool
EncounterWindow::QuitRequested()
{
	// The window has no close button, so this is the app quitting: the game
	// saves the encounter and shows it again next time
	return true;
}


void
EncounterWindow::StartEncounter()
{
	{
		CoreLocker lock(gCoreLock);
		ClearScreenText();
		DrawEncounterForm();
	}
	UpdateFromGame();
}


void
EncounterWindow::UpdateFromGame()
{
	// Mid-round (an alert is about to show) the text isn't written yet
	if (fActing) {
		fScene->Invalidate();
		return;
	}
	_ShowText();
	_ShowButtons();
	fScene->Invalidate();
}


void
EncounterWindow::_ShowText()
{
	// The lines the original drew, joined where a sentence goes on
	// Top to bottom: the original doesn't always draw in that order
	std::vector<ScreenTextItem> items(gScreenText, gScreenText + gScreenTextCount);
	std::stable_sort(items.begin(), items.end(),
		[](const ScreenTextItem& a, const ScreenTextItem& b) { return a.y < b.y; });
	std::string text;
	int lastY = -100;
	for (const ScreenTextItem& item : items) {
		if (!text.empty())
			text += item.y - lastY <= 14 && text.back() != '.' && text.back() != '!'
				&& text.back() != '"' ? " " : "\n";
		text += item.text;
		lastY = item.y;
	}
	fText->SetText(text.c_str());
}


void
EncounterWindow::_ShowButtons()
{
	while (BLayoutItem* item = fButtons->RemoveItem((int32)0)) {
		delete item->View();
		delete item;
	}
	FormPtr form = ScreenForm();
	if (form == NULL || form->resource->id != EncounterForm)
		return;
	fButtons->AddItem(BSpaceLayoutItem::CreateGlue());
	BButton* first = NULL;
	for (int i = 0; i < form->resource->objectCount; i++) {
		const FormObject& o = form->resource->objects[i];
		if (o.kind != kObjButton || form->hidden[i] || o.id >= EncounterTribble0Button)
			continue;
		BMessage* message = new BMessage(kMsgEncounterButton);
		message->AddInt32("id", o.id);
		BButton* button = new BButton(o.text, message);
		fButtons->AddView(button);
		if (first == NULL)
			first = button;
	}
	if (first != NULL)
		first->MakeFocus(true);
}


void
EncounterWindow::_Act(int buttonId)
{
	delete fAutoRound;
	fAutoRound = NULL;

	int generation;
	bool automatic;
	{
		CoreLocker lock(gCoreLock);
		generation = gFormGeneration;
		ClearScreenText();
		fActing = true;
		EncounterAction(buttonId);
		fActing = false;
		automatic = AutoAttack || AutoFlee;
		if (gFormGeneration == generation)
			EncounterButtons();
	}
	// When the encounter ended, the main window gets the next screen
	if (gFormGeneration != generation)
		return;
	UpdateFromGame();
	if (automatic) {
		BMessage round(kMsgAutoRound);
		fAutoRound = new BMessageRunner(BMessenger(this), &round, kAutoRoundDelay, 1);
	}
}


void
EncounterWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgEncounterButton:
			_Act(message->GetInt32("id", 0));
			break;
		case kMsgAutoRound:
			_Act(0);
			break;
		case kMsgStartEncounter:
			StartEncounter();
			break;
		case kMsgEndEncounter:
			delete fAutoRound;
			fAutoRound = NULL;
			if (!IsHidden())
				Hide();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}
