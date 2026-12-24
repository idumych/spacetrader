#include "ChartView.h"

#include <Button.h>
#include <GradientRadial.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <Window.h>

#include <math.h>

#include <string>

#include "Hooks.h"
#include "Messages.h"
#include "Game.h"

static const float kMargin = 14;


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
	return BSize(GALAXYWIDTH * 3.3f + 2 * kMargin, GALAXYHEIGHT * 3.3f + 2 * kMargin);
}


BSize
ChartView::PreferredSize()
{
	return BSize(GALAXYWIDTH * 4 + 2 * kMargin, GALAXYHEIGHT * 4 + 2 * kMargin);
}


// The galaxy keeps its shape, centred in the view
BPoint
ChartView::_Place(int system) const
{
	BRect bounds = Bounds().InsetByCopy(kMargin, kMargin);
	float scale = std::min(bounds.Width() / GALAXYWIDTH, bounds.Height() / GALAXYHEIGHT);
	float left = bounds.left + (bounds.Width() - GALAXYWIDTH * scale) / 2;
	float top = bounds.top + (bounds.Height() - GALAXYHEIGHT * scale) / 2;
	return BPoint(left + SolarSystem[system].X * scale, top + SolarSystem[system].Y * scale);
}


static float
ChartScale(BRect bounds)
{
	bounds.InsetBy(kMargin, kMargin);
	return std::min(bounds.Width() / GALAXYWIDTH, bounds.Height() / GALAXYHEIGHT);
}


int
ChartView::_SystemAt(BPoint where) const
{
	int best = -1;
	float bestDistance = 12 * 12;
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


static int
WormholeExit(int i)
{
	return Wormhole[i < MAXWORMHOLE - 1 ? i + 1 : 0];
}


void
ChartView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	SetHighColor(10, 12, 28);
	FillRect(updateRect);
	if (NameCommander[0] == '\0' || CurForm == MainForm)
		return;

	float scale = ChartScale(bounds);
	SetDrawingMode(B_OP_ALPHA);

	// How far the fuel takes you
	BPoint here = _Place(COMMANDER.CurSystem);
	if (GetFuel() > 0) {
		float r = GetFuel() * scale;
		BGradientRadial range(here, r);
		range.AddColor(make_color(70, 130, 255, 10), 0);
		range.AddColor(make_color(70, 130, 255, 46), 255);
		FillEllipse(here, r, r, range);
		SetHighColor(110, 160, 255, 150);
		StrokeEllipse(here, r, r);
	}

	// Wormholes: a line from each mouth to where it comes out
	SetPenSize(1);
	for (int i = 0; i < MAXWORMHOLE; i++) {
		BPoint from = _Place(Wormhole[i]);
		BPoint to = _Place(WormholeExit(i));
		bool fromHere = Wormhole[i] == COMMANDER.CurSystem;
		SetHighColor(190, 120, 255, fromHere ? 200 : 70);
		StrokeLine(from + BPoint(6, 0), to);
		SetHighColor(200, 140, 255, 220);
		StrokeEllipse(from + BPoint(6, 0), 3, 3);
	}

	// The tracked system
	if (TrackedSystem >= 0) {
		BPoint p = _Place(TrackedSystem);
		SetHighColor(255, 200, 80);
		StrokeLine(p + BPoint(-9, -9), p + BPoint(-5, -5));
		StrokeLine(p + BPoint(9, -9), p + BPoint(5, -5));
		StrokeLine(p + BPoint(-9, 9), p + BPoint(-5, 5));
		StrokeLine(p + BPoint(9, 9), p + BPoint(5, 5));
	}

	// The systems: bigger for bigger systems, bright once visited
	for (int i = 0; i < MAXSOLARSYSTEM; i++) {
		BPoint p = _Place(i);
		float r = 2 + SolarSystem[i].Size * 0.5f;
		rgb_color c = SolarSystem[i].Visited ? make_color(120, 220, 140)
			: make_color(150, 160, 190);
		BGradientRadial glow(p + BPoint(-r / 3, -r / 3), r * 1.4f);
		glow.AddColor(make_color(255, 255, 255), 0);
		glow.AddColor(c, 160);
		glow.AddColor(make_color(c.red / 2, c.green / 2, c.blue / 2), 255);
		FillEllipse(p, r, r, glow);
		if (i == WarpSystem && i != COMMANDER.CurSystem) {
			SetHighColor(255, 230, 120);
			SetPenSize(2);
			StrokeEllipse(p, r + 4, r + 4);
			SetPenSize(1);
		}
	}

	// You are here
	SetHighColor(255, 255, 255);
	SetPenSize(2);
	StrokeEllipse(here, 7, 7);
	SetPenSize(1);

	// Names of where you are, what you picked and what's under the pointer
	SetHighColor(225, 230, 245);
	int named[] = { COMMANDER.CurSystem, WarpSystem, fHover };
	for (int k = 0; k < 3; k++) {
		int i = named[k];
		if (i < 0 || (k > 0 && i == named[0]) || (k == 2 && i == named[1]))
			continue;
		const char* name = SolarSystemName[SolarSystem[i].NameIndex];
		BPoint p = _Place(i);
		float width = StringWidth(name);
		float x = std::min(std::max(p.x - width / 2, bounds.left + 2), bounds.right - width - 2);
		float y = p.y < bounds.top + 24 ? p.y + 20 : p.y - 10;
		DrawString(name, BPoint(x, y));
	}
	SetDrawingMode(B_OP_COPY);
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
		Invalidate();
	}
}


// #pragma mark - TargetView


TargetView::TargetView()
	:
	BView("target", 0)
{
	fName = new BStringView("name", "");
	BFont bold(be_bold_font);
	fName->SetFont(&bold);
	fDescription = new BStringView("description", "");
	fDistance = new BStringView("distance", "");
	fActivity = new BStringView("activity", "");
	fCosts = new BStringView("costs", "");
	// Labels are only as wide as their text; the panel takes the chart's width
	BStringView* labels[] = { fName, fDescription, fDistance, fActivity, fCosts };
	for (BStringView* label : labels) {
		label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		// and don't widen the window when a long name comes along
		label->SetExplicitMinSize(BSize(40, B_SIZE_UNSET));
	}
	fWarp = new BButton("Warp", new BMessage(kMsgWarp));
	fTrack = new BButton("Track", new BMessage(kMsgTrackSystem));

	BLayoutBuilder::Grid<>(this, B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
		.Add(fName, 0, 0)
		.Add(fDistance, 1, 0)
		.Add(fDescription, 0, 1, 2, 1)
		.Add(fActivity, 0, 2, 2, 1)
		.Add(fCosts, 0, 3, 2, 1)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING, 2, 0, 1, 4)
			.AddGlue()
			.Add(fTrack)
			.Add(fWarp)
		.End();
}


void
TargetView::AttachedToWindow()
{
	UpdateFromGame();
}


void
TargetView::UpdateFromGame()
{
	int target = WarpSystem;
	bool playing = NameCommander[0] != '\0' && CurForm != MainForm;
	if (!playing || target < 0 || target >= MAXSOLARSYSTEM || target == COMMANDER.CurSystem) {
		fName->SetText(playing ? "Pick a system on the chart" : "");
		fDescription->SetText("");
		fDistance->SetText("");
		fActivity->SetText("");
		fCosts->SetText("");
		fWarp->SetEnabled(false);
		fTrack->SetEnabled(false);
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
	if (!wormhole && distance > GetFuel())
		range += " (out of range)";
	fDistance->SetText(range.c_str());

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
	fTrack->SetLabel(TrackedSystem == target ? "Stop tracking" : "Track");
}
