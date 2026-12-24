#include "ChartView.h"

#include <GradientLinear.h>
#include <GradientRadial.h>
#include <LayoutBuilder.h>
#include <Window.h>

#include <math.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Game.h"

using namespace Skin;

namespace {

// The bezel round the screen, and the space round the galaxy on it
const float kBezel = 18;
const float kMargin = 12;


rgb_color
Rgb(uint8 r, uint8 g, uint8 b, uint8 a = 255)
{
	return make_color(r, g, b, a);
}


// A circle of short dashes (StrokeEllipse has no dash pattern)
void
DashedCircle(BView* view, BPoint center, float radius, float dash, float gap)
{
	if (radius <= 0)
		return;
	float step = (dash + gap) / radius * 180 / M_PI;
	float arc = dash / radius * 180 / M_PI;
	for (float a = 0; a < 360 - step / 2; a += step)
		view->StrokeArc(center, radius, radius, a, arc);
}


void
DashedLine(BView* view, BPoint from, BPoint to, float dash, float gap)
{
	BPoint d = to - from;
	float length = sqrtf(d.x * d.x + d.y * d.y);
	if (length < 1)
		return;
	BPoint unit(d.x / length, d.y / length);
	for (float s = 0; s < length; s += dash + gap) {
		float e = std::min(s + dash, length);
		view->StrokeLine(from + BPoint(unit.x * s, unit.y * s), from + BPoint(unit.x * e, unit.y * e));
	}
}


int
WormholeExit(int i)
{
	return Wormhole[i < MAXWORMHOLE - 1 ? i + 1 : 0];
}


bool
Playing()
{
	return NameCommander[0] != '\0' && CurForm != MainForm;
}

}	// namespace


ChartView::ChartView()
	:
	BView("chart", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fHover(-1)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
ChartView::MinSize()
{
	float frame = 2 * Px(kBezel + kMargin);
	return BSize(ceilf(GALAXYWIDTH * 2.0f * Scale() + frame),
		ceilf(GALAXYHEIGHT * 2.0f * Scale() + frame));
}


BSize
ChartView::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED);
}


BSize
ChartView::PreferredSize()
{
	float frame = 2 * Px(kBezel + kMargin);
	return BSize(ceilf(GALAXYWIDTH * 2.6f * Scale() + frame),
		ceilf(GALAXYHEIGHT * 2.95f * Scale() + frame));
}


BRect
ChartView::_Screen() const
{
	BRect screen = Bounds().InsetByCopy(Px(kBezel), Px(kBezel));
	screen.bottom -= Px(3);		// the bezel's shadow
	return screen;
}


float
ChartView::_Scale() const
{
	BRect galaxy = _Screen().InsetByCopy(Px(kMargin), Px(kMargin));
	return std::min(galaxy.Width() / GALAXYWIDTH, galaxy.Height() / GALAXYHEIGHT);
}


// The galaxy keeps its shape, centred on the screen
BPoint
ChartView::_Place(int system) const
{
	BRect galaxy = _Screen().InsetByCopy(Px(kMargin), Px(kMargin));
	float scale = _Scale();
	float left = galaxy.left + (galaxy.Width() - GALAXYWIDTH * scale) / 2;
	float top = galaxy.top + (galaxy.Height() - GALAXYHEIGHT * scale) / 2;
	return BPoint(left + SolarSystem[system].X * scale, top + SolarSystem[system].Y * scale);
}


int
ChartView::_SystemAt(BPoint where) const
{
	int best = -1;
	float bestDistance = Px(12) * Px(12);
	for (int i = 0; i < MAXSOLARSYSTEM; i++) {
		BPoint p = _Place(i);
		float d = (p.x - where.x) * (p.x - where.x) + (p.y - where.y) * (p.y - where.y);
		if (d < bestDistance) {
			bestDistance = d;
			best = i;
		}
	}
	return best;
}


void
ChartView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	DrawSteel(this, bounds, Px(14));
	BRect screen = _Screen();

	// The screen: deep blue glass with two nebulae
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	float radius = Px(18);
	SetHighColor(255, 255, 255, 120);
	StrokeLine(BPoint(screen.left + radius, screen.bottom + 1),
		BPoint(screen.right - radius, screen.bottom + 1));
	SetHighColor(0, 0, 0);
	FillRoundRect(screen, radius, radius);
	BRect glass = screen.InsetByCopy(1, 1);
	float w = glass.Width(), h = glass.Height();
	BGradientRadial deep(BPoint(glass.left + w * 0.5f, glass.top + h * 0.45f), std::max(w, h) * 0.62f);
	deep.AddColor(Rgb(0x0e, 0x2f, 0x48), 0);
	deep.AddColor(Rgb(0x07, 0x18, 0x27), 153);
	deep.AddColor(Rgb(0x02, 0x07, 0x0e), 255);
	FillRoundRect(glass, radius - 1, radius - 1, deep);
	BGradientRadial magenta(BPoint(glass.left + w * 0.28f, glass.top + h * 0.62f), w * 0.36f);
	magenta.AddColor(Rgb(150, 60, 200, 72), 0);
	magenta.AddColor(Rgb(150, 60, 200, 0), 255);
	FillRoundRect(glass, radius - 1, radius - 1, magenta);
	BGradientRadial teal(BPoint(glass.left + w * 0.75f, glass.top + h * 0.25f), w * 0.3f);
	teal.AddColor(Rgb(40, 170, 200, 56), 0);
	teal.AddColor(Rgb(40, 170, 200, 0), 255);
	FillRoundRect(glass, radius - 1, radius - 1, teal);

	ClipToRect(glass.InsetByCopy(Px(3), Px(3)));
	if (Playing())
		_DrawChart(glass);
	PopState();

	// Scanlines, the vignette and the glare on the glass
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	DrawScanlines(this, glass.InsetByCopy(Px(4), Px(2)), 40);
	BGradientRadial vignette(BPoint(glass.left + w / 2, glass.top + h / 2), std::max(w, h) * 0.72f);
	vignette.AddColor(Rgb(0, 0, 0, 0), 0);
	vignette.AddColor(Rgb(0, 0, 0, 0), 150);
	vignette.AddColor(Rgb(0, 0, 0, 200), 255);
	FillRoundRect(glass, radius - 1, radius - 1, vignette);
	for (int i = 1; i <= 4; i++) {
		SetHighColor(0, 0, 0, 200 / i);
		StrokeRoundRect(glass.InsetByCopy(i - 1, i - 1), radius - i, radius - i);
	}
	BPoint glare[4] = {
		BPoint(glass.left + radius, glass.top + 2), BPoint(glass.right - radius * 2, glass.top + 2),
		BPoint(glass.left + w * 0.45f, glass.top + h * 0.22f),
		BPoint(glass.left + 2, glass.top + h * 0.34f)
	};
	BGradientLinear shine(glass.LeftTop(), BPoint(glass.left + w * 0.25f, glass.top + h * 0.3f));
	shine.AddColor(Rgb(255, 255, 255, 20), 0);
	shine.AddColor(Rgb(255, 255, 255, 3), 255);
	FillPolygon(glare, 4, shine);
	PopState();

	// What's engraved on the bezel
	PushState();
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 10 / 12);
	SetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float baseline = screen.bottom + (Px(kBezel) - Px(3) + fh.ascent - fh.descent) / 2 + 1;
	DrawStyledString(this, "Galactic chart", BPoint(screen.left + Px(6), baseline), kStyleEtched);
	const char* wormhole = "Wormhole";
	const char* visited = "Visited";
	float lampR = Px(4);
	float x = screen.right - Px(6) - font.StringWidth(wormhole);
	DrawStyledString(this, wormhole, BPoint(x, baseline), kStyleEtched);
	x -= lampR + Px(4);
	DrawLamp(this, BPoint(x, baseline - fh.ascent / 2 + 1), lampR, kMagenta, true);
	x -= lampR + Px(10) + font.StringWidth(visited);
	DrawStyledString(this, visited, BPoint(x, baseline), kStyleEtched);
	x -= lampR + Px(4);
	DrawLamp(this, BPoint(x, baseline - fh.ascent / 2 + 1), lampR, kGreen, true);
	PopState();
}


void
ChartView::_DrawChart(BRect screen)
{
	float scale = _Scale();
	float k = Scale();

	// A faint holographic grid, every ten parsecs
	BPoint origin = _Place(0) - BPoint(SolarSystem[0].X * scale, SolarSystem[0].Y * scale);
	float step = 10 * scale;
	SetHighColor(79, 220, 255, 18);
	float startX = origin.x - floorf((origin.x - screen.left) / step) * step;
	float startY = origin.y - floorf((origin.y - screen.top) / step) * step;
	for (float x = startX; x < screen.right; x += step)
		StrokeLine(BPoint(x, screen.top), BPoint(x, screen.bottom));
	for (float y = startY; y < screen.bottom; y += step)
		StrokeLine(BPoint(screen.left, y), BPoint(screen.right, y));

	// How far the fuel takes you
	BPoint here = _Place(COMMANDER.CurSystem);
	if (GetFuel() > 0) {
		float r = GetFuel() * scale;
		BGradientRadial range(here, r);
		range.AddColor(Rgb(70, 150, 255, 13), 0);
		range.AddColor(Rgb(70, 150, 255, 61), 255);
		FillEllipse(here, r, r, range);
		SetPenSize(3 * k);
		SetHighColor(110, 200, 255, 40);
		StrokeEllipse(here, r, r);
		SetPenSize(std::max(1.2f * k, 1.f));
		SetHighColor(110, 200, 255, 190);
		DashedCircle(this, here, r, 4 * k, 3 * k);
	}

	// Wormholes: a line from each mouth to where it comes out
	BPoint mouth(5 * k, 0);
	for (int i = 0; i < MAXWORMHOLE; i++) {
		BPoint from = _Place(Wormhole[i]) + mouth;
		BPoint to = _Place(WormholeExit(i));
		bool fromHere = Wormhole[i] == COMMANDER.CurSystem;
		SetPenSize(3 * k);
		SetHighColor(198, 130, 255, fromHere ? 70 : 36);
		StrokeLine(from, to);
		SetPenSize(std::max(1.2f * k, 1.f));
		SetHighColor(198, 130, 255, fromHere ? 220 : 140);
		StrokeLine(from, to);
	}
	for (int i = 0; i < MAXWORMHOLE; i++) {
		BPoint from = _Place(Wormhole[i]) + mouth;
		SetPenSize(3 * k);
		SetHighColor(224, 176, 255, 60);
		StrokeEllipse(from, 3.2f * k, 3.2f * k);
		SetPenSize(std::max(1.3f * k, 1.f));
		SetHighColor(224, 176, 255);
		StrokeEllipse(from, 3.2f * k, 3.2f * k);
	}

	// The way to the target
	int target = WarpSystem;
	bool hasTarget = target >= 0 && target < MAXSOLARSYSTEM && target != COMMANDER.CurSystem;
	if (hasTarget) {
		SetPenSize(std::max(1.4f * k, 1.f));
		SetHighColor(255, 180, 58, 200);
		DashedLine(this, here, _Place(target), 2 * k, 3 * k);
	}

	// The systems: bigger for bigger systems, green once visited, with a halo
	SetPenSize(1);
	float starScale = scale / 2.6f;
	for (int i = 0; i < MAXSOLARSYSTEM; i++) {
		BPoint p = _Place(i);
		float r = (2.2f + SolarSystem[i].Size * 0.65f) * starScale;
		bool visited = SolarSystem[i].Visited;
		BGradientRadial halo(p, r * 2.6f);
		halo.AddColor(visited ? Rgb(100, 255, 150, 102) : Rgb(140, 210, 255, 90), 0);
		halo.AddColor(visited ? Rgb(100, 255, 150, 0) : Rgb(140, 210, 255, 0), 255);
		FillEllipse(p, r * 2.6f, r * 2.6f, halo);
		BGradientRadial star(p, r);
		star.AddColor(Rgb(255, 255, 255), 0);
		star.AddColor(visited ? Rgb(0x78, 0xf0, 0xa0) : Rgb(0xbf, 0xe6, 0xff), 140);
		star.AddColor(visited ? Rgb(0x1f, 0x7a, 0x44) : Rgb(0x3a, 0x6a, 0x9a), 255);
		FillEllipse(p, r, r, star);
	}

	// The tracked system: amber cross hairs
	if (TrackedSystem >= 0 && TrackedSystem < MAXSOLARSYSTEM) {
		BPoint p = _Place(TrackedSystem);
		float a = 6 * k, b = 12 * k;
		for (int pass = 0; pass < 2; pass++) {
			SetPenSize(pass == 0 ? 3.5f * k : 1.5f * k);
			SetHighColor(255, 180, 58, pass == 0 ? 60 : 255);
			StrokeLine(p + BPoint(-b, 0), p + BPoint(-a, 0));
			StrokeLine(p + BPoint(b, 0), p + BPoint(a, 0));
			StrokeLine(p + BPoint(0, -b), p + BPoint(0, -a));
			StrokeLine(p + BPoint(0, b), p + BPoint(0, a));
		}
	}

	// The target: an amber reticle
	if (hasTarget) {
		BPoint t = _Place(target);
		float s = 11 * k, l = 5 * k;
		for (int pass = 0; pass < 2; pass++) {
			SetPenSize(pass == 0 ? 4.5f * k : 2 * k);
			SetHighColor(255, 180, 58, pass == 0 ? 60 : 255);
			for (int dx = -1; dx <= 1; dx += 2) {
				for (int dy = -1; dy <= 1; dy += 2) {
					BPoint corner = t + BPoint(dx * s, dy * s);
					StrokeLine(corner, corner - BPoint(dx * l, 0));
					StrokeLine(corner, corner - BPoint(0, dy * l));
				}
			}
			SetPenSize(pass == 0 ? 4 * k : 1.6f * k);
			SetHighColor(255, 207, 106, pass == 0 ? 60 : 255);
			StrokeEllipse(t, 6.5f * k, 6.5f * k);
		}
	}

	// You are here
	SetPenSize(4 * k);
	SetHighColor(232, 251, 255, 60);
	StrokeEllipse(here, 7 * k, 7 * k);
	SetPenSize(1.8f * k);
	SetHighColor(232, 251, 255);
	StrokeEllipse(here, 7 * k, 7 * k);
	SetPenSize(1);

	// Names of where you are, what you picked and what's under the pointer
	BFont font(be_bold_font);
	SetFont(&font);
	// Your system's name goes under it when the target is just above
	bool below = false;
	if (hasTarget) {
		BPoint t = _Place(target);
		below = t.y <= here.y + Px(8) && here.y - t.y < Px(40) && fabsf(t.x - here.x) < Px(90);
	}
	_DrawName(COMMANDER.CurSystem, screen, Rgb(0xc8, 0xf4, 0xff), false, below);
	if (hasTarget)
		_DrawName(target, screen, Rgb(0xff, 0xd6, 0x8a), true);
	if (fHover >= 0 && fHover != COMMANDER.CurSystem && (!hasTarget || fHover != target))
		_DrawName(fHover, screen, Rgb(0xe9, 0xf0, 0xff), false);
}


void
ChartView::_DrawName(int system, BRect screen, rgb_color color, bool beside, bool below)
{
	const char* name = SolarSystemName[SolarSystem[system].NameIndex];
	BPoint p = _Place(system);
	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float width = font.StringWidth(name);
	BRect inside = screen.InsetByCopy(Px(6), Px(4));
	float x, y;
	// Beside the target, on the side away from your own system
	BPoint here = _Place(COMMANDER.CurSystem);
	bool hereRight = here.x > p.x && here.x - p.x < Px(26) + width
		&& fabsf(here.y - p.y) < Px(14);
	bool hereLeft = here.x < p.x && p.x - here.x < Px(26) + width
		&& fabsf(here.y - p.y) < Px(14);
	if (beside && hereRight && hereLeft)
		below = true, beside = false;
	if (beside && !hereRight && (p.x + Px(16) + width < inside.right || hereLeft)) {
		x = p.x + Px(16);
		y = p.y + fh.ascent / 2 - 1;
	} else if (beside) {
		x = p.x - Px(16) - width;
		y = p.y + fh.ascent / 2 - 1;
	} else {
		x = p.x - width / 2;
		y = p.y - Px(13);
		if (below || y - fh.ascent < inside.top)
			y = p.y + Px(13) + fh.ascent;
	}
	x = std::min(std::max(x, inside.left), inside.right - width);
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(0, 0, 0, 120);
	DrawString(name, BPoint(x + 1, y + 1));
	PopState();
	DrawGlowString(this, name, BPoint(x, y), color);
}


void
ChartView::MouseDown(BPoint where)
{
	int system = _SystemAt(where);
	if (system < 0)
		return;
	BMessage message(kMsgSelectSystem);
	message.AddInt32("system", system);
	Window()->PostMessage(&message);
}


void
ChartView::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	int hover = transit == B_EXITED_VIEW ? -1 : _SystemAt(where);
	if (hover != fHover) {
		fHover = hover;
		Invalidate(_Screen());
	}
}


// #pragma mark - TargetView


TargetView::TargetView()
	:
	ModuleView("target")
{
	fName = new Label("name", "", kStyleLcd, true);
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 14 / 12);
	fName->SetFont(&big);
	fDistance = new Label("distance", "", kStyleLcd, true);
	fDistance->SetAlignment(B_ALIGN_RIGHT);
	fDescription = new Label("description", "", kStyleLcd);
	fActivity = new Label("activity", "", kStyleLcd);
	fCosts = new Label("costs", "", kStyleLcd);
	fRange = new Label("range", "Out of range", kStyleLcd, true);
	fPick = new Label("pick", "Pick a system on the chart", kStyleLcd, true);
	fPick->SetFont(&big);
	fPick->SetAlignment(B_ALIGN_CENTER);
	// Labels take the LCD's width, and a long name doesn't widen the window
	Label* labels[] = { fName, fDescription, fDistance, fActivity, fCosts, fRange, fPick };
	for (Label* label : labels) {
		label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		label->SetExplicitMinSize(BSize(Px(40), B_SIZE_UNSET));
	}
	fPick->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	fWarp = new WarpButton("Warp", new BMessage(kMsgWarp));
	fTrack = new Key("Track", new BMessage(kMsgTrackSystem), kKeyAmber);
	fTrack->SetExplicitMinSize(BSize(Px(100), B_SIZE_UNSET));
	fTrackLamp = new LampView("track lamp", kAmber);

	LcdView* lcd = new LcdView("lcd");
	lcd->SetExplicitMinSize(BSize(Px(200), B_SIZE_UNSET));
	BLayoutBuilder::Grid<>(lcd, Px(8), Px(5))
		.SetInsets(Px(12), Px(9), Px(12), Px(9))
		.Add(fName, 0, 0)
		.Add(fDistance, 1, 0)
		.Add(fDescription, 0, 1, 2, 1)
		.Add(fActivity, 0, 2, 2, 1)
		.Add(fCosts, 0, 3, 2, 1)
		.Add(fRange, 0, 4, 2, 1)
		.Add(fPick, 0, 5, 2, 1)
		.SetRowWeight(5, 1)
		.SetColumnWeight(0, 1);

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, Px(12))
		.SetInsets(Px(16), Px(16), Px(16), Px(19))
		.Add(lcd, 1)
		.AddGroup(B_VERTICAL, Px(8), 0)
			.AddGroup(B_HORIZONTAL, Px(6))
				.Add(fTrackLamp)
				.Add(fTrack)
			.End()
			.AddGroup(B_HORIZONTAL, 0)
				.AddGlue()
				.Add(fWarp)
				.AddGlue()
			.End()
			.AddGlue()
		.End();
}


void
TargetView::AttachedToWindow()
{
	ModuleView::AttachedToWindow();
	UpdateFromGame();
}


static void
SetShown(BView* view, bool shown)
{
	if (shown && view->IsHidden(view))
		view->Show();
	else if (!shown && !view->IsHidden(view))
		view->Hide();
}


void
TargetView::UpdateFromGame()
{
	int target = WarpSystem;
	bool playing = Playing();
	bool picked = playing && target >= 0 && target < MAXSOLARSYSTEM
		&& target != COMMANDER.CurSystem;
	BView* lines[] = { fName, fDistance, fDescription, fActivity, fCosts };
	for (BView* line : lines)
		SetShown(line, picked);
	SetShown(fPick, !picked);
	SetShown(fRange, false);
	if (!picked) {
		fPick->SetText(playing ? "Pick a system on the chart" : "");
		fWarp->SetEnabled(false);
		fTrack->SetEnabled(false);
		fTrack->SetLabel("Track");
		fTrackLamp->SetOn(false);
		return;
	}

	// The original's Target System screen (ShowExecuteWarp)
	const SOLARSYSTEM& system = SolarSystem[target];
	fName->SetText(SolarSystemName[system.NameIndex]);
	std::string description = std::string(SystemSize[system.Size]) + ", "
		+ TechLevel[system.TechLevel] + ", " + Politics[system.Politics].Name;
	fDescription->SetText(description.c_str());

	bool wormhole = WormholeExists(COMMANDER.CurSystem, target);
	int distance = RealDistance(CURSYSTEM, system);
	std::string range = wormhole ? "Wormhole" : std::to_string(distance) + " parsecs";
	fDistance->SetText(range.c_str());
	SetShown(fRange, !wormhole && distance > GetFuel());

	std::string activity = std::string("Police: ")
		+ Activity[Politics[system.Politics].StrengthPolice] + ", pirates: "
		+ Activity[Politics[system.Politics].StrengthPirates];
	fActivity->SetText(activity.c_str());

	long costs = InsuranceMoney() + MercenaryMoney() + (Debt > 0 ? std::max(Debt / 10, 1L) : 0)
		+ WormholeTax(COMMANDER.CurSystem, target);
	std::string costText = "Costs of the warp: " + std::to_string(costs) + " credits";
	fCosts->SetText(costText.c_str());

	fWarp->SetEnabled(CurForm != EncounterForm && (wormhole || (distance > 0 && distance <= GetFuel())));
	fTrack->SetEnabled(true);
	bool tracked = TrackedSystem == target;
	fTrack->SetLabel(tracked ? "Stop tracking" : "Track");
	fTrackLamp->SetOn(tracked);
}
