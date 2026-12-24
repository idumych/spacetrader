// The ships, drawn as vectors (new art for this port, not the Palm bitmaps)
#ifndef SHIP_ART_H
#define SHIP_ART_H

#include <GraphicsDefs.h>
#include <Rect.h>

class BView;

enum ShipColors {
	kShipCommander,
	kShipPolice,
	kShipPirate,
	kShipTrader,
	kShipCreature,	// monster, Dragonfly, Mantis, Scarab
	kShipNeutral	// the shipyard's pictures
};

// Draws ship type `type` (an index into Shiptype) in `frame`, facing right
// unless `facingLeft`. `damage` (0..1) adds scorch marks.
void DrawShip(BView* view, BRect frame, int type, ShipColors colors, bool facingLeft,
	float damage = 0);

// Where the guns are, for the battle animation
BPoint ShipNose(BRect frame, bool facingLeft);

#endif
