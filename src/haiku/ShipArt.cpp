#include "ShipArt.h"

#include <Gradient.h>
#include <algorithm>
#include <GradientLinear.h>
#include <Shape.h>
#include <View.h>

#include <stdlib.h>

#include <vector>

namespace {

enum Role { kHull, kWing, kGlass, kEngine, kStripe, kDark };

struct Part {
	Role role;
	bool ellipse;					// pts[0], pts[1] are the bounding box
	std::vector<BPoint> pts;		// in a 100 x 60 box, facing right
};

typedef std::vector<Part> Design;

Part
Poly(Role role, std::initializer_list<BPoint> pts)
{
	return Part{role, false, pts};
}

Part
Oval(Role role, float l, float t, float r, float b)
{
	return Part{role, true, {BPoint(l, t), BPoint(r, b)}};
}

const Design&
DesignFor(int type)
{
	static std::vector<Design> designs = {
		// Flea: a one-seat pod with a single fin
		{ Poly(kWing, {{30, 30}, {18, 10}, {28, 10}, {48, 30}}),
		  Oval(kHull, 22, 20, 78, 42), Oval(kGlass, 54, 24, 72, 34),
		  Oval(kEngine, 14, 26, 26, 36) },
		// Gnat: a small dart
		{ Poly(kWing, {{35, 31}, {20, 50}, {32, 50}, {58, 31}}),
		  Poly(kWing, {{35, 29}, {24, 14}, {34, 14}, {55, 29}}),
		  Poly(kHull, {{12, 24}, {70, 24}, {92, 30}, {70, 36}, {12, 36}}),
		  Poly(kGlass, {{60, 26}, {74, 27}, {80, 30}, {60, 30}}),
		  Oval(kEngine, 6, 25, 16, 35) },
		// Firefly: a glowing lantern of a tail
		{ Poly(kWing, {{40, 30}, {30, 8}, {40, 8}, {62, 30}}),
		  Oval(kEngine, 6, 20, 34, 42),
		  Poly(kHull, {{24, 22}, {72, 22}, {94, 31}, {72, 40}, {24, 40}}),
		  Oval(kGlass, 64, 25, 82, 33), Poly(kStripe, {{40, 22}, {46, 22}, {46, 40}, {40, 40}}) },
		// Mosquito: a long needle nose
		{ Poly(kWing, {{30, 31}, {14, 54}, {26, 54}, {48, 31}}),
		  Poly(kWing, {{30, 29}, {16, 8}, {26, 8}, {48, 29}}),
		  Poly(kHull, {{10, 25}, {56, 25}, {98, 30}, {56, 35}, {10, 35}}),
		  Oval(kGlass, 40, 26, 56, 33), Oval(kEngine, 4, 26, 14, 34) },
		// Bumblebee: round and striped
		{ Poly(kWing, {{44, 22}, {30, 4}, {50, 4}, {58, 22}}),
		  Oval(kHull, 14, 14, 86, 48),
		  Poly(kStripe, {{34, 15}, {42, 14}, {42, 48}, {34, 47}}),
		  Poly(kStripe, {{52, 14}, {60, 15}, {60, 47}, {52, 48}}),
		  Oval(kGlass, 66, 22, 82, 34), Oval(kEngine, 6, 24, 18, 38) },
		// Beetle: a domed cargo shell
		{ Oval(kWing, 18, 8, 82, 44),
		  Poly(kHull, {{10, 30}, {86, 30}, {94, 40}, {86, 50}, {10, 50}}),
		  Poly(kDark, {{48, 9}, {52, 9}, {52, 44}, {48, 44}}),
		  Oval(kGlass, 80, 34, 92, 44), Oval(kEngine, 4, 34, 14, 46) },
		// Hornet: a swept delta with a sting
		{ Poly(kWing, {{30, 32}, {8, 56}, {28, 56}, {64, 32}}),
		  Poly(kWing, {{30, 28}, {8, 4}, {28, 4}, {64, 28}}),
		  Poly(kHull, {{14, 22}, {66, 22}, {90, 30}, {66, 38}, {14, 38}}),
		  Poly(kDark, {{2, 29}, {16, 27}, {16, 33}}),
		  Poly(kGlass, {{58, 24}, {74, 26}, {82, 30}, {58, 30}}),
		  Oval(kEngine, 10, 24, 22, 36) },
		// Grasshopper: long, with folded hind legs
		{ Poly(kWing, {{44, 36}, {20, 56}, {10, 56}, {34, 36}}),
		  Poly(kWing, {{26, 22}, {44, 6}, {70, 6}, {50, 22}}),
		  Poly(kHull, {{8, 22}, {74, 20}, {96, 28}, {74, 38}, {8, 38}}),
		  Oval(kGlass, 74, 23, 90, 31), Oval(kEngine, 2, 23, 14, 37) },
		// Termite: a segmented freighter
		{ Poly(kHull, {{8, 14}, {36, 14}, {36, 48}, {8, 48}}),
		  Poly(kHull, {{38, 12}, {66, 12}, {66, 50}, {38, 50}}),
		  Poly(kHull, {{68, 18}, {84, 18}, {96, 31}, {84, 44}, {68, 44}}),
		  Poly(kDark, {{36, 22}, {38, 22}, {38, 40}, {36, 40}}),
		  Poly(kDark, {{66, 24}, {68, 24}, {68, 38}, {66, 38}}),
		  Oval(kGlass, 78, 24, 90, 34), Oval(kEngine, 2, 22, 12, 40) },
		// Wasp: two segments, a thin waist and sharp wings
		{ Poly(kWing, {{50, 28}, {34, 2}, {50, 2}, {66, 28}}),
		  Poly(kWing, {{50, 34}, {34, 58}, {50, 58}, {66, 34}}),
		  Oval(kHull, 8, 18, 48, 44), Poly(kDark, {{44, 28}, {58, 28}, {58, 34}, {44, 34}}),
		  Poly(kHull, {{54, 22}, {80, 22}, {98, 31}, {80, 40}, {54, 40}}),
		  Oval(kStripe, 16, 18, 24, 44), Oval(kStripe, 30, 18, 38, 44),
		  Oval(kGlass, 74, 25, 88, 33), Oval(kEngine, 2, 26, 12, 36) },
		// Space monster: tentacles and an eye
		{ Poly(kWing, {{30, 40}, {4, 58}, {14, 46}, {26, 34}}),
		  Poly(kWing, {{30, 22}, {4, 4}, {14, 16}, {26, 28}}),
		  Poly(kWing, {{40, 44}, {28, 60}, {44, 48}}),
		  Oval(kHull, 20, 8, 92, 54), Oval(kStripe, 64, 18, 84, 36), Oval(kDark, 72, 23, 80, 31) },
		// Dragonfly: four long wings on a thin body
		{ Poly(kWing, {{50, 28}, {30, 4}, {44, 4}, {58, 28}}),
		  Poly(kWing, {{58, 28}, {62, 2}, {72, 4}, {64, 28}}),
		  Poly(kWing, {{50, 34}, {30, 58}, {44, 58}, {58, 34}}),
		  Poly(kWing, {{58, 34}, {62, 60}, {72, 58}, {64, 34}}),
		  Poly(kHull, {{2, 29}, {80, 27}, {96, 31}, {80, 35}, {2, 33}}),
		  Oval(kGlass, 80, 26, 94, 36) },
		// Mantis: raised forelegs
		{ Poly(kWing, {{70, 26}, {84, 6}, {96, 14}, {78, 28}}),
		  Poly(kWing, {{30, 24}, {16, 6}, {40, 20}}),
		  Poly(kHull, {{6, 30}, {30, 22}, {70, 24}, {92, 32}, {70, 40}, {30, 40}}),
		  Oval(kGlass, 74, 26, 90, 36), Oval(kEngine, 2, 26, 14, 38) },
		// Scarab: an armoured round shell
		{ Oval(kHull, 8, 8, 92, 56), Poly(kDark, {{48, 9}, {52, 9}, {52, 55}, {48, 55}}),
		  Oval(kStripe, 18, 18, 40, 40), Oval(kStripe, 60, 18, 82, 40),
		  Oval(kGlass, 80, 26, 94, 38) },
		// Bottle: a message in a bottle
		{ Poly(kGlass, {{14, 18}, {66, 18}, {74, 26}, {90, 26}, {90, 36}, {74, 36}, {66, 44},
			{14, 44}, {10, 31}}),
		  Poly(kStripe, {{24, 24}, {54, 24}, {54, 38}, {24, 38}}),
		  Poly(kDark, {{90, 26}, {96, 26}, {96, 36}, {90, 36}}) },
	};
	if (type < 0 || type >= (int)designs.size())
		type = 0;
	return designs[type];
}

rgb_color
Color(uint8 r, uint8 g, uint8 b)
{
	rgb_color c = {r, g, b, 255};
	return c;
}

rgb_color
Shade(rgb_color c, float f)
{
	auto ch = [f](uint8 v) {
		float x = f >= 1 ? v + (255 - v) * (f - 1) : v * f;
		return (uint8)(x < 0 ? 0 : (x > 255 ? 255 : x));
	};
	return Color(ch(c.red), ch(c.green), ch(c.blue));
}

rgb_color
BaseColor(ShipColors colors, Role role)
{
	rgb_color hull;
	switch (colors) {
		case kShipCommander:	hull = Color(196, 160, 72); break;
		case kShipPolice:		hull = Color(84, 128, 200); break;
		case kShipPirate:		hull = Color(168, 56, 48); break;
		case kShipTrader:		hull = Color(96, 148, 84); break;
		case kShipCreature:		hull = Color(132, 92, 168); break;
		default:				hull = Color(150, 156, 168); break;
	}
	switch (role) {
		case kHull:		return hull;
		case kWing:		return Shade(hull, 0.72);
		case kStripe:	return colors == kShipCreature ? Color(236, 200, 72) : Shade(hull, 1.45);
		case kDark:		return Shade(hull, 0.4);
		case kGlass:	return Color(120, 200, 236);
		case kEngine:	return Color(255, 156, 48);
	}
	return hull;
}

}	// namespace


void
DrawShip(BView* view, BRect frame, int type, ShipColors colors, bool facingLeft, float damage)
{
	// Fit the 100 x 60 design into the frame, keeping its shape
	float scale = std::min(frame.Width() / 100, frame.Height() / 60);
	BPoint origin(frame.left + (frame.Width() - 100 * scale) / 2,
		frame.top + (frame.Height() - 60 * scale) / 2);
	auto map = [&](BPoint p) {
		float x = facingLeft ? 100 - p.x : p.x;
		return BPoint(origin.x + x * scale, origin.y + p.y * scale);
	};

	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetPenSize(std::max(1.0f, scale * 0.8f));
	for (const Part& part : DesignFor(type)) {
		rgb_color base = BaseColor(colors, part.role);
		BRect box;
		BShape shape;
		if (part.ellipse) {
			BPoint a = map(part.pts[0]), b = map(part.pts[1]);
			box.Set(std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
				std::max(a.y, b.y));
		} else {
			shape.MoveTo(map(part.pts[0]));
			for (size_t i = 1; i < part.pts.size(); i++)
				shape.LineTo(map(part.pts[i]));
			shape.Close();
			box = shape.Bounds();
		}

		// Light from the top left
		BGradientLinear gradient(box.LeftTop(), box.LeftBottom());
		if (part.role == kEngine) {
			gradient.AddColor(Shade(base, 1.6), 0);
			gradient.AddColor(base, 255);
		} else {
			gradient.AddColor(Shade(base, 1.35), 0);
			gradient.AddColor(Shade(base, 0.75), 255);
		}
		view->SetHighColor(Shade(base, 0.35));
		view->MovePenTo(B_ORIGIN);
		if (part.ellipse) {
			view->FillEllipse(box, gradient);
			view->StrokeEllipse(box);
		} else {
			view->FillShape(&shape, gradient);
			view->StrokeShape(&shape);
		}
	}

	// Scorch marks, at the same places every time for the same ship
	if (damage > 0) {
		srand(type * 7919 + 17);
		int marks = (int)(damage * 9);
		for (int i = 0; i < marks; i++) {
			BPoint p = map(BPoint(20 + rand() % 60, 22 + rand() % 18));
			float r = scale * (2 + rand() % 4);
			view->SetHighColor(30, 24, 20, 170);
			view->FillEllipse(p, r, r * 0.7);
		}
	}
	view->PopState();
}


BPoint
ShipNose(BRect frame, bool facingLeft)
{
	float scale = std::min(frame.Width() / 100, frame.Height() / 60);
	float left = frame.left + (frame.Width() - 100 * scale) / 2;
	float x = facingLeft ? left + 4 * scale : left + 96 * scale;
	return BPoint(x, frame.top + frame.Height() / 2);
}
