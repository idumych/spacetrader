// A special event: the original's Special Event screen, the system's offer
// or message with Yes and No, or OK
#include <LayoutBuilder.h>
#include <Window.h>

#include <math.h>

#include <algorithm>
#include <string>

#include "FormDialog.h"
#include "Hooks.h"
#include "Screens.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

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


Key*
AnswerButton(const char* label, int id, KeyColor color)
{
	BMessage* message = new BMessage(kMsgAnswer);
	message->AddInt32("id", id);
	Key* key = new Key(label, message, color);
	key->SetExplicitMinSize(BSize(std::max(ceilf(Px(96)), key->PreferredSize().width),
		ceilf(Px(28))));
	return key;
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
	// The message on the console's LCD, the event's name over it
	Label* heading = new Label("title", title, kStyleLcd, true);
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 14 / 12);
	heading->SetFont(&big);
	heading->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	TextBlock* page = new TextBlock("text", be_plain_font->StringWidth("m") * 34, kStyleLcd);
	page->SetText(text);
	LcdView* lcd = new LcdView("lcd");
	BLayoutBuilder::Group<>(lcd, B_VERTICAL, Px(8))
		.SetInsets(Px(16), Px(12), Px(16), Px(12))
		.Add(heading)
		.Add(page)
		.AddGlue();

	BGroupLayout* buttons;
	ModuleView* module = new ModuleView("module");
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(14))
		.SetInsets(Px(18), Px(18), Px(18), Px(16))
		.Add(lcd)
		.AddGroup(B_HORIZONTAL, Px(10))
			.GetLayout(&buttons)
			.AddGlue()
		.End();
	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);

	Key* defaultButton;
	if (justAMessage) {
		defaultButton = AnswerButton("OK", SpecialEventOKButton, kKeyGreen);
		buttons->AddView(defaultButton);
	} else {
		// No is the Palm form's default, but Yes is what the player came for
		buttons->AddView(AnswerButton("No", SpecialEventNoButton, kKeyPlain));
		defaultButton = AnswerButton("Yes", SpecialEventYesButton, kKeyGreen);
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
