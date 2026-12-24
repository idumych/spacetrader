// A special event: the original's Special Event screen, the system's offer
// or message with Yes and No, or OK
#include <Button.h>
#include <LayoutBuilder.h>
#include <TextView.h>
#include <Window.h>

#include <string>

#include "FormDialog.h"
#include "Hooks.h"
#include "Screens.h"
#include "Game.h"

namespace {

const uint32 kMsgAnswer = 'answ';	// "id": a SpecialEvent*Button

class SpecialEventWindow : public BWindow, public OverWindow {
public:
						SpecialEventWindow(BWindow* parent, const char* title,
							const char* text, bool justAMessage);

	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			bool		_Answer(int buttonId);

			int			fDismissButton;
};


BButton*
AnswerButton(const char* label, int id)
{
	BMessage* message = new BMessage(kMsgAnswer);
	message->AddInt32("id", id);
	return new BButton(label, message);
}


// The original's DrawSpecialEventForm
SpecialEventWindow::SpecialEventWindow(BWindow* parent, const char* title, const char* text,
		bool justAMessage)
	:
	BWindow(BRect(0, 0, 100, 100), title, B_TITLED_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fDismissButton(justAMessage ? SpecialEventOKButton : SpecialEventNoButton)
{
	BTextView* page = new BTextView("text");
	page->SetText(text);
	page->MakeEditable(false);
	page->MakeSelectable(false);
	page->SetWordWrap(true);
	page->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	page->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	page->SetHighUIColor(B_PANEL_TEXT_COLOR);
	page->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 34, B_SIZE_UNSET));

	BGroupLayout* buttons;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(page)
		.AddGroup(B_HORIZONTAL)
			.GetLayout(&buttons)
			.AddGlue()
		.End();

	BButton* defaultButton;
	if (justAMessage) {
		defaultButton = AnswerButton("OK", SpecialEventOKButton);
		buttons->AddView(defaultButton);
	} else {
		// No is the Palm form's default, but Yes is what the player came for
		buttons->AddView(AnswerButton("No", SpecialEventNoButton));
		defaultButton = AnswerButton("Yes", SpecialEventYesButton);
		buttons->AddView(defaultButton);
	}
	SetDefaultButton(defaultButton);

	ResizeToPreferred();
	if (parent != NULL)
		CenterIn(parent->Frame());
	else
		CenterOnScreen();
}


void
SpecialEventWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgAnswer) {
		if (_Answer(message->GetInt32("id", fDismissButton)))
			Quit();
		return;
	}
	BWindow::MessageReceived(message);
}


bool
SpecialEventWindow::QuitRequested()
{
	// Escape or the close button answer No (or OK); when the app quits, the
	// game keeps the event as its screen
	if (find_thread(NULL) == Thread())
		_Answer(fDismissButton);
	return true;
}


// Whether the game moved on: without the money for the offer, it stays
bool
SpecialEventWindow::_Answer(int buttonId)
{
	CoreLocker lock(gCoreLock);
	int generation = gFormGeneration;
	SpecialEventAction(buttonId);
	return gFormGeneration != generation;
}

}	// namespace


void
ShowSpecialEvent(BWindow* parent)
{
	std::string title, text;
	bool justAMessage;
	{
		CoreLocker lock(gCoreLock);
		if (CURSYSTEM.Special < 0) {
			// Nothing here (any more): back to the system, as the original's No
			SpecialEventAction(SpecialEventNoButton);
			return;
		}
		const SPECIALEVENT& event = SpecialEvent[CURSYSTEM.Special];
		title = SentenceCase(event.Title).String();
		text = FindString(event.QuestStringID);
		for (char& c : text) {
			if (c == '\r')
				c = '\n';
		}
		justAMessage = event.JustAMessage;
	}
	(new SpecialEventWindow(parent, title.c_str(), text.c_str(), justAMessage))->Show();
}
