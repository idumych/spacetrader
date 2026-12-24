// The end of a game: the original's Destroyed, Retire and Utopia screens.
// The Palm showed a picture until the player tapped; this window says what
// happened, and Continue goes on to the final score as the tap did.
#include <Button.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <Window.h>

#include <algorithm>

#include "Hooks.h"
#include "Screens.h"
#include "ShipArt.h"
#include "Game.h"

namespace {

const uint32 kMsgContinue = 'cont';

// The commander's ship: in pieces, or at rest
class EndPicture : public BView {
public:
	EndPicture(int shipType, bool destroyed)
		:
		BView("picture", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fShipType(shipType),
		fDestroyed(destroyed)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(240, 144));
	}

	virtual void Draw(BRect updateRect)
	{
		BRect bounds = Bounds();
		float width = std::min(bounds.Width(), bounds.Height() / 0.6f);
		BRect frame(0, 0, width, width * 0.6f);
		frame.OffsetTo(bounds.left + (bounds.Width() - width) / 2,
			bounds.top + (bounds.Height() - frame.Height()) / 2);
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
	switch (formId) {
		case UtopiaForm:
			fEndStatus = MOON;
			heading = "Utopia";
			line = "You retire to your moon, to a life of luxury.";
			break;
		case DestroyedForm:
			fEndStatus = KILLED;
			heading = "Destroyed";
			line = "Your ship has been destroyed, and you with it.";
			break;
		default:
			fEndStatus = RETIRED;
			heading = "Retired";
			line = "You sell your ship and settle down for the rest of your days.";
			break;
	}

	BStringView* title = new BStringView("heading", heading);
	BFont big(be_bold_font);
	big.SetSize(be_bold_font->Size() * 1.8f);
	title->SetFont(&big);
	title->SetExplicitAlignment(BAlignment(B_ALIGN_CENTER, B_ALIGN_VERTICAL_CENTER));
	BStringView* text = new BStringView("text", line);
	text->SetExplicitAlignment(BAlignment(B_ALIGN_CENTER, B_ALIGN_VERTICAL_CENTER));
	BButton* next = new BButton("Continue", new BMessage(kMsgContinue));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(new EndPicture(shipType, formId == DestroyedForm))
		.Add(title)
		.Add(text)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(next)
		.End();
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
