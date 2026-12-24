// The riveted steel canopy the encounter is seen through, and the space
// behind its glass: the trading console's viewport, drawn in code and scaled
// with the plain font
#ifndef CANOPY_H
#define CANOPY_H

#include <GraphicsDefs.h>
#include <Rect.h>

class BView;

namespace Canopy {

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
