#include "EncounterView.h"

#include <GradientRadial.h>
#include <MessageRunner.h>
#include <Window.h>

#include <math.h>
#include <stdlib.h>

#include <algorithm>

#include "Hooks.h"
#include "Messages.h"
#include "ShipArt.h"
#include "Game.h"

static const bigtime_t kLightInterval = 220000;


EncounterView::EncounterView()
	:
	BView("encounter", B_WILL_DRAW | B_FRAME_EVENTS),
	fPulse(NULL),
	fLightPhase(0),
	fShooting(false),
	fCommanderFires(false),
	fOutcome(0),
	fProgress(0),
	fImpact(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	srand(4242);
	for (int i = 0; i < 140; i++)
		fStars.push_back(BPoint((rand() % 1000) / 1000.0f, (rand() % 1000) / 1000.0f));
}


EncounterView::~EncounterView()
{
	delete fPulse;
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


BSize
EncounterView::MinSize()
{
	return BSize(520, 220);
}


void
EncounterView::MessageReceived(BMessage* message)
{
	if (message->what == kMsgAnimate) {
		if (ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER) {
			fLightPhase++;
			Invalidate();
		}
		return;
	}
	BView::MessageReceived(message);
}


BRect
EncounterView::_ShipFrame(bool commander) const
{
	BRect bounds = Bounds();
	float width = std::min(bounds.Width() * 0.34f, 240.0f);
	float height = width * 0.6f;
	float y = bounds.top + (bounds.Height() - height) / 2 - 8;
	float x = commander ? bounds.left + bounds.Width() * 0.06f
		: bounds.right - bounds.Width() * 0.06f - width;
	BRect frame(x, y, x + width, y + height);
	if (fShooting && commander != fCommanderFires && fOutcome == kShotHitHull)
		frame.OffsetBy(fShake);
	return frame;
}


static ShipColors
OpponentColors()
{
	if (Opponent.Type == MANTISTYPE || ENCOUNTERMONSTER(EncounterType)
		|| ENCOUNTERDRAGONFLY(EncounterType) || ENCOUNTERSCARAB(EncounterType))
		return kShipCreature;
	if (ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER)
		return kShipPolice;
	if (ENCOUNTERPIRATE(EncounterType))
		return kShipPirate;
	if (ENCOUNTERTRADER(EncounterType))
		return kShipTrader;
	return kShipNeutral;
}


static float
HullFraction(bool commander)
{
	long full = commander ? GetHullStrength() : Shiptype[Opponent.Type].HullStrength;
	long hull = commander ? Ship.Hull : Opponent.Hull;
	return full > 0 ? std::max(0.0f, std::min(1.0f, (float)hull / full)) : 0;
}


static float
ShieldFraction(bool commander)
{
	SHIP* ship = commander ? &Ship : &Opponent;
	long full = TotalShields(ship);
	return full > 0 ? (float)TotalShieldStrength(ship) / full : -1;
}


void
EncounterView::Draw(BRect updateRect)
{
	// Space, with stars that don't move
	BRect bounds = Bounds();
	SetHighColor(8, 10, 24);
	FillRect(updateRect);
	for (size_t i = 0; i < fStars.size(); i++) {
		BPoint p(bounds.left + fStars[i].x * bounds.Width(),
			bounds.top + fStars[i].y * bounds.Height());
		uint8 v = 120 + (i * 37) % 120;
		SetHighColor(v, v, std::min(255, v + 30));
		FillRect(BRect(p, p));
	}

	_DrawShip(true);
	_DrawShip(false);
	_DrawPoliceLights();
	_DrawEffects();
	_DrawGauges(true);
	_DrawGauges(false);

	// Tribbles the game scattered over the screen
	if (FormPtr form = ScreenForm()) {
		for (int i = 0; i < form->resource->objectCount; i++) {
			const FormObject& o = form->resource->objects[i];
			if (o.id < EncounterTribble0Button
				|| o.id >= EncounterTribble0Button + TRIBBLESONSCREEN || form->hidden[i])
				continue;
			BPoint p(bounds.left + o.x * bounds.Width() / 160,
				bounds.top + o.y * bounds.Height() / 160);
			SetHighColor(196, 150, 96);
			FillEllipse(p, 7, 5);
			SetHighColor(90, 60, 30);
			StrokeEllipse(p, 7, 5);
		}
	}
}


void
EncounterView::_DrawShip(bool commander)
{
	BRect frame = _ShipFrame(commander);
	if ((commander ? Ship.Hull : Opponent.Hull) <= 0) {
		// Destroyed: what's left is a fading fireball
		BPoint center(frame.left + frame.Width() / 2, frame.top + frame.Height() / 2);
		float r = frame.Height() * 0.55f;
		SetDrawingMode(B_OP_ALPHA);
		BGradientRadial fire(center, r);
		fire.AddColor(make_color(255, 240, 180, 220), 0);
		fire.AddColor(make_color(255, 130, 40, 170), 110);
		fire.AddColor(make_color(120, 30, 10, 0), 255);
		FillEllipse(center, r * 1.3f, r, fire);
		SetDrawingMode(B_OP_COPY);
		return;
	}
	int type = commander ? Ship.Type : Opponent.Type;
	DrawShip(this, frame, type, commander ? kShipCommander : OpponentColors(), !commander,
		1 - HullFraction(commander));

	// Shields: a bubble as strong as they are
	float shields = ShieldFraction(commander);
	if (shields > 0) {
		SetDrawingMode(B_OP_ALPHA);
		BRect bubble = frame.InsetByCopy(-10, -6);
		BGradientRadial glow(bubble.LeftTop() + BPoint(bubble.Width() / 2, bubble.Height() / 2),
			bubble.Width() / 2);
		glow.AddColor(make_color(90, 190, 255, 0), 150);
		glow.AddColor(make_color(90, 190, 255, (uint8)(30 + 70 * shields)), 255);
		FillEllipse(bubble, glow);
		SetDrawingMode(B_OP_COPY);
	}
}


void
EncounterView::_DrawPoliceLights()
{
	if (!(ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER))
		return;
	BRect frame = _ShipFrame(false);
	float scale = std::min(frame.Width() / 100, frame.Height() / 60);
	// Two beacons on the opponent's back, flashing in turn
	BPoint red(frame.left + frame.Width() * 0.45f, frame.top + 14 * scale);
	BPoint blue(frame.left + frame.Width() * 0.58f, frame.top + 14 * scale);
	bool redOn = fLightPhase % 2 == 0;
	SetDrawingMode(B_OP_ALPHA);
	for (int i = 0; i < 2; i++) {
		BPoint p = i == 0 ? red : blue;
		bool on = (i == 0) == redOn;
		rgb_color c = i == 0 ? make_color(255, 40, 40) : make_color(60, 110, 255);
		if (on) {
			float r = 22 * scale / 2;
			BGradientRadial halo(p, r);
			halo.AddColor(make_color(c.red, c.green, c.blue, 200), 0);
			halo.AddColor(make_color(c.red, c.green, c.blue, 0), 255);
			FillEllipse(p, r, r, halo);
		}
		SetHighColor(on ? c : make_color(c.red / 3, c.green / 3, c.blue / 3));
		FillEllipse(p, 3 * scale / 2 + 1, 2 * scale / 2 + 1);
	}
	SetDrawingMode(B_OP_COPY);
}


static rgb_color
BeamColor(SHIP* ship)
{
	int best = -1;
	for (int i = 0; i < MAXWEAPON; i++)
		best = std::max(best, ship->Weapon[i]);
	switch (best) {
		case BEAMLASERWEAPON:		return make_color(255, 196, 40);
		case MILITARYLASERWEAPON:	return make_color(80, 255, 110);
		case MORGANLASERWEAPON:		return make_color(210, 90, 255);
		default:					return make_color(255, 70, 50);
	}
}


void
EncounterView::_DrawEffects()
{
	if (!fShooting)
		return;
	BRect from = _ShipFrame(fCommanderFires);
	BRect to = _ShipFrame(!fCommanderFires);
	BPoint start = ShipNose(from, !fCommanderFires);
	BPoint target(to.left + to.Width() / 2, to.top + to.Height() / 2);
	if (fOutcome == kShotHitShields)
		target.x += fCommanderFires ? -to.Width() / 2 - 6 : to.Width() / 2 + 6;
	else if (fOutcome == kShotMissed)
		target.y -= to.Height() * 0.8f;	// passes over the target
	rgb_color color = BeamColor(fCommanderFires ? &Ship : &Opponent);

	SetDrawingMode(B_OP_ALPHA);
	if (fProgress < 1) {
		// The bolt travels from the gun to the target
		float head = fProgress, tail = std::max(0.0f, fProgress - 0.35f);
		BPoint a = start + BPoint((target.x - start.x) * tail, (target.y - start.y) * tail);
		BPoint b = start + BPoint((target.x - start.x) * head, (target.y - start.y) * head);
		if (fOutcome == kShotMissed && fProgress > 0.7f)
			b = b + BPoint((b.x - a.x) * 0.6f, (b.y - a.y) * 0.6f);
		SetPenSize(9);
		SetHighColor(color.red, color.green, color.blue, 70);
		StrokeLine(a, b);
		SetPenSize(5);
		SetHighColor(color.red, color.green, color.blue, 200);
		StrokeLine(a, b);
		SetPenSize(2);
		SetHighColor(255, 255, 255, 230);
		StrokeLine(a, b);
		SetPenSize(1);
	} else if (fOutcome == kShotHitShields) {
		// The shield lights up where it was hit
		BRect bubble = to.InsetByCopy(-10, -6);
		BGradientRadial flash(target, bubble.Height() * 0.9f);
		flash.AddColor(make_color(170, 230, 255, (uint8)(220 * (1 - fImpact))), 0);
		flash.AddColor(make_color(90, 190, 255, 0), 255);
		FillEllipse(bubble, flash);
	} else if (fOutcome == kShotHitHull) {
		// A burst and flying sparks
		float r = 6 + 22 * fImpact;
		BGradientRadial burst(target, r);
		burst.AddColor(make_color(255, 250, 200, (uint8)(240 * (1 - fImpact))), 0);
		burst.AddColor(make_color(255, 120, 30, (uint8)(160 * (1 - fImpact))), 140);
		burst.AddColor(make_color(255, 60, 0, 0), 255);
		FillEllipse(target, r, r, burst);
		for (const Spark& s : fSparks) {
			SetHighColor(255, 180 - (uint8)(120 * fImpact), 60, (uint8)(255 * (1 - fImpact)));
			StrokeLine(s.position, s.position - s.velocity);
		}
	}
	SetDrawingMode(B_OP_COPY);
}


void
EncounterView::_DrawGauges(bool commander)
{
	BRect frame = _ShipFrame(commander);
	font_height fh;
	GetFontHeight(&fh);
	float y = frame.bottom + 14;
	float width = frame.Width() * 0.8f;
	float x = frame.left + (frame.Width() - width) / 2;

	auto gauge = [&](const char* label, float fraction, rgb_color color) {
		SetHighColor(200, 204, 220);
		DrawString(label, BPoint(x, y + fh.ascent - 1));
		float labelWidth = StringWidth("Shields ");
		BRect bar(x + labelWidth, y + 1, x + width, y + fh.ascent);
		SetHighColor(40, 44, 64);
		FillRect(bar);
		BRect filled = bar;
		filled.right = bar.left + (bar.Width()) * fraction;
		SetHighColor(color);
		if (fraction > 0)
			FillRect(filled);
		SetHighColor(110, 116, 140);
		StrokeRect(bar);
		y += fh.ascent + fh.descent + 4;
	};
	float hull = HullFraction(commander);
	gauge("Hull", hull, hull > 0.5f ? make_color(90, 200, 100)
		: (hull > 0.25f ? make_color(230, 190, 60) : make_color(230, 70, 60)));
	float shields = ShieldFraction(commander);
	if (shields >= 0)
		gauge("Shields", shields, make_color(90, 170, 255));
}


void
EncounterView::MouseDown(BPoint where)
{
	// Tribbles squeak when you poke them
	FormPtr form = ScreenForm();
	if (form == NULL)
		return;
	BRect bounds = Bounds();
	for (int i = 0; i < form->resource->objectCount; i++) {
		const FormObject& o = form->resource->objects[i];
		if (o.id < EncounterTribble0Button || o.id >= EncounterTribble0Button + TRIBBLESONSCREEN
			|| form->hidden[i])
			continue;
		BPoint p(bounds.left + o.x * bounds.Width() / 160,
			bounds.top + o.y * bounds.Height() / 160);
		if (fabs(where.x - p.x) < 9 && fabs(where.y - p.y) < 7) {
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
	fShooting = true;
	fCommanderFires = commanderFires;
	fOutcome = outcome;
	fImpact = 0;
	fShake = BPoint(0, 0);

	const int beamFrames = 16;
	for (int i = 1; i <= beamFrames; i++) {
		fProgress = (float)i / beamFrames * (outcome == kShotMissed ? 1.3f : 1.0f);
		if ((i & 3) == 0)
			fLightPhase++;
		_Frame(16000);
	}
	fProgress = 1;

	if (outcome != kShotMissed) {
		BRect to = _ShipFrame(!commanderFires);
		BPoint target(to.left + to.Width() / 2, to.top + to.Height() / 2);
		fSparks.clear();
		if (outcome == kShotHitHull) {
			for (int i = 0; i < 14; i++) {
				float angle = (rand() % 628) / 100.0f;
				float speed = 3 + rand() % 5;
				fSparks.push_back(Spark{target, BPoint(cosf(angle) * speed, sinf(angle) * speed)});
			}
		}
		const int impactFrames = 18;
		for (int i = 1; i <= impactFrames; i++) {
			fImpact = (float)i / impactFrames;
			for (Spark& s : fSparks)
				s.position += s.velocity;
			if (outcome == kShotHitHull)
				fShake = BPoint((rand() % 7 - 3) * (1 - fImpact), (rand() % 5 - 2) * (1 - fImpact));
			if ((i & 3) == 0)
				fLightPhase++;
			_Frame(20000);
		}
	}
	fShooting = false;
	fShake = BPoint(0, 0);
	Invalidate();
	Window()->UpdateIfNeeded();
}
