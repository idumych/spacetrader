#include "WelcomeView.h"

#include <Bitmap.h>
#include <GradientRadial.h>
#include <LayoutBuilder.h>
#include <Shape.h>

#include <math.h>

#include <algorithm>

#include "Canopy.h"
#include "Messages.h"
#include "ShipArt.h"

using namespace Canopy;
using namespace Skin;


namespace {

// The title screen through the canopy: the commander's ship over a nebula,
// and the game's name on the glass. It doesn't move, so it's drawn once.
class TitleScene : public BView {
public:
	TitleScene()
		:
		BView("title", B_WILL_DRAW | B_FRAME_EVENTS),
		fBitmap(NULL)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~TitleScene()
	{
		delete fBitmap;
	}

	virtual BSize MinSize()
	{
		return BSize(Px(560), Px(360));
	}

	virtual void FrameResized(float width, float height)
	{
		delete fBitmap;
		fBitmap = NULL;
		Invalidate();
	}

	virtual void Draw(BRect updateRect)
	{
		if (fBitmap == NULL)
			_Render();
		if (fBitmap != NULL)
			DrawBitmap(fBitmap, B_ORIGIN);
	}

private:
	void _Render()
	{
		BRect bounds = Bounds();
		if (!bounds.IsValid() || bounds.Width() < 4 || bounds.Height() < 4)
			return;
		fBitmap = new BBitmap(bounds.OffsetToCopy(B_ORIGIN), B_RGB32, true);
		BView* view = new BView(fBitmap->Bounds(), "render", 0, 0);
		fBitmap->Lock();
		fBitmap->AddChild(view);
		view->SetDrawingMode(B_OP_ALPHA);
		view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		DrawSurfaceBehind(view, this);
		DrawFrame(view, bounds);
		BRect glass = Glass(bounds);
		DrawSpace(view, glass, 7);

		BShape* clip = RoundRectShape(glass, GlassRadius());
		view->PushState();
		view->ClipToShape(clip);
		float w = glass.Width(), h = glass.Height();

		// The name, glowing amber, and what the game is about, under the
		// ship; all three in the middle of the glass
		BFont title(be_bold_font);
		title.SetSize(be_bold_font->Size() * 3.2f);
		font_height fh;
		title.GetHeight(&fh);
		BFont plain(be_plain_font);
		plain.SetSize(be_plain_font->Size() * 1.1f);
		float width = std::min(w * 0.5f, h * 0.55f / 0.6f);
		float text = Px(18) + fh.ascent + fh.descent + Px(26);
		float top = glass.top + std::max(Px(10), (h - width * 0.6f - text) / 2 - Px(10));

		// The commander's Wasp, its engine lit
		BRect ship(glass.left + (w - width) / 2, top, 0, 0);
		ship.right = ship.left + width;
		ship.bottom = ship.top + width * 0.6f;
		BPoint tail(ship.left + width * 0.03f, ship.top + ship.Height() / 2);
		float fx = width * 0.13f, fy = ship.Height() * 0.12f;
		BGradientRadial flame(tail, fx);
		flame.AddColor(Rgba(255, 240, 200, 242), 0);
		flame.AddColor(Rgba(255, 150, 40, 150), 100);
		flame.AddColor(Rgba(255, 90, 20, 0), 255);
		view->FillEllipse(tail, fx, fy, flame);
		DrawShip(view, ship, 9, kShipCommander, false);

		view->SetFont(&title);
		const char* name = "Space Trader";
		BPoint where(glass.left + (w - title.StringWidth(name)) / 2,
			ship.bottom + Px(18) + fh.ascent);
		for (int i = 3; i >= 1; i--) {
			view->SetHighColor(255, 160, 40, 18);
			for (int a = 0; a < 8; a++) {
				float angle = a * M_PI / 4;
				view->DrawString(name, where + BPoint(cosf(angle) * i * Px(1.5f),
					sinf(angle) * i * Px(1.5f)));
			}
		}
		DrawGlowString(view, name, where, kAmber);

		view->SetFont(&plain);
		const char* line = "Trade, fight and fly your way to a fortune among 120 systems.";
		DrawGlowString(view, line, BPoint(glass.left + (w - plain.StringWidth(line)) / 2,
			where.y + fh.descent + Px(26)), Rgba(0xcf, 0xe4, 0xff));

		view->PopState();
		delete clip;
		DrawMarkings(view, glass, false);

		view->Sync();
		fBitmap->Unlock();
	}

	BBitmap*	fBitmap;
};

}	// namespace


WelcomeView::WelcomeView()
	:
	ConsoleView("welcome")
{
	fNewGame = new Key("New game", new BMessage(kMsgNewGame), kKeyGreen);
	fNewGame->SetExplicitSize(BSize(std::max(Px(140),
		ceilf(be_bold_font->StringWidth("New game") + Px(40))), ceilf(Px(32))));
	BLayoutBuilder::Group<>(this, B_VERTICAL, Px(14))
		.SetInsets(Px(16), Px(16), Px(16), Px(20))
		.Add(new TitleScene(), 1)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fNewGame)
			.AddGlue()
		.End();
}


void
WelcomeView::AttachedToWindow()
{
	ConsoleView::AttachedToWindow();
	fNewGame->MakeFocus(true);
}
