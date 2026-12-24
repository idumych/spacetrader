// The end of a game: the original's Destroyed, Retire and Utopia screens.
// The Palm showed a picture until the player tapped; this window says what
// happened, and Continue goes on to the final score as the tap did.
#include <LayoutBuilder.h>
#include <Window.h>

#include <math.h>

#include <algorithm>

#include "Hooks.h"
#include "Screens.h"
#include "ShipArt.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

const uint32 kMsgContinue = 'cont';

// The commander's ship as a hologram: in pieces, or at rest
class EndPicture : public HologramView {
public:
	EndPicture(int shipType, bool destroyed)
		:
		HologramView("picture"),
		fShipType(shipType),
		fDestroyed(destroyed)
	{
		SetExplicitMinSize(BSize(Px(300), Px(170)));
	}

	virtual void DrawContent(BRect frame)
	{
		DrawShip(this, frame, fShipType, kShipCommander, false, fDestroyed ? 1.0f : 0.0f);
	}

private:
	int		fShipType;
	bool	fDestroyed;
};


class GameOverWindow : public BWindow, public OverWindow {
public:
						GameOverWindow(BWindow* parent, int formId, int shipType);

	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			void		_Continue();

			char		fEndStatus;
};


GameOverWindow::GameOverWindow(BWindow* parent, int formId, int shipType)
	:
	BWindow(BRect(0, 0, 100, 100), "Game over", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE)
{
	// The three wrappers of RetireDestroyedUtopiaFormHandleEvent
	const char* heading;
	const char* line;
	Style style;
	switch (formId) {
		case UtopiaForm:
			fEndStatus = MOON;
			heading = "Utopia";
			style = kStyleGreen;
			line = "You retire to your moon, to a life of luxury.";
			break;
		case DestroyedForm:
			fEndStatus = KILLED;
			heading = "Destroyed";
			style = kStyleRed;
			line = "Your ship has been destroyed, and you with it.";
			break;
		default:
			fEndStatus = RETIRED;
			heading = "Retired";
			style = kStyleAmber;
			line = "You sell your ship and settle down for the rest of your days.";
			break;
	}

	Label* title = new Label("heading", heading, style, true);
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 22 / 12);
	title->SetFont(&big);
	title->SetAlignment(B_ALIGN_CENTER);
	title->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	Label* text = new Label("text", line, kStyleText);
	text->SetAlignment(B_ALIGN_CENTER);
	text->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	Key* next = new Key("Continue", new BMessage(kMsgContinue), kKeyGreen);
	next->SetExplicitMinSize(BSize(std::max(ceilf(Px(96)), next->PreferredSize().width),
		ceilf(Px(28))));

	ModuleView* module = new ModuleView("module");
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(10))
		.SetInsets(Px(18), Px(18), Px(18), Px(16))
		.Add(new EndPicture(shipType, formId == DestroyedForm))
		.Add(title)
		.Add(text)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(next)
		.End();
	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);
	SetDefaultButton(next);

	ResizeToPreferred();
	if (parent != NULL)
		CenterIn(parent->Frame());
	else
		CenterOnScreen();
}


void
GameOverWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgContinue) {
		_Continue();
		Quit();
		return;
	}
	BWindow::MessageReceived(message);
}


bool
GameOverWindow::QuitRequested()
{
	// Escape or the close button go on, like Continue; when the app quits,
	// the game keeps this as its screen
	if (find_thread(NULL) == Thread())
		_Continue();
	return true;
}


// The tap on the original's screen: the final score and the high scores,
// then the main screen
void
GameOverWindow::_Continue()
{
	Hide();
	CoreLocker lock(gCoreLock);
	EndOfGame(fEndStatus);
}

}	// namespace


void
ShowGameOver(BWindow* parent, int formId)
{
	int shipType;
	{
		CoreLocker lock(gCoreLock);
		shipType = Ship.Type;
	}
	(new GameOverWindow(parent, formId, shipType))->Show();
}
