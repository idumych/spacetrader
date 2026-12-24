#include "EncounterView.h"

#include <Bitmap.h>
#include <GradientLinear.h>
#include <GradientRadial.h>
#include <GradientRadialFocus.h>
#include <MessageRunner.h>
#include <Shape.h>
#include <Window.h>

#include <math.h>
#include <stdlib.h>

#include <algorithm>

#include "EncounterWindow.h"
#include "Hooks.h"
#include "Messages.h"
#include "ShipArt.h"
#include "Skin.h"
#include "Game.h"

static const bigtime_t kLightInterval = 220000;

// The mockup's canopy at 1x: a steel frame round the glass
static const float kFrameWidth = 16;
static const float kFrameRadius = 24;
static const float kGlassRadius = 16;
static const float kRivetStep = 34;


namespace {

// A small generator of our own: DrawShip reseeds rand()
struct Random {
	uint32 state;

	Random(uint32 seed) : state(seed * 2654435761u + 1) {}

	float Next()
	{
		state = state * 1664525u + 1013904223u;
		return (state >> 8) / 16777216.0f;
	}
};


rgb_color
Rgba(uint8 r, uint8 g, uint8 b, uint8 a = 255)
{
	return make_color(r, g, b, a);
}


rgb_color
WithAlpha(rgb_color c, float alpha)
{
	c.alpha = (uint8)std::max(0.0f, std::min(255.0f, alpha * 255));
	return c;
}


BShape*
RoundRectShape(BRect r, float radius)
{
	// Four quarter circles as Béziers
	const float k = 0.5523f * radius;
	BShape* shape = new BShape;
	shape->MoveTo(BPoint(r.left + radius, r.top));
	shape->LineTo(BPoint(r.right - radius, r.top));
	BPoint cp[3] = {BPoint(r.right - radius + k, r.top), BPoint(r.right, r.top + radius - k),
		BPoint(r.right, r.top + radius)};
	shape->BezierTo(cp);
	shape->LineTo(BPoint(r.right, r.bottom - radius));
	BPoint cp2[3] = {BPoint(r.right, r.bottom - radius + k),
		BPoint(r.right - radius + k, r.bottom), BPoint(r.right - radius, r.bottom)};
	shape->BezierTo(cp2);
	shape->LineTo(BPoint(r.left + radius, r.bottom));
	BPoint cp3[3] = {BPoint(r.left + radius - k, r.bottom), BPoint(r.left, r.bottom - radius + k),
		BPoint(r.left, r.bottom - radius)};
	shape->BezierTo(cp3);
	shape->LineTo(BPoint(r.left, r.top + radius));
	BPoint cp4[3] = {BPoint(r.left, r.top + radius - k), BPoint(r.left + radius - k, r.top),
		BPoint(r.left + radius, r.top)};
	shape->BezierTo(cp4);
	shape->Close();
	return shape;
}


// A soft round light: a radial gradient from `color` to clear
void
Glow(BView* view, BPoint center, float radius, rgb_color color, float midStop = -1,
	float midAlpha = 0)
{
	BGradientRadial gradient(center, radius);
	gradient.AddColor(color, 0);
	if (midStop > 0)
		gradient.AddColor(WithAlpha(color, midAlpha), midStop * 255);
	gradient.AddColor(WithAlpha(color, 0), 255);
	view->FillEllipse(center, radius, radius, gradient);
}


bool
PoliceEncounter()
{
	return ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER;
}


ShipColors
OpponentColors()
{
	if (Opponent.Type == MANTISTYPE || ENCOUNTERMONSTER(EncounterType)
		|| ENCOUNTERDRAGONFLY(EncounterType) || ENCOUNTERSCARAB(EncounterType))
		return kShipCreature;
	if (PoliceEncounter())
		return kShipPolice;
	if (ENCOUNTERPIRATE(EncounterType))
		return kShipPirate;
	if (ENCOUNTERTRADER(EncounterType))
		return kShipTrader;
	return kShipNeutral;
}


// The hull colour of each kind of ship (ShipArt's), for the debris
rgb_color
HullColor(ShipColors colors)
{
	switch (colors) {
		case kShipCommander:	return Rgba(196, 160, 72);
		case kShipPolice:		return Rgba(84, 128, 200);
		case kShipPirate:		return Rgba(168, 56, 48);
		case kShipTrader:		return Rgba(96, 148, 84);
		case kShipCreature:		return Rgba(132, 92, 168);
		default:				return Rgba(150, 156, 168);
	}
}


float
HullFraction(bool commander)
{
	long full = commander ? GetHullStrength() : Shiptype[Opponent.Type].HullStrength;
	long hull = commander ? Ship.Hull : Opponent.Hull;
	return full > 0 ? std::max(0.0f, std::min(1.0f, (float)hull / full)) : 0;
}


float
ShieldFraction(bool commander)
{
	SHIP* ship = commander ? &Ship : &Opponent;
	long full = TotalShields(ship);
	return full > 0 ? (float)TotalShieldStrength(ship) / full : -1;
}


rgb_color
BeamColor(SHIP* ship)
{
	int best = -1;
	for (int i = 0; i < MAXWEAPON; i++)
		best = std::max(best, ship->Weapon[i]);
	switch (best) {
		case BEAMLASERWEAPON:		return Rgba(255, 196, 40);
		case MILITARYLASERWEAPON:	return Rgba(80, 255, 110);
		case MORGANLASERWEAPON:		return Rgba(210, 90, 255);
		default:					return Rgba(255, 70, 50);
	}
}


float
EaseOut(float t)
{
	return 1 - (1 - t) * (1 - t);
}

}	// namespace


EncounterView::EncounterView()
	:
	BView("encounter", B_WILL_DRAW | B_FRAME_EVENTS),
	fPulse(NULL),
	fLightPhase(0),
	fBackground(NULL),
	fOffscreen(NULL),
	fOffscreenView(NULL),
	fShooting(false),
	fCommanderFires(false),
	fOutcome(0),
	fProgress(0),
	fImpact(0),
	fIntact(false),
	fExplosion(1)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


EncounterView::~EncounterView()
{
	delete fPulse;
	delete fBackground;
	delete fOffscreen;
}


void
EncounterView::AttachedToWindow()
{
	BMessage pulse(kMsgAnimate);
	fPulse = new BMessageRunner(BMessenger(this), &pulse, kLightInterval);
	gEncounterView = this;
}


void
EncounterView::DetachedFromWindow()
{
	delete fPulse;
	fPulse = NULL;
	if (gEncounterView == this)
		gEncounterView = NULL;
}


float
EncounterView::_Scale() const
{
	return Skin::Scale();
}


BSize
EncounterView::MinSize()
{
	float s = _Scale();
	return BSize(560 * s, 250 * s);
}


BSize
EncounterView::PreferredSize()
{
	float s = _Scale();
	return BSize(688 * s, 282 * s);
}


void
EncounterView::FrameResized(float width, float height)
{
	delete fBackground;
	fBackground = NULL;
	delete fOffscreen;
	fOffscreen = NULL;
	fOffscreenView = NULL;
	Invalidate();
}


void
EncounterView::MessageReceived(BMessage* message)
{
	if (message->what == kMsgAnimate) {
		// The police lights flash, and the engines flicker
		fLightPhase++;
		Invalidate();
		return;
	}
	BView::MessageReceived(message);
}


BRect
EncounterView::_Glass() const
{
	return Bounds().InsetByCopy(kFrameWidth * _Scale(), kFrameWidth * _Scale());
}


BRect
EncounterView::_ShipFrame(bool commander) const
{
	BRect glass = _Glass();
	float width = std::min(glass.Width() * 0.37f, glass.Height() * 1.0f);
	float height = width * 0.6f;
	float y = glass.top + (glass.Height() - height) / 2;
	float x = commander ? glass.left + glass.Width() * 0.055f
		: glass.right - glass.Width() * 0.055f - width;
	BRect frame(x, y, x + width, y + height);
	if (fShooting && commander != fCommanderFires && fOutcome == kShotHitHull)
		frame.OffsetBy(fShake);
	return frame;
}


BPoint
EncounterView::_TribblePoint(int x, int y) const
{
	BRect glass = _Glass();
	return BPoint(glass.left + x * glass.Width() / 160, glass.top + y * glass.Height() / 160);
}


// What doesn't move: the console round the canopy, its riveted steel frame,
// and the space behind the glass
void
EncounterView::_BuildBackground()
{
	BRect bounds = Bounds();
	fBackground = new BBitmap(bounds.OffsetToCopy(B_ORIGIN), B_RGB32, true);
	BView* view = new BView(fBackground->Bounds(), "background", 0, 0);
	fBackground->Lock();
	fBackground->AddChild(view);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	const float s = _Scale();

	// The console the canopy is set in shows in its corners
	BView* surface = Parent();
	BPoint offset = Frame().LeftTop();
	while (surface != NULL && dynamic_cast<Skin::Surface*>(surface) == NULL) {
		offset = surface->ConvertToParent(offset);
		surface = surface->Parent();
	}
	if (surface != NULL) {
		view->PushState();
		view->SetOrigin(-offset.x, -offset.y);
		static_cast<Skin::Surface*>(surface)->DrawSurface(view,
			bounds.OffsetByCopy(offset));
		view->PopState();
	} else {
		view->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		view->FillRect(bounds);
	}

	// Steel frame: drop shadow, brushed face, outline and lip
	BRect frame = bounds.InsetByCopy(1, 1);
	frame.bottom -= 3 * s;
	view->SetHighColor(0, 0, 0, 90);
	view->FillRoundRect(frame.OffsetByCopy(0, 3 * s), kFrameRadius * s, kFrameRadius * s);
	BGradientLinear steel(frame.LeftTop(), frame.LeftBottom());
	steel.AddColor(Rgba(0xe4, 0xe8, 0xee), 0);
	steel.AddColor(Rgba(0xb9, 0xc0, 0xca), 115);
	steel.AddColor(Rgba(0x9a, 0xa2, 0xae), 140);
	steel.AddColor(Rgba(0xc3, 0xc9, 0xd2), 255);
	view->FillRoundRect(frame, kFrameRadius * s, kFrameRadius * s, steel);
	{
		BShape* clip = RoundRectShape(frame, kFrameRadius * s);
		view->PushState();
		view->ClipToShape(clip);
		Random brush(3);
		for (float x = frame.left; x < frame.right; x += 2) {
			float v = brush.Next();
			view->SetHighColor(v > 0.5f ? Rgba(255, 255, 255, 26) : Rgba(0, 0, 0, 12));
			view->StrokeLine(BPoint(x, frame.top), BPoint(x, frame.bottom));
		}
		view->PopState();
		delete clip;
	}
	view->SetHighColor(0x3c, 0x43, 0x50);
	view->StrokeRoundRect(frame, kFrameRadius * s, kFrameRadius * s);
	BRect lip = frame.InsetByCopy(1, 1);
	view->SetHighColor(255, 255, 255, 200);
	view->StrokeLine(BPoint(lip.left + kFrameRadius * s, lip.top),
		BPoint(lip.right - kFrameRadius * s, lip.top));
	view->SetHighColor(0x6d, 0x74, 0x80, 200);
	view->StrokeLine(BPoint(lip.left + kFrameRadius * s, lip.bottom),
		BPoint(lip.right - kFrameRadius * s, lip.bottom));

	// Rivets every 34 px, 8 px in from the edge
	auto rivet = [&](BPoint p) {
		float r = 3 * s;
		view->SetHighColor(0, 0, 0, 110);
		view->FillEllipse(p + BPoint(0, s), r, r);
		BGradientRadialFocus dome(p, r, p + BPoint(-0.3f * r, -0.4f * r));
		dome.AddColor(Rgba(255, 255, 255), 0);
		dome.AddColor(Rgba(0xa9, 0xb0, 0xbb), 115);
		dome.AddColor(Rgba(0x4d, 0x53, 0x5d), 255);
		view->FillEllipse(p, r, r, dome);
	};
	float inset = 8 * s, step = kRivetStep * s;
	int across = std::max(1, (int)((frame.Width() - 2 * inset) / step));
	float stepX = (frame.Width() - 2 * inset) / across;
	for (int i = 0; i < across; i++) {
		float x = frame.left + inset + stepX * (i + 0.5f);
		rivet(BPoint(x, frame.top + inset));
		rivet(BPoint(x, frame.bottom - inset));
	}
	int down = std::max(1, (int)((frame.Height() - 2 * inset) / step));
	float stepY = (frame.Height() - 2 * inset) / down;
	for (int i = 1; i < down; i++) {
		float y = frame.top + inset + stepY * i;
		rivet(BPoint(frame.left + inset, y));
		rivet(BPoint(frame.right - inset, y));
	}

	// The glass, set into the frame
	BRect glass = _Glass();
	float gr = kGlassRadius * s;
	view->SetHighColor(255, 255, 255, 120);
	view->StrokeRoundRect(glass.InsetByCopy(-1, -1).OffsetByCopy(0, 1), gr + 1, gr + 1);
	BShape* clip = RoundRectShape(glass, gr);
	view->PushState();
	view->ClipToShape(clip);
	float w = glass.Width(), h = glass.Height();
	view->SetHighColor(5, 8, 22);
	view->FillRect(glass);

	// Nebulae: magenta at the top right, teal at the bottom left
	Glow(view, BPoint(glass.left + w * 0.70f, glass.top + h * 0.30f), w * 0.40f,
		Rgba(220, 70, 160, 100));
	Glow(view, BPoint(glass.left + w * 0.25f, glass.top + h * 0.75f), w * 0.36f,
		Rgba(40, 170, 230, 90));
	Glow(view, BPoint(glass.left + w * 0.52f, glass.top + h * 0.15f), w * 0.18f,
		Rgba(120, 80, 220, 40));

	// Stars, a few of them bright and coloured
	Random random(42);
	int count = (int)(260 * w * h / (656.0f * 250 * s * s));
	for (int i = 0; i < count; i++) {
		BPoint p(glass.left + random.Next() * w, glass.top + random.Next() * h);
		float b = random.Next();
		float r = (b > 0.97f ? 1.6f : b > 0.85f ? 1.1f : 0.6f) * s;
		rgb_color c = b > 0.9f ? (random.Next() > 0.5f ? Rgba(0xff, 0xe6, 0xc0)
			: Rgba(0xcf, 0xe4, 0xff)) : Rgba(255, 255, 255);
		if (b > 0.97f)
			Glow(view, p, r * 4, WithAlpha(c, 0.3f));
		view->SetHighColor(WithAlpha(c, 0.35f + b * 0.65f));
		view->FillEllipse(p, r, r);
	}

	// A planet low in the corner, lit from the top right, with its haze
	BPoint planet(glass.left - w * 0.046f, glass.top + h * 1.32f);
	float pr = h * 0.76f;
	Glow(view, planet, pr * 1.06f, Rgba(255, 170, 90, 0), 0.93f, 0.55f);
	BGradientRadialFocus sphere(planet, pr * 1.5f,
		planet + BPoint(pr * 0.24f, -pr * 0.40f));
	sphere.AddColor(Rgba(0xff, 0xd5, 0x9a), 0);
	sphere.AddColor(Rgba(0xe2, 0x79, 0x3a), 90);
	sphere.AddColor(Rgba(0x7a, 0x2a, 0x3e), 190);
	sphere.AddColor(Rgba(0x1c, 0x0a, 0x1e), 255);
	view->FillEllipse(planet, pr, pr, sphere);
	view->SetPenSize(1.5f * s);
	view->SetHighColor(255, 200, 140, 110);
	view->StrokeArc(planet, pr, pr, 10, 75);
	view->SetPenSize(1);

	// The inner shadow of the glass's edge
	for (int i = 0; i < 14; i++) {
		float a = (1 - i / 14.0f);
		view->SetHighColor(0, 0, 0, (uint8)(150 * a * a));
		view->SetPenSize(2 * s);
		BRect ring = glass.InsetByCopy(i * 2 * s, i * 2 * s);
		view->StrokeRoundRect(ring, std::max(1.0f, gr - i * s), std::max(1.0f, gr - i * s));
	}
	view->SetPenSize(1);
	view->PopState();
	delete clip;
	view->SetHighColor(0, 0, 0);
	view->StrokeRoundRect(glass, gr, gr);

	view->Sync();
	fBackground->Unlock();
}


void
EncounterView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	if (!bounds.IsValid() || bounds.Width() < 4 || bounds.Height() < 4)
		return;
	if (fBackground == NULL)
		_BuildBackground();
	if (fOffscreen == NULL) {
		// Each frame is drawn off screen, so the animation doesn't flicker
		fOffscreen = new BBitmap(bounds.OffsetToCopy(B_ORIGIN), B_RGB32, true);
		fOffscreenView = new BView(fOffscreen->Bounds(), "frame", 0, 0);
		fOffscreen->AddChild(fOffscreenView);
	}
	fOffscreen->Lock();
	fOffscreenView->DrawBitmap(fBackground, B_ORIGIN);
	_DrawScene(fOffscreenView);
	fOffscreenView->Sync();
	fOffscreen->Unlock();
	DrawBitmap(fOffscreen, B_ORIGIN);
}


void
EncounterView::_DrawScene(BView* view)
{
	const float s = _Scale();
	BRect glass = _Glass();
	BShape* clip = RoundRectShape(glass, kGlassRadius * s);
	view->PushState();
	view->ClipToShape(clip);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

	// The lit police beacon tints the whole scene red
	bool police = PoliceEncounter();
	if (police && fLightPhase % 2 == 0) {
		float w = glass.Width(), h = glass.Height();
		Glow(view, BPoint(glass.left + w * 0.78f, glass.top + h * 0.2f), w * 0.45f,
			Rgba(255, 40, 40, 44));
	}

	_DrawShip(view, true);
	_DrawShip(view, false);
	if (police)
		_DrawPoliceLights(view);
	_DrawEffects(view);

	// Tribbles the game scattered over the screen
	if (FormPtr form = ScreenForm()) {
		for (int i = 0; i < form->resource->objectCount; i++) {
			const FormObject& o = form->resource->objects[i];
			if (o.id < EncounterTribble0Button
				|| o.id >= EncounterTribble0Button + TRIBBLESONSCREEN || form->hidden[i])
				continue;
			BPoint p = _TribblePoint(o.x, o.y);
			float rx = 7 * s, ry = 5 * s;
			BGradientRadialFocus fur(p, rx * 1.1f, p + BPoint(-rx * 0.3f, -ry * 0.4f));
			fur.AddColor(Rgba(0xe8, 0xbb, 0x84), 0);
			fur.AddColor(Rgba(0x8a, 0x5a, 0x30), 255);
			view->FillEllipse(p, rx, ry, fur);
			view->SetHighColor(0x5a, 0x3c, 0x1e);
			view->StrokeEllipse(p, rx, ry);
		}
	}

	_DrawGlassOverlay(view);
	view->PopState();
	delete clip;
}


void
EncounterView::_DrawShip(BView* view, bool commander)
{
	bool doomed = (commander ? Ship.Hull : Opponent.Hull) <= 0;
	bool target = fShooting && commander != fCommanderFires;
	if (!doomed || (target && fIntact)) {
		_DrawHull(view, commander, !doomed);
		return;
	}
	// The fireball swallows the ship in its first moments
	float t = target ? fExplosion : 1;
	if (t < 0.12f)
		_DrawHull(view, commander, false);
	_DrawWreck(view, commander, t);
}


// A whole ship with its engine flame and, if it has them, its shields
void
EncounterView::_DrawHull(BView* view, bool commander, bool withShields)
{
	const float s = _Scale();
	BRect frame = _ShipFrame(commander);

	// The engine's flame, flickering, behind the ship
	BPoint tail(commander ? frame.left + frame.Width() * 0.03f
		: frame.right - frame.Width() * 0.03f, frame.top + frame.Height() / 2);
	float flicker = 1 + 0.12f * ((fLightPhase * 7 + (commander ? 0 : 3)) % 5 - 2) / 2;
	float fx = frame.Width() * 0.11f * flicker, fy = frame.Height() * 0.11f;
	BGradientRadial flame(tail, fx);
	flame.AddColor(Rgba(255, 240, 200, 242), 0);
	flame.AddColor(Rgba(255, 150, 40, 150), 100);
	flame.AddColor(Rgba(255, 90, 20, 0), 255);
	view->FillEllipse(tail, fx, fy * flicker, flame);

	int type = commander ? Ship.Type : Opponent.Type;
	DrawShip(view, frame, type, commander ? kShipCommander : OpponentColors(), !commander,
		1 - HullFraction(commander));

	// Shields: a bubble, brightest at its rim, as strong as they are
	float shields = withShields ? ShieldFraction(commander) : 0;
	if (shields > 0) {
		BRect bubble = frame.InsetByCopy(-6 * s, -2 * s);
		BPoint center(bubble.left + bubble.Width() / 2, bubble.top + bubble.Height() / 2);
		float k = 0.35f + 0.65f * shields;
		BGradientRadial glow(center, bubble.Width() / 2);
		glow.AddColor(Rgba(80, 190, 255, (uint8)(10 * k)), 140);
		glow.AddColor(Rgba(80, 190, 255, (uint8)(76 * k)), 230);
		glow.AddColor(Rgba(140, 220, 255, (uint8)(166 * k)), 255);
		// The gradient is round: squash it into the bubble's oval
		view->PushState();
		BAffineTransform squash;
		squash.TranslateBy(-center.x, -center.y);
		squash.ScaleBy(1, bubble.Height() / bubble.Width());
		squash.TranslateBy(center.x, center.y);
		view->SetTransform(squash);
		view->FillEllipse(center, bubble.Width() / 2, bubble.Width() / 2, glow);
		view->PopState();
	}
}


// A ship blowing up (t from 0 to 1), and what's left of it afterwards (t = 1)
void
EncounterView::_DrawWreck(BView* view, bool commander, float t)
{
	const float s = _Scale();
	BRect frame = _ShipFrame(commander);
	BPoint center(frame.left + frame.Width() / 2, frame.top + frame.Height() / 2);
	float size = frame.Height();
	rgb_color hull = HullColor(commander ? kShipCommander : OpponentColors());
	float e = EaseOut(t);

	// Smoke drifting apart, and embers glowing in it afterwards
	float smoke = size * (0.35f + 0.5f * e);
	Glow(view, center, smoke, Rgba(70, 60, 64, (uint8)(150 * std::min(1.0f, t * 3))), 0.6f,
		0.35f);
	if (t >= 1)
		Glow(view, center + BPoint(-size * 0.08f, size * 0.04f), size * 0.22f,
			Rgba(255, 110, 40, 70));

	// The fireball: white hot, then orange, then dark red as it spreads
	if (t < 1) {
		float r = size * (0.25f + 0.6f * e);
		float fade = t < 0.45f ? 1 : 1 - (t - 0.45f) / 0.55f;
		BGradientRadial fire(center, r);
		fire.AddColor(Rgba(255, 252, 230, (uint8)(250 * fade * (1 - t * 0.6f))), 0);
		fire.AddColor(Rgba(255, 190, 70, (uint8)(220 * fade)), 70 + 80 * t);
		fire.AddColor(Rgba(220, 60, 20, (uint8)(160 * fade)), 200);
		fire.AddColor(Rgba(120, 20, 10, 0), 255);
		view->FillEllipse(center, r * 1.25f, r, fire);
	}

	// Shards of the hull, flung out and tumbling: red hot at first, then
	// the hull's colour, darkened
	Random random(commander ? 11 : 23);
	float heat = std::max(0.0f, 1 - t * 1.8f);
	auto mix = [heat](uint8 cold, uint8 hot) {
		return (uint8)(cold * 0.9f * (1 - heat) + hot * heat);
	};
	for (int i = 0; i < 16; i++) {
		float angle = random.Next() * 2 * M_PI;
		float distance = size * (0.25f + 0.75f * random.Next()) * (0.15f + 0.85f * e);
		float spin = (random.Next() - 0.5f) * 6;
		float r = size * (0.035f + 0.045f * random.Next());
		float skew = random.Next();
		BPoint p = center + BPoint(cosf(angle) * distance * 1.4f, sinf(angle) * distance);
		float a = angle + spin * e;
		BPoint pts[4];
		for (int j = 0; j < 4; j++) {
			float aj = a + j * M_PI / 2 + (j == 1 ? skew : 0);
			float rj = r * (j % 2 == 0 ? 1.0f : 0.45f);
			pts[j] = p + BPoint(cosf(aj) * rj, sinf(aj) * rj);
		}
		view->SetHighColor(mix(hull.red, 255), mix(hull.green, 170), mix(hull.blue, 60));
		view->FillPolygon(pts, 4);
		view->SetHighColor(20, 16, 18, 220);
		view->StrokePolygon(pts, 4);
		view->SetHighColor(255, 255, 255, (uint8)(70 * (1 - heat)));
		view->StrokeLine(pts[0], pts[1]);
	}
	if (t >= 1)
		return;

	// The shock wave
	float ring = size * (0.3f + 1.1f * e);
	view->SetPenSize(3 * s * (1 - t) + 1);
	view->SetHighColor(200, 235, 255, (uint8)(200 * (1 - t)));
	view->StrokeEllipse(center, ring * 1.3f, ring);
	view->SetPenSize(1);

	// Sparks
	Random embers(commander ? 5 : 7);
	for (int i = 0; i < 28; i++) {
		float angle = embers.Next() * 2 * M_PI;
		float distance = size * (0.3f + embers.Next()) * e * 1.3f;
		BPoint p = center + BPoint(cosf(angle) * distance * 1.3f, sinf(angle) * distance);
		view->SetHighColor(255, (uint8)(220 - 140 * t), 80, (uint8)(255 * (1 - t)));
		view->FillEllipse(p, 1.4f * s, 1.4f * s);
	}

	// The first flash lights up the whole glass
	if (t < 0.18f) {
		view->SetHighColor(255, 240, 210, (uint8)(110 * (1 - t / 0.18f)));
		view->FillRect(_Glass());
	}
}


void
EncounterView::_DrawPoliceLights(BView* view)
{
	BRect frame = _ShipFrame(false);
	if (Opponent.Hull <= 0 && !(fShooting && fIntact))
		return;
	float scale = std::min(frame.Width() / 100, frame.Height() / 60);
	// Two beacons on the opponent's back, flashing in turn
	BPoint red(frame.left + frame.Width() * 0.45f, frame.top + 14 * scale);
	BPoint blue(frame.left + frame.Width() * 0.58f, frame.top + 14 * scale);
	bool redOn = fLightPhase % 2 == 0;
	for (int i = 0; i < 2; i++) {
		BPoint p = i == 0 ? red : blue;
		bool on = (i == 0) == redOn;
		rgb_color c = i == 0 ? Rgba(255, 40, 40) : Rgba(60, 110, 255);
		if (on) {
			Glow(view, p, (i == 0 ? 22 : 16) * scale, WithAlpha(c, 0.85f), 0.4f, 0.35f);
			view->SetHighColor(c);
		} else
			view->SetHighColor(c.red / 3, c.green / 3, c.blue / 3);
		view->FillEllipse(p, 1.5f * scale + 1, scale + 1);
		if (on) {
			view->SetHighColor(255, 255, 255, 150);
			view->StrokeEllipse(p, 1.5f * scale + 1, scale + 1);
		}
	}
}


void
EncounterView::_DrawEffects(BView* view)
{
	if (!fShooting)
		return;
	const float s = _Scale();
	BRect from = _ShipFrame(fCommanderFires);
	BRect to = _ShipFrame(!fCommanderFires);
	BPoint start = ShipNose(from, !fCommanderFires);
	BPoint target(to.left + to.Width() / 2, to.top + to.Height() / 2);
	if (fOutcome == kShotHitShields)
		target.x += fCommanderFires ? -to.Width() / 2 - 6 * s : to.Width() / 2 + 6 * s;
	else if (fOutcome == kShotMissed)
		target.y -= to.Height() * 0.8f;	// passes over the target
	rgb_color color = BeamColor(fCommanderFires ? &Ship : &Opponent);

	if (fProgress < 1) {
		// The bolt travels from the gun to the target
		float head = fProgress, tail = std::max(0.0f, fProgress - 0.35f);
		BPoint a = start + BPoint((target.x - start.x) * tail, (target.y - start.y) * tail);
		BPoint b = start + BPoint((target.x - start.x) * head, (target.y - start.y) * head);
		if (fOutcome == kShotMissed && fProgress > 0.7f)
			b = b + BPoint((b.x - a.x) * 0.6f, (b.y - a.y) * 0.6f);
		Glow(view, start, 10 * s, WithAlpha(color, 0.8f));
		view->SetPenSize(9 * s);
		view->SetHighColor(WithAlpha(color, 0.27f));
		view->StrokeLine(a, b);
		view->SetPenSize(5 * s);
		view->SetHighColor(WithAlpha(color, 0.8f));
		view->StrokeLine(a, b);
		view->SetPenSize(2 * s);
		view->SetHighColor(255, 255, 255, 230);
		view->StrokeLine(a, b);
		view->SetPenSize(1);
	} else if (fOutcome == kShotHitShields) {
		// The shield lights up where it was hit
		BRect bubble = to.InsetByCopy(-6 * s, -2 * s);
		BGradientRadial flash(target, bubble.Height() * 0.9f);
		flash.AddColor(Rgba(170, 230, 255, (uint8)(220 * (1 - fImpact))), 0);
		flash.AddColor(Rgba(90, 190, 255, 0), 255);
		view->FillEllipse(bubble, flash);
	} else if (fOutcome == kShotHitHull && fExplosion >= 1) {
		// A burst and flying sparks
		float r = (6 + 22 * fImpact) * s;
		BGradientRadial burst(target, r);
		burst.AddColor(Rgba(255, 250, 200, (uint8)(240 * (1 - fImpact))), 0);
		burst.AddColor(Rgba(255, 120, 30, (uint8)(160 * (1 - fImpact))), 140);
		burst.AddColor(Rgba(255, 60, 0, 0), 255);
		view->FillEllipse(target, r, r, burst);
		view->SetPenSize(1.5f * s);
		for (const Spark& spark : fSparks) {
			view->SetHighColor(255, 180 - (uint8)(120 * fImpact), 60,
				(uint8)(255 * (1 - fImpact)));
			view->StrokeLine(spark.position, spark.position - spark.velocity);
		}
		view->SetPenSize(1);
	}
}


// What's etched on the canopy: HUD corner brackets and a sight, and the glare
void
EncounterView::_DrawGlassOverlay(BView* view)
{
	const float s = _Scale();
	BRect glass = _Glass();
	float in = 14 * s, len = 16 * s;
	view->SetPenSize(1.2f * s);
	view->SetHighColor(0x7f, 0xe6, 0xff, 140);
	BRect b = glass.InsetByCopy(in, in);
	BPoint corners[4] = {b.LeftTop(), b.RightTop(), b.LeftBottom(), b.RightBottom()};
	for (int i = 0; i < 4; i++) {
		BPoint c = corners[i];
		float dx = i % 2 == 0 ? len : -len, dy = i < 2 ? len : -len;
		view->StrokeLine(c + BPoint(0, dy), c);
		view->StrokeLine(c, c + BPoint(dx, 0));
	}
	BPoint mid(glass.left + glass.Width() / 2, glass.top + glass.Height() / 2);
	view->StrokeLine(mid - BPoint(8 * s, 0), mid + BPoint(8 * s, 0));
	view->StrokeLine(mid - BPoint(0, 8 * s), mid + BPoint(0, 8 * s));
	view->SetPenSize(1);

	// A sheen across the top left of the glass
	BPoint pts[4] = {glass.LeftTop(), glass.LeftTop() + BPoint(glass.Width() * 0.42f, 0),
		glass.LeftTop() + BPoint(glass.Width() * 0.18f, glass.Height() * 0.55f),
		glass.LeftTop() + BPoint(0, glass.Height() * 0.55f)};
	BGradientLinear sheen(glass.LeftTop(), glass.LeftTop()
		+ BPoint(glass.Width() * 0.12f, glass.Height() * 0.5f));
	sheen.AddColor(Rgba(255, 255, 255, 22), 0);
	sheen.AddColor(Rgba(255, 255, 255, 5), 230);
	sheen.AddColor(Rgba(255, 255, 255, 0), 255);
	view->FillPolygon(pts, 4, sheen);
}


void
EncounterView::MouseDown(BPoint where)
{
	// Tribbles squeak when you poke them
	FormPtr form = ScreenForm();
	if (form == NULL)
		return;
	const float s = _Scale();
	for (int i = 0; i < form->resource->objectCount; i++) {
		const FormObject& o = form->resource->objects[i];
		if (o.id < EncounterTribble0Button || o.id >= EncounterTribble0Button + TRIBBLESONSCREEN
			|| form->hidden[i])
			continue;
		BPoint p = _TribblePoint(o.x, o.y);
		if (fabs(where.x - p.x) < 9 * s && fabs(where.y - p.y) < 7 * s) {
			BMessage message(kMsgEncounterButton);
			message.AddInt32("id", o.id);
			Window()->PostMessage(&message);
			return;
		}
	}
}


void
EncounterView::_Frame(bigtime_t duration)
{
	Invalidate();
	Window()->UpdateIfNeeded();
	snooze(duration);
}


void
EncounterView::PlayShot(bool commanderFires, int outcome, long shieldDamage, long hullDamage)
{
	if (Window() == NULL || !Window()->IsLocked())
		return;
	// The game took the damage off already: a ship it destroyed blows up
	// when the bolt gets there
	bool kills = outcome == kShotHitHull && (commanderFires ? Opponent.Hull : Ship.Hull) <= 0;
	fShooting = true;
	fCommanderFires = commanderFires;
	fOutcome = outcome;
	fImpact = 0;
	fShake = BPoint(0, 0);
	fIntact = kills;
	fExplosion = 1;

	const int beamFrames = 16;
	for (int i = 1; i <= beamFrames; i++) {
		fProgress = (float)i / beamFrames * (outcome == kShotMissed ? 1.3f : 1.0f);
		if ((i & 3) == 0)
			fLightPhase++;
		_Frame(16000);
	}
	fProgress = 1;
	// The game took the damage off already; the gauges show it now
	if (EncounterWindow* window = dynamic_cast<EncounterWindow*>(Window()))
		window->UpdateGauges();

	if (kills) {
		fIntact = false;
		const int explosionFrames = 44;
		for (int i = 0; i <= explosionFrames; i++) {
			fExplosion = (float)i / explosionFrames;
			float k = std::max(0.0f, 1 - fExplosion * 2.5f) * 5 * _Scale();
			fShake = BPoint((rand() % 7 - 3) * k / 3, (rand() % 5 - 2) * k / 3);
			if ((i & 3) == 0)
				fLightPhase++;
			_Frame(24000);
		}
		fExplosion = 1;
	} else if (outcome != kShotMissed) {
		BRect to = _ShipFrame(!commanderFires);
		BPoint target(to.left + to.Width() / 2, to.top + to.Height() / 2);
		fSparks.clear();
		if (outcome == kShotHitHull) {
			for (int i = 0; i < 14; i++) {
				float angle = (rand() % 628) / 100.0f;
				float speed = (3 + rand() % 5) * _Scale();
				fSparks.push_back(Spark{target, BPoint(cosf(angle) * speed, sinf(angle) * speed)});
			}
		}
		const int impactFrames = 18;
		for (int i = 1; i <= impactFrames; i++) {
			fImpact = (float)i / impactFrames;
			for (Spark& spark : fSparks)
				spark.position += spark.velocity;
			if (outcome == kShotHitHull)
				fShake = BPoint((rand() % 7 - 3) * (1 - fImpact), (rand() % 5 - 2) * (1 - fImpact));
			if ((i & 3) == 0)
				fLightPhase++;
			_Frame(20000);
		}
	}
	fShooting = false;
	fIntact = false;
	fShake = BPoint(0, 0);
	Invalidate();
	Window()->UpdateIfNeeded();
}
