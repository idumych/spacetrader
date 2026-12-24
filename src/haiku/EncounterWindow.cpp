#include "EncounterWindow.h"

#include <Button.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <MessageRunner.h>
#include <SpaceLayoutItem.h>
#include <TextView.h>

#include <string>

#include "EncounterView.h"
#include "Messages.h"
#include "Game.h"

// The Palm's nilEvent came about once a second during an automatic fight
static const bigtime_t kAutoRoundDelay = 900000;


EncounterWindow::EncounterWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 560, 440), "Encounter", B_TITLED_WINDOW_LOOK,
		B_MODAL_APP_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS),
	fAutoRound(NULL)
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
	// Encounters end through the game, not by closing the window
	return false;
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
	_ShowText();
	_ShowButtons();
	fScene->Invalidate();
}


void
EncounterWindow::_ShowText()
{
	// The lines the original drew, joined where a sentence goes on
	std::string text;
	int lastY = -100;
	for (int i = 0; i < gScreenTextCount; i++) {
		const ScreenTextItem& item = gScreenText[i];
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
		EncounterAction(buttonId);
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
