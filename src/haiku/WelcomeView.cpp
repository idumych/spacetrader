#include "WelcomeView.h"

#include <Button.h>
#include <LayoutBuilder.h>

#include <stdlib.h>

#include <algorithm>

#include "Messages.h"
#include "ShipArt.h"
#include "Game.h"


WelcomeView::WelcomeView()
	:
	BView("welcome", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	fNewGame = new BButton("New game", new BMessage(kMsgNewGame));
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.AddGlue(3)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fNewGame)
			.AddGlue()
		.End()
		.AddGlue(1);
}


void
WelcomeView::AttachedToWindow()
{
	fNewGame->MakeFocus(true);
}


void
WelcomeView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	SetHighColor(8, 10, 24);
	FillRect(updateRect);
	srand(7);
	for (int i = 0; i < 260; i++) {
		BPoint p(bounds.left + rand() % (int)(bounds.Width() + 1),
			bounds.top + rand() % (int)(bounds.Height() + 1));
		uint8 v = 110 + rand() % 140;
		SetHighColor(v, v, v + (255 - v) / 3);
		FillRect(BRect(p, p));
	}

	float width = std::min(bounds.Width() * 0.5f, 420.0f);
	BRect ship(bounds.left + (bounds.Width() - width) / 2, bounds.top + bounds.Height() * 0.14f,
		0, 0);
	ship.right = ship.left + width;
	ship.bottom = ship.top + width * 0.6f;
	DrawShip(this, ship, 9, kShipCommander, false);

	BFont font(be_bold_font);
	font.SetSize(be_bold_font->Size() * 3);
	SetFont(&font);
	SetHighColor(240, 210, 120);
	const char* title = "Space Trader";
	DrawString(title, BPoint(bounds.left + (bounds.Width() - StringWidth(title)) / 2,
		ship.bottom + font.Size() * 1.4f));
	BFont plain(be_plain_font);
	SetFont(&plain);
	SetHighColor(190, 196, 220);
	const char* line = "Trade, fight and fly your way to a fortune among 120 systems.";
	DrawString(line, BPoint(bounds.left + (bounds.Width() - StringWidth(line)) / 2,
		ship.bottom + font.Size() * 1.4f + plain.Size() * 2.2f));
}
