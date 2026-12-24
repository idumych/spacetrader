// The riveted steel canopy the encounter is seen through, and the space
// behind its glass: the trading console's viewport, drawn in code and scaled
// with the plain font
#ifndef CANOPY_H
#define CANOPY_H

#include <GraphicsDefs.h>
#include <Rect.h>

class BShape;
class BView;

namespace Canopy {

// A small random generator of our own: DrawShip reseeds rand()
struct Random {
	uint32 state;

	Random(uint32 seed) : state(seed * 2654435761u + 1) {}

	float Next()
	{
		state = state * 1664525u + 1013904223u;
		return (state >> 8) / 16777216.0f;
	}
};

rgb_color	Rgba(uint8 r, uint8 g, uint8 b, uint8 a = 255);
// alpha 0…1
rgb_color	WithAlpha(rgb_color color, float alpha);
// A rounded rectangle as a shape, for ClipToShape(); the caller deletes it
BShape*		RoundRectShape(BRect rect, float radius);
// A soft round light: a radial gradient from `color` to clear, with an
// optional stop of `midAlpha` (0…1) at `midStop` (0…1)
void		Glow(BView* view, BPoint center, float radius, rgb_color color,
				float midStop = -1, float midAlpha = 0);

// Paints the surface `view` sits on into `into` (an off-screen view the
// size of `view`), so a view drawn off screen looks set into the console
void		DrawSurfaceBehind(BView* into, BView* view);

// The glass inside a canopy filling `bounds`, and its corner radius
BRect		Glass(BRect bounds);
float		GlassRadius();
// The steel frame with its rivets, round the glass (not the glass itself)
void		DrawFrame(BView* view, BRect bounds);
// Space behind the glass: nebulae, stars from `seed`, optionally a planet
// in the bottom left corner, and the glass's inner shadow
void		DrawSpace(BView* view, BRect glass, uint32 seed, bool planet = true);
// What's etched on the glass: HUD corner brackets, a sight in the middle,
// and a sheen; draw it over everything else
void		DrawMarkings(BView* view, BRect glass, bool sight = true);

}	// namespace Canopy

#endif
