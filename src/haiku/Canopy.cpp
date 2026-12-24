// The riveted canopy of the encounter and the welcome screen (Canopy.h)
#include "Canopy.h"

#include <GradientLinear.h>
#include <GradientRadial.h>
#include <GradientRadialFocus.h>
#include <Shape.h>
#include <View.h>

#include <algorithm>

#include "Skin.h"

using Skin::Px;

// The mockup's canopy at 1x: a steel frame round the glass
static const float kFrameWidth = 16;
static const float kFrameRadius = 24;
static const float kGlassRadius = 16;
static const float kRivetStep = 34;


namespace Canopy {

rgb_color
Rgba(uint8 r, uint8 g, uint8 b, uint8 a)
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
Glow(BView* view, BPoint center, float radius, rgb_color color, float midStop,
	float midAlpha)
{
	BGradientRadial gradient(center, radius);
	gradient.AddColor(color, 0);
	if (midStop > 0)
		gradient.AddColor(WithAlpha(color, midAlpha), midStop * 255);
	gradient.AddColor(WithAlpha(color, 0), 255);
	view->FillEllipse(center, radius, radius, gradient);
}



void
DrawSurfaceBehind(BView* into, BView* view)
{
	BView* surface = view->Parent();
	BPoint offset = view->Frame().LeftTop();
	while (surface != NULL && dynamic_cast<Skin::Surface*>(surface) == NULL) {
		offset = surface->ConvertToParent(offset);
		surface = surface->Parent();
	}
	BRect bounds = view->Bounds();
	if (surface == NULL) {
		into->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		into->FillRect(bounds);
		return;
	}
	into->PushState();
	into->SetOrigin(-offset.x, -offset.y);
	static_cast<Skin::Surface*>(surface)->DrawSurface(into, bounds.OffsetByCopy(offset));
	into->PopState();
}


// Where the steel frame is: the bounds, less room for its shadow
static BRect
FrameRect(BRect bounds)
{
	BRect frame = bounds.InsetByCopy(1, 1);
	frame.bottom -= Px(3);
	return frame;
}


BRect
Glass(BRect bounds)
{
	return FrameRect(bounds).InsetByCopy(Px(kFrameWidth - 1), Px(kFrameWidth - 1));
}


float
GlassRadius()
{
	return Px(kGlassRadius);
}


void
DrawFrame(BView* view, BRect bounds)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	const float s = Skin::Scale();
	BRect frame = FrameRect(bounds);
	// Drop shadow, brushed face, outline and lip
	view->SetHighColor(0, 0, 0, 90);
	view->FillRoundRect(frame.OffsetByCopy(0, 3 * s), Px(kFrameRadius), Px(kFrameRadius));
	BGradientLinear steel(frame.LeftTop(), frame.LeftBottom());
	steel.AddColor(Rgba(0xe4, 0xe8, 0xee), 0);
	steel.AddColor(Rgba(0xb9, 0xc0, 0xca), 115);
	steel.AddColor(Rgba(0x9a, 0xa2, 0xae), 140);
	steel.AddColor(Rgba(0xc3, 0xc9, 0xd2), 255);
	view->FillRoundRect(frame, Px(kFrameRadius), Px(kFrameRadius), steel);
	{
		BShape* clip = RoundRectShape(frame, Px(kFrameRadius));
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
	view->StrokeRoundRect(frame, Px(kFrameRadius), Px(kFrameRadius));
	BRect lip = frame.InsetByCopy(1, 1);
	view->SetHighColor(255, 255, 255, 200);
	view->StrokeLine(BPoint(lip.left + Px(kFrameRadius), lip.top),
		BPoint(lip.right - Px(kFrameRadius), lip.top));
	view->SetHighColor(0x6d, 0x74, 0x80, 200);
	view->StrokeLine(BPoint(lip.left + Px(kFrameRadius), lip.bottom),
		BPoint(lip.right - Px(kFrameRadius), lip.bottom));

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
	float inset = 8 * s, step = Px(kRivetStep);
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

	// The glass's well catches the light along its bottom
	BRect glass = Glass(bounds);
	view->SetHighColor(255, 255, 255, 120);
	view->StrokeRoundRect(glass.InsetByCopy(-1, -1).OffsetByCopy(0, 1), Px(kGlassRadius) + 1,
		Px(kGlassRadius) + 1);
	view->PopState();
}


void
DrawSpace(BView* view, BRect glass, uint32 seed, bool planet)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	const float s = Skin::Scale();
	float gr = Px(kGlassRadius);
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
	Random random(seed);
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
	if (planet) {
		float pr = std::min(h * 0.76f, w * 0.29f);
		BPoint center(glass.left - pr * 0.16f, glass.bottom + pr * 0.42f);
		Glow(view, center, pr * 1.06f, Rgba(255, 170, 90, 0), 0.93f, 0.55f);
		BGradientRadialFocus sphere(center, pr * 1.5f,
			center + BPoint(pr * 0.24f, -pr * 0.40f));
		sphere.AddColor(Rgba(0xff, 0xd5, 0x9a), 0);
		sphere.AddColor(Rgba(0xe2, 0x79, 0x3a), 90);
		sphere.AddColor(Rgba(0x7a, 0x2a, 0x3e), 190);
		sphere.AddColor(Rgba(0x1c, 0x0a, 0x1e), 255);
		view->FillEllipse(center, pr, pr, sphere);
		view->SetPenSize(1.5f * s);
		view->SetHighColor(255, 200, 140, 110);
		view->StrokeArc(center, pr, pr, 10, 75);
		view->SetPenSize(1);
	}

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

	view->PopState();
}


void
DrawMarkings(BView* view, BRect glass, bool sight)
{
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	const float s = Skin::Scale();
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
	if (sight) {
		BPoint mid(glass.left + glass.Width() / 2, glass.top + glass.Height() / 2);
		view->StrokeLine(mid - BPoint(8 * s, 0), mid + BPoint(8 * s, 0));
		view->StrokeLine(mid - BPoint(0, 8 * s), mid + BPoint(0, 8 * s));
	}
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
	view->PopState();
}

}	// namespace Canopy
