// The trading console look (Skin.h)
#include "Skin.h"

#include <CardLayout.h>
#include <GradientLinear.h>
#include <GradientRadial.h>
#include <GradientRadialFocus.h>
#include <Shape.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <LayoutUtils.h>
#include <String.h>
#include <Window.h>

#include <math.h>

#include <algorithm>

namespace Skin {

namespace {

const uint32 kMsgSelectorKey = 'sKey';


rgb_color
Hex(uint32 hex, uint8 alpha = 255)
{
	return make_color((hex >> 16) & 0xff, (hex >> 8) & 0xff, hex & 0xff, alpha);
}


rgb_color
Faded(rgb_color color, uint8 alpha)
{
	color.alpha = alpha;
	return color;
}


rgb_color
Darker(rgb_color color, float factor)
{
	return make_color((uint8)(color.red * factor), (uint8)(color.green * factor),
		(uint8)(color.blue * factor), color.alpha);
}


void
AlphaMode(BView* view)
{
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
}


// Gradients from top to bottom of a rect
BGradientLinear
Vertical(BRect rect)
{
	return BGradientLinear(rect.LeftTop(), rect.LeftBottom());
}


// A soft inner shadow along the top of a recessed rounded rect
void
InnerShadow(BView* view, BRect rect, float radius, uint8 alpha)
{
	for (int i = 1; i <= 3; i++) {
		BRect r = rect.InsetByCopy(i - 0.5f, i - 0.5f);
		r.top += i * 0.6f;
		view->SetHighColor(0, 0, 0, alpha / i);
		view->StrokeRoundRect(r, std::max(radius - i, 0.f), std::max(radius - i, 0.f));
	}
}


// A light line just under a recessed rect: the lip it is set in
void
LowerLip(BView* view, BRect rect, float radius, uint8 alpha)
{
	view->SetHighColor(255, 255, 255, alpha);
	view->StrokeLine(BPoint(rect.left + radius, rect.bottom + 1),
		BPoint(rect.right - radius, rect.bottom + 1));
}


// The vertical chord of a rounded rect's corner at x
float
CornerInset(BRect rect, float radius, float x)
{
	float dx = 0;
	if (x < rect.left + radius)
		dx = rect.left + radius - x;
	else if (x > rect.right - radius)
		dx = x - (rect.right - radius);
	else
		return 0;
	return radius - sqrtf(std::max(radius * radius - dx * dx, 0.f));
}

}	// namespace


const rgb_color kAmber = Hex(0xffb43a);
const rgb_color kGreen = Hex(0x5cf27e);
const rgb_color kCyan = Hex(0x4fdcff);
const rgb_color kRed = Hex(0xff4d3f);
const rgb_color kMagenta = Hex(0xc682ff);
const rgb_color kWhite = Hex(0xe9f0ff);
const rgb_color kDim = Hex(0x6e7a94);
const rgb_color kText = Hex(0xdbe6fb);
const rgb_color kSoftText = Hex(0x8ea0c2);
const rgb_color kEngraved = Hex(0x9fb3d6);
const rgb_color kEtched = Hex(0x3d4554);
const rgb_color kLcdInk = Hex(0x1d2c0e);
const rgb_color kHeading = Hex(0x7fa6d8);


float
Scale()
{
	return std::max(be_plain_font->Size(), 6.f) / 12.f;
}


rgb_color
StyleColor(Style style)
{
	switch (style) {
		case kStyleText: return kText;
		case kStyleSoft: return kSoftText;
		case kStyleEngraved: return kEngraved;
		case kStyleEtched: return kEtched;
		case kStyleLcd: return kLcdInk;
		case kStyleHeading: return kHeading;
		case kStyleDim: return kDim;
		case kStyleWhite: return kWhite;
		case kStyleAmber: return Hex(0xffc35a);
		case kStyleGreen: return Hex(0x7dff9b);
		case kStyleCyan: return Hex(0x8be9ff);
		case kStyleRed: return Hex(0xff7a6a);
		case kStyleMagenta: return Hex(0xdcb0ff);
	}
	return kText;
}


bool
StyleGlows(Style style)
{
	return style >= kStyleWhite;
}


static rgb_color
GlowColor(Style style)
{
	switch (style) {
		case kStyleWhite: return make_color(180, 210, 255);
		case kStyleAmber: return make_color(255, 160, 40);
		case kStyleGreen: return make_color(70, 255, 120);
		case kStyleCyan: return make_color(60, 200, 255);
		case kStyleRed: return make_color(255, 70, 50);
		case kStyleMagenta: return make_color(190, 110, 255);
		default: return StyleColor(style);
	}
}


rgb_color
GaugeColor(float fraction)
{
	return fraction < 0.25f ? kRed : fraction < 0.5f ? kAmber : kGreen;
}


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


void
Glow(BView* view, BPoint center, float radius, rgb_color color, float midStop,
	float midAlpha)
{
	BGradientRadial gradient(center, radius);
	gradient.AddColor(color, 0);
	if (midStop > 0)
		gradient.AddColor(WithAlpha(color, midAlpha), midStop * 255);
	gradient.AddColor(WithAlpha(color, 0.0f), 255);
	view->FillEllipse(center, radius, radius, gradient);
}


// #pragma mark - Primitives


void
DrawEnamel(BView* view, BRect rect)
{
	view->PushState();
	BGradientLinear base = Vertical(rect);
	base.AddColor(Hex(0x2a3b5e), 0);
	base.AddColor(Hex(0x1c2a46), 102);
	base.AddColor(Hex(0x121b30), 255);
	view->FillRect(rect, base);
	AlphaMode(view);
	// A sheen from the top left
	BPoint center(rect.left + rect.Width() * 0.3f, rect.top);
	BGradientRadial sheen(center, std::max(rect.Width(), rect.Height()) * 0.6f);
	sheen.AddColor(make_color(255, 255, 255, 18), 0);
	sheen.AddColor(make_color(255, 255, 255, 0), 255);
	view->FillRect(rect, sheen);
	view->PopState();
}


void
DrawScrew(BView* view, BPoint center, float angle, bool brass)
{
	float r = Px(4.5f);
	view->PushState();
	AlphaMode(view);
	view->SetHighColor(0, 0, 0, 170);
	view->FillEllipse(center + BPoint(0, 1), r, r);
	BGradientRadialFocus head(center, r * 1.15f, center + BPoint(-r * 0.3f, -r * 0.4f));
	if (brass) {
		head.AddColor(Hex(0xfff4c8), 0);
		head.AddColor(Hex(0xd6ab52), 115);
		head.AddColor(Hex(0x6a4b12), 255);
	} else {
		head.AddColor(Hex(0xffffff), 0);
		head.AddColor(Hex(0xc3c8d0), 102);
		head.AddColor(Hex(0x5d636d), 255);
	}
	view->FillEllipse(center, r, r, head);
	view->SetHighColor(0, 0, 0, 110);
	view->StrokeEllipse(center, r, r);
	float a = angle * M_PI / 180, l = r - Px(1);
	BPoint d(cosf(a) * l, sinf(a) * l);
	view->SetHighColor(brass ? Hex(0x4a3510) : Hex(0x3d424b));
	view->SetPenSize(std::max(Px(1.2f), 1.f));
	view->StrokeLine(center - d, center + d);
	view->PopState();
}


static void
FourScrews(BView* view, BRect rect, float inset, bool brass, const float angles[4])
{
	float d = inset + Px(4.5f);
	DrawScrew(view, BPoint(rect.left + d, rect.top + d), angles[0], brass);
	DrawScrew(view, BPoint(rect.right - d, rect.top + d), angles[1], brass);
	DrawScrew(view, BPoint(rect.left + d, rect.bottom - d), angles[2], brass);
	DrawScrew(view, BPoint(rect.right - d, rect.bottom - d), angles[3], brass);
}


void
DrawModule(BView* view, BRect rect, bool brassScrews)
{
	float radius = Px(9);
	view->PushState();
	AlphaMode(view);
	// Drop shadow
	BRect body = rect;
	body.bottom -= Px(3);
	body.InsetBy(1, 0);
	for (int i = 3; i >= 1; i--) {
		view->SetHighColor(0, 0, 0, 40);
		view->FillRoundRect(body.OffsetByCopy(0, i), radius, radius);
	}
	view->SetHighColor(Hex(0x0a0f1c));
	view->FillRoundRect(body, radius, radius);
	BRect face = body.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	fill.AddColor(Hex(0x26375a), 0);
	fill.AddColor(Hex(0x1a2742), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	BGradientRadial sheen(BPoint(face.left + face.Width() * 0.2f, face.top),
		std::max(face.Width(), face.Height()) * 0.55f);
	sheen.AddColor(make_color(255, 255, 255, 24), 0);
	sheen.AddColor(make_color(255, 255, 255, 0), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, sheen);
	// The lip: light along the top, dark along the bottom
	view->SetHighColor(255, 255, 255, 56);
	view->StrokeLine(BPoint(face.left + radius, face.top), BPoint(face.right - radius, face.top));
	view->SetHighColor(0, 0, 0, 128);
	view->StrokeLine(BPoint(face.left + radius, face.bottom),
		BPoint(face.right - radius, face.bottom));
	const float angles[4] = { 20, 70, 110, 160 };
	FourScrews(view, body, Px(6), brassScrews, angles);
	view->PopState();
}


void
DrawSteel(BView* view, BRect rect, float radius, bool screws)
{
	view->PushState();
	AlphaMode(view);
	BRect body = rect;
	body.bottom -= Px(3);
	body.InsetBy(1, 0);
	for (int i = 3; i >= 1; i--) {
		view->SetHighColor(0, 0, 0, 40);
		view->FillRoundRect(body.OffsetByCopy(0, i), radius, radius);
	}
	view->SetHighColor(Hex(0x3c4350));
	view->FillRoundRect(body, radius, radius);
	BRect face = body.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	fill.AddColor(Hex(0xe4e8ee), 0);
	fill.AddColor(Hex(0xb9c0ca), 115);
	fill.AddColor(Hex(0x9aa2ae), 140);
	fill.AddColor(Hex(0xc3c9d2), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	// Brushed: fine vertical streaks
	float r = radius - 1;
	view->BeginLineArray((int32)(face.Width() / 2) + 2);
	for (float x = face.left + 1; x < face.right; x += 2) {
		float inset = CornerInset(face, r, x) + 1;
		int k = (int)x % 4;
		rgb_color c = k < 2 ? make_color(255, 255, 255, 22) : make_color(0, 0, 0, 9);
		view->AddLine(BPoint(x, face.top + inset), BPoint(x, face.bottom - inset), c);
	}
	view->EndLineArray();
	view->SetHighColor(255, 255, 255);
	view->StrokeLine(BPoint(face.left + r, face.top), BPoint(face.right - r, face.top));
	view->SetHighColor(Hex(0x6d7480));
	view->StrokeLine(BPoint(face.left + r, face.bottom), BPoint(face.right - r, face.bottom));
	if (screws) {
		const float angles[4] = { 30, 75, 120, 165 };
		FourScrews(view, body, Px(6), false, angles);
	}
	view->PopState();
}


void
DrawGlass(BView* view, BRect rect, float radius)
{
	view->PushState();
	AlphaMode(view);
	LowerLip(view, rect, radius, 38);
	view->SetHighColor(0, 0, 0);
	view->FillRoundRect(rect, radius, radius);
	BRect face = rect.InsetByCopy(1, 1);
	BPoint center(face.left + face.Width() / 2, face.top + face.Height() * 0.4f);
	BGradientRadial fill(center, std::max(face.Width(), face.Height()) * 0.6f);
	fill.AddColor(Hex(0x0f2236), 0);
	fill.AddColor(Hex(0x060d18), 217);
	fill.AddColor(Hex(0x060d18), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	InnerShadow(view, face, radius - 1, 200);
	// The reflection
	float h = face.Height();
	BPoint glare[4] = {
		BPoint(face.left + radius, face.top + 1), BPoint(face.right - radius, face.top + 1),
		BPoint(face.right - 1, face.top + std::min(h * 0.12f, Px(30))),
		BPoint(face.left + 1, face.top + std::min(h * 0.32f, Px(90)))
	};
	BGradientLinear shine(face.LeftTop(), BPoint(face.left, face.top + std::min(h * 0.32f, Px(90))));
	shine.AddColor(make_color(255, 255, 255, 22), 0);
	shine.AddColor(make_color(255, 255, 255, 5), 255);
	view->FillPolygon(glare, 4, shine);
	view->PopState();
}


void
DrawScanlines(BView* view, BRect rect, uint8 alpha)
{
	view->PushState();
	AlphaMode(view);
	float step = std::max(roundf(Px(3)), 2.f);
	view->BeginLineArray((int32)(rect.Height() / step) + 2);
	rgb_color c = make_color(0, 0, 0, alpha);
	for (float y = rect.top + 1; y < rect.bottom; y += step)
		view->AddLine(BPoint(rect.left, y), BPoint(rect.right, y), c);
	view->EndLineArray();
	view->PopState();
}


void
DrawLcd(BView* view, BRect rect)
{
	float radius = Px(4);
	view->PushState();
	AlphaMode(view);
	LowerLip(view, rect, radius, 50);
	view->SetHighColor(Hex(0x2c3d18));
	view->FillRoundRect(rect, radius, radius);
	BRect face = rect.InsetByCopy(1, 1);
	BPoint center(face.left + face.Width() / 2, face.top + face.Height() * 0.3f);
	BGradientRadial fill(center, std::max(face.Width(), face.Height()) * 0.65f);
	fill.AddColor(Hex(0xcbe8a2), 0);
	fill.AddColor(Hex(0xa6cc78), 178);
	fill.AddColor(Hex(0x93ba66), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	InnerShadow(view, face, radius - 1, 110);
	// The pixel grid
	view->BeginLineArray((int32)(face.Width() / 3) + 2);
	for (float x = face.left + 2; x < face.right - 1; x += 3)
		view->AddLine(BPoint(x, face.top + 2), BPoint(x, face.bottom - 1), make_color(0, 0, 0, 9));
	view->EndLineArray();
	view->PopState();
}


void
DrawWell(BView* view, BRect rect)
{
	float radius = Px(4);
	view->PushState();
	AlphaMode(view);
	LowerLip(view, rect, radius, 38);
	view->SetHighColor(0, 0, 0);
	view->FillRoundRect(rect, radius, radius);
	BRect face = rect.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	fill.AddColor(Hex(0x05070c), 0);
	fill.AddColor(Hex(0x0d121c), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	InnerShadow(view, face, radius - 1, 220);
	view->PopState();
}


void
DrawTray(BView* view, BRect rect)
{
	float radius = Px(8);
	view->PushState();
	AlphaMode(view);
	LowerLip(view, rect, radius, 30);
	BGradientLinear fill = Vertical(rect);
	fill.AddColor(Hex(0x0c1220), 0);
	fill.AddColor(Hex(0x141c2e), 255);
	view->FillRoundRect(rect, radius, radius, fill);
	InnerShadow(view, rect, radius, 200);
	view->PopState();
}


void
DrawInset(BView* view, BRect rect)
{
	float radius = Px(8);
	view->PushState();
	AlphaMode(view);
	LowerLip(view, rect, radius, 30);
	view->SetHighColor(Hex(0x080c16));
	view->FillRoundRect(rect, radius, radius);
	BRect face = rect.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	fill.AddColor(Hex(0x1a2640), 0);
	fill.AddColor(Hex(0x131c30), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	InnerShadow(view, face, radius - 1, 170);
	view->PopState();
}


void
DrawLamp(BView* view, BPoint center, float radius, rgb_color color, bool on)
{
	view->PushState();
	AlphaMode(view);
	if (on) {
		BGradientRadial halo(center, radius * 2.4f);
		halo.AddColor(Faded(color, 150), 0);
		halo.AddColor(Faded(color, 0), 255);
		view->FillEllipse(center, radius * 2.4f, radius * 2.4f, halo);
	}
	BGradientRadialFocus face(center, radius * 1.1f,
		center + BPoint(-radius * 0.2f, -radius * 0.3f));
	if (on) {
		face.AddColor(make_color(255, 255, 255), 0);
		face.AddColor(color, 115);
		face.AddColor(Darker(color, 0.4f), 255);
	} else {
		face.AddColor(Hex(0x777777), 0);
		face.AddColor(Hex(0x333333), 150);
		face.AddColor(Hex(0x111111), 255);
	}
	view->FillEllipse(center, radius, radius, face);
	view->SetHighColor(0, 0, 0, 150);
	view->StrokeEllipse(center, radius, radius);
	view->PopState();
}


void
DrawLedBar(BView* view, BRect rect, int count, int lit, rgb_color color)
{
	if (count <= 0)
		return;
	view->PushState();
	AlphaMode(view);
	float gap = std::max(roundf(Px(2)), 1.f);
	float width = (rect.Width() + 1 - gap * (count - 1)) / count;
	float radius = Px(1.5f);
	for (int i = 0; i < count; i++) {
		BRect r(rect.left + i * (width + gap), rect.top, rect.left + i * (width + gap) + width - 1,
			rect.bottom);
		if (i < lit) {
			view->SetHighColor(Faded(color, 60));
			view->FillRoundRect(r.InsetByCopy(-1.5f, -1.5f), radius + 1.5f, radius + 1.5f);
			BGradientLinear face = Vertical(r);
			rgb_color top = make_color(std::min(255, color.red + 60),
				std::min(255, color.green + 60), std::min(255, color.blue + 60));
			face.AddColor(top, 0);
			face.AddColor(color, 128);
			face.AddColor(Darker(color, 0.85f), 255);
			view->FillRoundRect(r, radius, radius, face);
		} else {
			view->SetHighColor(Faded(color, 33));
			view->FillRoundRect(r, radius, radius);
		}
	}
	view->PopState();
}


// #pragma mark - Seven segments


namespace {

const char*
Segments(char c)
{
	switch (c) {
		case '0': return "abcdef";
		case '1': return "bc";
		case '2': return "abged";
		case '3': return "abgcd";
		case '4': return "fgbc";
		case '5': return "afgcd";
		case '6': return "afgedc";
		case '7': return "abc";
		case '8': return "abcdefg";
		case '9': return "abcdfg";
		case '-': return "g";
	}
	return "";
}


const float kSkew = 0.1228f;	// tan 7°

}	// namespace


float
SevenSegmentWidth(float height, int digits)
{
	float w = height * 0.56f, advance = w + height * 0.2f;
	return digits * advance - height * 0.2f + height * kSkew + 2;
}


void
DrawSevenSegment(BView* view, BRect rect, const char* text, int digits, rgb_color color)
{
	float h = rect.Height() - 1;
	float w = h * 0.56f, t = h * 0.13f, gap = h * 0.025f, advance = w + h * 0.2f;
	std::string s(text);
	if ((int)s.length() < digits)
		s.insert(0, digits - s.length(), ' ');
	int cells = (int)s.length();
	float left = rect.right - SevenSegmentWidth(h, cells) + 1;
	view->PushState();
	AlphaMode(view);
	view->SetPenSize(std::max(t * 0.5f, 1.5f));
	for (int i = 0; i < cells; i++) {
		float x0 = left + i * advance;
		const char* on = Segments(s[i]);
		for (char seg = 'a'; seg <= 'g'; seg++) {
			// Each segment is a hexagon: horizontal or vertical
			BPoint p[6];
			bool horizontal = seg == 'a' || seg == 'd' || seg == 'g';
			if (horizontal) {
				float y = seg == 'a' ? t / 2 : seg == 'd' ? h - t / 2 : h / 2;
				float a = t / 2 + gap, b = w - t / 2 - gap;
				p[0] = BPoint(a, y); p[1] = BPoint(a + t / 2, y - t / 2);
				p[2] = BPoint(b - t / 2, y - t / 2); p[3] = BPoint(b, y);
				p[4] = BPoint(b - t / 2, y + t / 2); p[5] = BPoint(a + t / 2, y + t / 2);
			} else {
				float x = (seg == 'b' || seg == 'c') ? w - t / 2 : t / 2;
				bool upper = seg == 'b' || seg == 'f';
				float a = upper ? t / 2 + gap : h / 2 + gap;
				float b = upper ? h / 2 - gap : h - t / 2 - gap;
				p[0] = BPoint(x, a); p[1] = BPoint(x + t / 2, a + t / 2);
				p[2] = BPoint(x + t / 2, b - t / 2); p[3] = BPoint(x, b);
				p[4] = BPoint(x - t / 2, b - t / 2); p[5] = BPoint(x - t / 2, a + t / 2);
			}
			for (BPoint& q : p)
				q = BPoint(x0 + q.x + (h - q.y) * kSkew, rect.top + q.y);
			bool lit = strchr(on, seg) != NULL;
			if (lit) {
				view->SetHighColor(Faded(color, 70));
				view->StrokePolygon(p, 6, true);
				view->SetHighColor(color);
			} else
				view->SetHighColor(Faded(color, 23));
			view->FillPolygon(p, 6);
		}
	}
	view->PopState();
}


// #pragma mark - Dial, plate, text


void
DrawDial(BView* view, BRect rect, float value, const char* label, const char* readout)
{
	float size = std::min(rect.Width(), rect.Height());
	float k = size / 76;
	BPoint c(rect.left + rect.Width() / 2, rect.top + rect.Height() / 2);
	float r = size / 2 - 6 * k;
	value = std::max(0.f, std::min(1.f, value));
	view->PushState();
	AlphaMode(view);
	view->SetHighColor(0, 0, 0, 90);
	view->FillEllipse(c + BPoint(0, 1.5f * k), size / 2, size / 2);
	BGradientLinear ring(BPoint(c.x, c.y - size / 2), BPoint(c.x, c.y + size / 2));
	ring.AddColor(Hex(0xf2f4f8), 0);
	ring.AddColor(Hex(0x8e96a2), 128);
	ring.AddColor(Hex(0xdfe3ea), 255);
	view->FillEllipse(c, size / 2 - 0.5f, size / 2 - 0.5f, ring);
	view->SetHighColor(Hex(0x2c323c));
	view->StrokeEllipse(c, size / 2 - 0.5f, size / 2 - 0.5f);
	float faceR = size / 2 - 5 * k;
	BGradientRadialFocus face(c, faceR * 1.4f, BPoint(c.x, c.y - faceR * 0.3f));
	face.AddColor(Hex(0x22324f), 0);
	face.AddColor(Hex(0x0a101c), 255);
	view->FillEllipse(c, faceR, faceR, face);
	view->SetHighColor(0, 0, 0);
	view->StrokeEllipse(c, faceR, faceR);

	// Zones: value v is at 210 - 240 v degrees, counterclockwise from 3 o'clock
	struct { float from, to; rgb_color color; } zones[] = {
		{ 0, 0.25f, kRed }, { 0.25f, 0.5f, kAmber }, { 0.5f, 1, Hex(0x4fe07a) }
	};
	view->SetPenSize(4 * k);
	for (auto& zone : zones) {
		view->SetHighColor(zone.color);
		view->StrokeArc(c, r - 3 * k, r - 3 * k, 210 - 240 * zone.to, 240 * (zone.to - zone.from));
	}
	for (int i = 0; i <= 10; i++) {
		float a = (210 - 24 * i) * M_PI / 180;
		BPoint dir(cosf(a), -sinf(a));
		float inner = r - (i % 5 ? 9 : 13) * k;
		view->SetPenSize(i % 5 ? k : 1.8f * k);
		view->SetHighColor(Hex(0xe8eef8));
		view->StrokeLine(c + BPoint(dir.x * (r - 4 * k), dir.y * (r - 4 * k)),
			c + BPoint(dir.x * inner, dir.y * inner));
	}

	BFont font(be_bold_font);
	font.SetSize(std::max(size * 0.12f, 7.f));
	view->SetFont(&font);
	view->SetHighColor(kEngraved);
	view->DrawString(label, BPoint(c.x - font.StringWidth(label) / 2, c.y + size * 0.22f));
	font.SetSize(std::max(size * 0.13f, 7.f));
	view->SetFont(&font);
	DrawGlowString(view, readout, BPoint(c.x - font.StringWidth(readout) / 2, c.y + size * 0.38f),
		StyleColor(kStyleAmber));

	float a = (210 - 240 * value) * M_PI / 180;
	BPoint dir(cosf(a), -sinf(a));
	BPoint tip = c + BPoint(dir.x * (r - 10 * k), dir.y * (r - 10 * k));
	BPoint tail = c - BPoint(dir.x * 8 * k, dir.y * 8 * k);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	view->SetPenSize(4.5f * k);
	view->SetHighColor(255, 106, 58, 70);
	view->StrokeLine(tail, tip);
	view->SetPenSize(2.2f * k);
	view->SetHighColor(Hex(0xff6a3a));
	view->StrokeLine(tail, tip);
	view->FillEllipse(c, size * 0.07f, size * 0.07f, ring);
	view->SetPenSize(1);
	view->SetHighColor(Hex(0x2c323c));
	view->StrokeEllipse(c, size * 0.07f, size * 0.07f);
	// Glass glare over the top half
	BGradientLinear glare(BPoint(c.x, c.y - faceR), BPoint(c.x, c.y));
	glare.AddColor(make_color(255, 255, 255, 30), 0);
	glare.AddColor(make_color(255, 255, 255, 0), 255);
	view->FillArc(c, faceR - 1, faceR - 1, 20, 140, glare);
	view->PopState();
}


void
DrawPlate(BView* view, BRect rect, const char* text)
{
	float radius = Px(3);
	view->PushState();
	AlphaMode(view);
	view->SetHighColor(0, 0, 0, 110);
	view->FillRoundRect(rect.OffsetByCopy(0, 1), radius, radius);
	view->SetHighColor(Hex(0x5c430f));
	view->FillRoundRect(rect, radius, radius);
	BRect face = rect.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	fill.AddColor(Hex(0xf7e3a2), 0);
	fill.AddColor(Hex(0xd3a64a), 127);
	fill.AddColor(Hex(0xb8892c), 133);
	fill.AddColor(Hex(0xe0bb68), 255);
	view->FillRoundRect(face, radius - 1, radius - 1, fill);
	view->SetHighColor(255, 255, 255, 180);
	view->StrokeLine(BPoint(face.left + radius, face.top), BPoint(face.right - radius, face.top));
	BFont font;
	view->GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	BString shown(text);
	font.TruncateString(&shown, B_TRUNCATE_END, face.Width() - Px(8));
	float x = face.left + (face.Width() - font.StringWidth(shown.String())) / 2;
	float y = face.top + (face.Height() - (fh.ascent + fh.descent)) / 2 + fh.ascent;
	view->SetHighColor(255, 240, 200, 180);
	view->DrawString(shown.String(), BPoint(x, y + 1));
	view->SetHighColor(Hex(0x3b2a07));
	view->DrawString(shown.String(), BPoint(x, y));
	view->PopState();
}


void
DrawGlowString(BView* view, const char* text, BPoint where, rgb_color color, bool glow)
{
	view->PushState();
	AlphaMode(view);
	if (glow) {
		rgb_color halo = Faded(color, 40);
		view->SetHighColor(halo);
		const BPoint near[] = { BPoint(-1, 0), BPoint(1, 0), BPoint(0, -1), BPoint(0, 1) };
		for (const BPoint& d : near)
			view->DrawString(text, where + d);
		view->SetHighColor(Faded(color, 18));
		const BPoint far[] = { BPoint(-1.5f, -1.5f), BPoint(1.5f, -1.5f), BPoint(-1.5f, 1.5f),
			BPoint(1.5f, 1.5f) };
		for (const BPoint& d : far)
			view->DrawString(text, where + d);
	}
	view->SetHighColor(color);
	view->DrawString(text, where);
	view->PopState();
}


void
DrawStyledString(BView* view, const char* text, BPoint where, Style style)
{
	if (StyleGlows(style)) {
		view->PushState();
		AlphaMode(view);
		rgb_color glow = GlowColor(style);
		view->SetHighColor(Faded(glow, 46));
		const BPoint near[] = { BPoint(-1, 0), BPoint(1, 0), BPoint(0, -1), BPoint(0, 1) };
		for (const BPoint& d : near)
			view->DrawString(text, where + d);
		view->SetHighColor(Faded(glow, 20));
		const BPoint far[] = { BPoint(-1.5f, -1.5f), BPoint(1.5f, -1.5f), BPoint(-1.5f, 1.5f),
			BPoint(1.5f, 1.5f) };
		for (const BPoint& d : far)
			view->DrawString(text, where + d);
		view->SetHighColor(StyleColor(style));
		view->DrawString(text, where);
		view->PopState();
		return;
	}
	view->PushState();
	AlphaMode(view);
	if (style == kStyleEngraved) {
		view->SetHighColor(0, 0, 0, 170);
		view->DrawString(text, where + BPoint(0, -1));
	} else if (style == kStyleEtched) {
		view->SetHighColor(255, 255, 255, 150);
		view->DrawString(text, where + BPoint(0, 1));
	}
	view->SetHighColor(StyleColor(style));
	view->DrawString(text, where);
	view->PopState();
}


// #pragma mark - Surfaces


Surface::Surface(const char* name, uint32 flags)
	:
	BView(name, flags | B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
Surface::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	DrawSurface(this, updateRect);
}


static void
InvalidateChildren(BView* view)
{
	for (BView* child = view->ChildAt(0); child != NULL; child = child->NextSibling()) {
		child->Invalidate();
		InvalidateChildren(child);
	}
}


void
Surface::InvalidateSurface()
{
	Invalidate();
	InvalidateChildren(this);
}


// What's drawn over a surface depends on its size: redraw it all
void
Surface::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	Invalidate();
	InvalidateChildren(this);
}


// Draws the surface `view` (with its origin at `offset` in that surface)
// sits on, and what that surface sits on in turn
static void
DrawUnder(BView* into, BView* view, BPoint offset, BRect update)
{
	BView* parent = view;
	Surface* surface = NULL;
	while (parent->Parent() != NULL && surface == NULL) {
		offset = parent->ConvertToParent(offset);
		update = parent->ConvertToParent(update);
		parent = parent->Parent();
		surface = dynamic_cast<Surface*>(parent);
	}
	if (surface == NULL) {
		if (into == view) {
			into->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
			into->FillRect(update);
		}
		return;
	}
	// `offset` is now where into's origin is, in the surface
	into->PushState();
	into->SetOrigin(-offset.x, -offset.y);
	if (dynamic_cast<ConsoleView*>(surface) == NULL)
		DrawUnder(into, surface, B_ORIGIN, update);
	surface->DrawSurface(into, update);
	into->PopState();
}


void
DrawBackground(BView* view, BRect updateRect)
{
	DrawUnder(view, view, B_ORIGIN, updateRect);
}


void
DrawSurfaceBehind(BView* into, BView* view)
{
	BView* surface = view->Parent();
	BPoint offset = view->Frame().LeftTop();
	while (surface != NULL && dynamic_cast<Surface*>(surface) == NULL) {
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
	static_cast<Surface*>(surface)->DrawSurface(into, bounds.OffsetByCopy(offset));
	into->PopState();
}


ClearView::ClearView(const char* name, BLayout* layout)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE, layout)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
ClearView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
}


ConsoleView::ConsoleView(const char* name)
	:
	Surface(name)
{
}


void
ConsoleView::DrawSurface(BView* view, BRect updateRect)
{
	DrawEnamel(view, Bounds());
}


ModuleView::ModuleView(const char* name, bool brassScrews)
	:
	Surface(name),
	fBrass(brassScrews)
{
}


void
ModuleView::DrawSurface(BView* view, BRect updateRect)
{
	DrawModule(view, Bounds(), fBrass);
}


SteelView::SteelView(const char* name)
	:
	Surface(name)
{
}


void
SteelView::DrawSurface(BView* view, BRect updateRect)
{
	DrawSteel(view, Bounds(), Px(10));
}


GlassView::GlassView(const char* name)
	:
	Surface(name)
{
}


void
GlassView::DrawSurface(BView* view, BRect updateRect)
{
	DrawGlass(view, Bounds(), Px(6));
	DrawScanlines(view, Bounds().InsetByCopy(2, 2), 22);
}


LcdView::LcdView(const char* name)
	:
	Surface(name)
{
}


void
LcdView::DrawSurface(BView* view, BRect updateRect)
{
	DrawLcd(view, Bounds());
}


TableView::TableView(const char* name, rgb_color wash, uint8 fromAlpha, uint8 toAlpha)
	:
	GlassView(name),
	fWash(wash),
	fFromAlpha(fromAlpha),
	fToAlpha(toAlpha)
{
}


void
TableView::SetRow(int index, BView* first)
{
	if (index >= (int)fRows.size()) {
		fRows.resize(index + 1, NULL);
		fHighlighted.resize(index + 1, false);
	}
	fRows[index] = first;
}


void
TableView::SetHighlight(int index, bool highlight)
{
	if (index < 0 || index >= (int)fRows.size() || fHighlighted[index] == highlight)
		return;
	fHighlighted[index] = highlight;
	InvalidateSurface();
}


void
TableView::DrawSurface(BView* view, BRect updateRect)
{
	GlassView::DrawSurface(view, updateRect);
	BRect bounds = Bounds();
	int count = fRows.size();
	view->PushState();
	AlphaMode(view);
	for (int i = 0; i < count; i++) {
		if (fRows[i] == NULL)
			continue;
		BRect frame = fRows[i]->Frame();
		float gap = i + 1 < count && fRows[i + 1] != NULL
			? (fRows[i + 1]->Frame().top - frame.bottom) / 2 : Px(4);
		float top = i > 0 && fRows[i - 1] != NULL
			? frame.top - (frame.top - fRows[i - 1]->Frame().bottom) / 2 : frame.top - gap;
		BRect row(bounds.left + Px(4), top, bounds.right - Px(4), frame.bottom + gap);
		if (fHighlighted[i]) {
			BGradientLinear wash(row.LeftTop(), row.RightTop());
			wash.AddColor(Faded(fWash, fFromAlpha), 0);
			wash.AddColor(Faded(fWash, fToAlpha), 255);
			view->FillRect(row, wash);
		}
		if (i > 0) {
			view->SetHighColor(120, 170, 255, 22);
			view->StrokeLine(row.LeftTop(), row.RightTop());
		}
	}
	view->PopState();
}


InsetView::InsetView(const char* name, const char* title)
	:
	Surface(name),
	fTitle(title != NULL ? title : ""),
	fLampOn(false),
	fLampColor(kGreen)
{
}


float
InsetView::TitleHeight() const
{
	if (fTitle.empty())
		return Px(10);
	font_height fh;
	be_bold_font->GetHeight(&fh);
	return Px(10) + fh.ascent + fh.descent + Px(6);
}


void
InsetView::SetLamp(bool on, rgb_color color)
{
	if (on == fLampOn && color == fLampColor)
		return;
	fLampOn = on;
	fLampColor = color;
	Invalidate(BRect(0, 0, Bounds().right, TitleHeight()));
}


void
InsetView::SetTitle(const char* title)
{
	if (fTitle == title)
		return;
	fTitle = title;
	InvalidateSurface();
}


void
InsetView::DrawSurface(BView* view, BRect updateRect)
{
	BRect bounds = Bounds();
	bounds.bottom -= 1;
	DrawInset(view, bounds);
	if (fTitle.empty())
		return;
	view->PushState();
	view->SetFont(be_bold_font);
	font_height fh;
	be_bold_font->GetHeight(&fh);
	float baseline = Px(10) + fh.ascent;
	float r = Px(4.5f);
	DrawLamp(view, BPoint(Px(14) + r, baseline - fh.ascent / 2 + 1), r, fLampColor, fLampOn);
	DrawStyledString(view, fTitle.c_str(), BPoint(Px(14) + 2 * r + Px(7), baseline), kStyleWhite);
	view->PopState();
}


// #pragma mark - Label


Label::Label(const char* name, const char* text, Style style, bool bold)
	:
	BStringView(name, text),
	fStyle(style)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetFlags(Flags() | B_FULL_UPDATE_ON_RESIZE);
	if (bold || style == kStyleEngraved || style == kStyleEtched || style == kStyleHeading)
		SetFont(be_bold_font);
	if (style == kStyleHeading || style == kStyleEngraved || style == kStyleEtched)
		SetFontSize(be_plain_font->Size() * 11 / 12);
}


void
Label::SetStyle(Style style)
{
	if (style == fStyle)
		return;
	fStyle = style;
	Invalidate();
}


void
Label::SetBold(bool bold)
{
	BFont font(bold ? be_bold_font : be_plain_font);
	BFont current;
	GetFont(&current);
	font.SetSize(current.Size());
	SetFont(&font);
	Invalidate();
}


void
Label::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	if (Text() == NULL || Text()[0] == '\0')
		return;
	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	BRect bounds = Bounds();
	BString text(Text());
	if (font.StringWidth(text.String()) > bounds.Width())
		font.TruncateString(&text, B_TRUNCATE_END, bounds.Width());
	float width = font.StringWidth(text.String());
	float x = bounds.left;
	if (Alignment() == B_ALIGN_RIGHT)
		x = bounds.right - width;
	else if (Alignment() == B_ALIGN_CENTER)
		x = bounds.left + (bounds.Width() - width) / 2;
	float y = bounds.top + roundf((bounds.Height() + 1 - (fh.ascent + fh.descent)) / 2 + fh.ascent);
	DrawStyledString(this, text.String(), BPoint(x, y), fStyle);
}


// #pragma mark - Key


Key::Key(const char* label, BMessage* message, KeyColor color)
	:
	BButton(label, message),
	fColor(color),
	fShowLamp(false),
	fLampOn(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetFont(be_bold_font);
	SetFlags(Flags() | B_FULL_UPDATE_ON_RESIZE);
}


// BButton measured its label with the font it had: measure again
void
Key::SetFont(const BFont* font, uint32 mask)
{
	BButton::SetFont(font, mask);
	InvalidateLayout();
}


// Never narrower than an explicit minimum width
BSize
Key::MaxSize()
{
	BSize max = BButton::MaxSize();
	BSize min = MinSize();
	max.width = std::max(max.width, min.width);
	max.height = std::max(max.height, min.height);
	return max;
}


void
Key::SetKeyColor(KeyColor color)
{
	if (color == fColor)
		return;
	fColor = color;
	Invalidate();
}


void
Key::SetLamp(bool show, bool on)
{
	if (show == fShowLamp && on == fLampOn)
		return;
	fShowLamp = show;
	fLampOn = on;
	Invalidate();
}


void
Key::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	float radius = Px(5);
	bool enabled = IsEnabled();
	bool pressed = Value() == B_CONTROL_ON;
	bool selector = fShowLamp && fColor == kKeyPlain;
	bool lit = fShowLamp && fLampOn;
	KeyColor color = enabled ? fColor : kKeyPlain;

	PushState();
	AlphaMode(this);
	BRect cap = bounds.InsetByCopy(Px(2), Px(2));
	cap.bottom -= Px(1);
	if (IsDefault()) {
		// The default key sits in a steel ring
		BRect ring = bounds.InsetByCopy(1, 1);
		BGradientLinear steel = Vertical(ring);
		steel.AddColor(Hex(0x9aa2ae), 0);
		steel.AddColor(Hex(0xe6eaf0), 255);
		SetHighColor(Hex(0x3c4350));
		FillRoundRect(ring, radius + Px(3), radius + Px(3));
		FillRoundRect(ring.InsetByCopy(1, 1), radius + Px(2), radius + Px(2), steel);
		cap = bounds.InsetByCopy(Px(4), Px(4));
	}

	// Shadow and edge
	SetHighColor(0, 0, 0, pressed ? 70 : 140);
	FillRoundRect(cap.OffsetByCopy(0, pressed ? 1 : 2), radius, radius);
	if (lit) {
		SetHighColor(255, 170, 40, 50);
		FillRoundRect(cap.InsetByCopy(-Px(2), -Px(2)), radius + Px(2), radius + Px(2));
	}
	SetHighColor(Hex(0x070a12));
	FillRoundRect(cap, radius, radius);

	uint32 stops[3];
	rgb_color text;
	rgb_color glow = make_color(0, 0, 0, 0);
	if (!enabled) {
		stops[0] = 0x2b3346; stops[1] = 0x1d2433; stops[2] = 0x191f2c;
		text = Hex(0x6e7a94);
	} else if (selector) {
		stops[0] = 0x56627e; stops[1] = 0x34405a; stops[2] = 0x2b3550;
		text = Hex(0xaeb9cf);
	} else {
		switch (color) {
			case kKeyGreen:
				stops[0] = 0x2f8a4a; stops[1] = 0x1a5a2e; stops[2] = 0x154a26;
				text = Hex(0xeafff0); glow = Hex(0x49ff7a);
				break;
			case kKeyAmber:
				if (lit) {
					stops[0] = 0xc88a26; stops[1] = 0x8e5a12; stops[2] = 0x7a4c0e;
					text = Hex(0xfff3d8);
				} else {
					stops[0] = 0xa8741e; stops[1] = 0x7a4f10; stops[2] = 0x66410c;
					text = Hex(0xfff6e0);
				}
				glow = Hex(0xffae2e);
				break;
			case kKeyRed:
				stops[0] = 0xb0382c; stops[1] = 0x7c1f17; stops[2] = 0x661812;
				text = Hex(0xfff0ee); glow = Hex(0xff5a48);
				break;
			case kKeyBlue:
				stops[0] = 0x2f68a8; stops[1] = 0x1c4478; stops[2] = 0x163862;
				text = Hex(0xeef6ff); glow = Hex(0x5ab8ff);
				break;
			case kKeyBrass:
				stops[0] = 0xf3d98a; stops[1] = 0xc99a3c; stops[2] = 0xa77c27;
				text = Hex(0x3a2906);
				break;
			default:
				stops[0] = 0x4a5670; stops[1] = 0x2a3348; stops[2] = 0x222a3c;
				text = Hex(0xe8eef8);
				break;
		}
	}
	BRect face = cap.InsetByCopy(1, 1);
	BGradientLinear fill = Vertical(face);
	if (pressed) {
		fill.AddColor(Darker(Hex(stops[2]), 0.85f), 0);
		fill.AddColor(Hex(stops[1]), 153);
		fill.AddColor(Hex(stops[0]), 255);
	} else {
		fill.AddColor(Hex(stops[0]), 0);
		fill.AddColor(Hex(stops[1]), 153);
		fill.AddColor(Hex(stops[2]), 255);
	}
	FillRoundRect(face, radius - 1, radius - 1, fill);
	if (!pressed) {
		SetHighColor(255, 255, 255, enabled ? (fColor == kKeyAmber && lit ? 150 : 72) : 20);
		StrokeLine(BPoint(face.left + radius - 1, face.top), BPoint(face.right - radius + 1, face.top));
		SetHighColor(0, 0, 0, 115);
		SetPenSize(std::max(Px(2), 1.f));
		StrokeLine(BPoint(face.left + radius - 1, face.bottom - Px(1) + 1),
			BPoint(face.right - radius + 1, face.bottom - Px(1) + 1));
		SetPenSize(1);
	}

	// Label, and the lamp before it
	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float lampR = Px(3.5f);
	float lampSpace = fShowLamp ? 2 * lampR + Px(7) : 0;
	BString label(Label());
	font.TruncateString(&label, B_TRUNCATE_END, face.Width() - Px(8) - lampSpace);
	float width = font.StringWidth(label.String()) + lampSpace;
	float x = face.left + (face.Width() - width) / 2;
	float y = face.top + roundf((face.Height() - (fh.ascent + fh.descent)) / 2 + fh.ascent)
		+ (pressed ? 1 : 0);
	if (fShowLamp) {
		BPoint center(x + lampR, y - fh.ascent / 2 + 1);
		if (lit)
			DrawLamp(this, center, lampR, Hex(0xffb52e), true);
		else {
			SetHighColor(Hex(0x3a2a12));
			FillEllipse(center, lampR, lampR);
			SetHighColor(0, 0, 0, 150);
			StrokeEllipse(center, lampR, lampR);
		}
		x += lampSpace;
	}
	if (color == kKeyBrass && enabled) {
		SetHighColor(255, 240, 200, 150);
		DrawString(label.String(), BPoint(x, y + 1));
	} else if (glow.alpha != 0 && enabled) {
		// A lit label: a halo in the key's colour under the text
		SetHighColor(Faded(glow, 60));
		const BPoint near[] = { BPoint(-1, 0), BPoint(1, 0), BPoint(0, -1), BPoint(0, 1) };
		for (const BPoint& d : near)
			DrawString(label.String(), BPoint(x, y) + d);
	}
	SetHighColor(text);
	DrawString(label.String(), BPoint(x, y));

	// Keyboard focus: a glowing ring in the system's navigation colour
	if (IsFocus() && Window() != NULL && Window()->IsActive()) {
		rgb_color focus = ui_color(B_KEYBOARD_NAVIGATION_COLOR);
		BRect ring = cap.InsetByCopy(-Px(1.5f), -Px(1.5f));
		SetPenSize(std::max(Px(4), 3.f));
		SetHighColor(Faded(focus, 70));
		StrokeRoundRect(ring, radius + Px(1.5f), radius + Px(1.5f));
		SetPenSize(std::max(Px(2), 1.5f));
		SetHighColor(focus);
		StrokeRoundRect(ring, radius + Px(1.5f), radius + Px(1.5f));
	}
	PopState();
}


// #pragma mark - WarpButton


WarpButton::WarpButton(const char* label, BMessage* message)
	:
	BButton(label, message)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 16 / 12);
	SetFont(&font);
}


BSize
WarpButton::MinSize()
{
	return BSize(Px(96), Px(96));
}


BSize
WarpButton::MaxSize()
{
	return MinSize();
}


BSize
WarpButton::PreferredSize()
{
	return MinSize();
}


void
WarpButton::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	float size = std::min(bounds.Width(), bounds.Height()) - Px(4);
	BPoint c(bounds.left + bounds.Width() / 2, bounds.top + bounds.Height() / 2 - Px(1));
	float R = size / 2;
	bool enabled = IsEnabled();
	bool pressed = Value() == B_CONTROL_ON;

	PushState();
	AlphaMode(this);
	SetHighColor(0, 0, 0, 120);
	FillEllipse(c + BPoint(0, Px(3)), R, R);
	BGradientRadialFocus chrome(c, R * 1.2f, BPoint(c.x, c.y - R * 0.3f));
	chrome.AddColor(Hex(0xf4f6fa), 0);
	chrome.AddColor(Hex(0x9098a6), 153);
	chrome.AddColor(Hex(0x4a515c), 255);
	FillEllipse(c, R, R, chrome);
	SetHighColor(Hex(0x20252e));
	StrokeEllipse(c, R, R);
	SetHighColor(255, 255, 255, 200);
	StrokeArc(c, R - 1, R - 1, 45, 90);

	float r = R - Px(9);
	if (enabled) {
		for (int i = 5; i >= 1; i--) {
			SetHighColor(255, 110, 40, 22);
			FillEllipse(c, r + i * Px(1.8f), r + i * Px(1.8f));
		}
	}
	SetHighColor(0, 0, 0, 160);
	FillEllipse(c, r + 1, r + 1);
	BGradientRadialFocus cap(c, r * 1.15f, BPoint(c.x - r * 0.1f, c.y - r * 0.3f));
	if (enabled && !pressed) {
		cap.AddColor(Hex(0xffd2a0), 0);
		cap.AddColor(Hex(0xff7a2a), 89);
		cap.AddColor(Hex(0xc8340e), 178);
		cap.AddColor(Hex(0x7a1a06), 255);
	} else if (enabled) {
		cap.AddColor(Hex(0xe8a070), 0);
		cap.AddColor(Hex(0xd85a1a), 89);
		cap.AddColor(Hex(0xa0280a), 178);
		cap.AddColor(Hex(0x5a1204), 255);
	} else {
		cap.AddColor(Hex(0x6e5a52), 0);
		cap.AddColor(Hex(0x4a2c24), 128);
		cap.AddColor(Hex(0x2a1612), 255);
	}
	FillEllipse(c, r, r, cap);
	// The cap's rim: dark below, light above
	SetPenSize(std::max(Px(1.5f), 1.f));
	SetHighColor(0, 0, 0, 90);
	StrokeArc(c, r - 1, r - 1, 200, 140);
	SetHighColor(255, 255, 255, enabled ? 110 : 40);
	StrokeArc(c, r - 1, r - 1, 30, 120);
	SetPenSize(1);

	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	const char* label = Label() != NULL ? Label() : "";
	BPoint where(c.x - font.StringWidth(label) / 2,
		roundf(c.y + (fh.ascent - fh.descent) / 2) + (pressed ? 1 : 0));
	if (enabled) {
		SetHighColor(122, 26, 6, 160);
		DrawString(label, where + BPoint(0, 1));
		DrawGlowString(this, label, where, Hex(0xfff4e8));
	} else {
		SetHighColor(Hex(0x9a8278));
		DrawString(label, where);
	}

	if (IsFocus() && Window() != NULL && Window()->IsActive()) {
		SetHighColor(ui_color(B_KEYBOARD_NAVIGATION_COLOR));
		SetPenSize(std::max(Px(2), 1.f));
		StrokeEllipse(c, R + Px(1), R + Px(1));
	}
	PopState();
}


// #pragma mark - SelectorView


SelectorView::SelectorView(const char* name, bool small)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fCards(new BCardLayout()),
	fSelection(-1),
	fSmall(small),
	fWhat(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	fPages = new ClearView("pages", fCards);
	BGroupLayout* layout = new BGroupLayout(B_HORIZONTAL, Px(5));
	SetLayout(layout);
	layout->SetInsets(Px(5), Px(5), Px(5), Px(6));
}


void
SelectorView::AttachedToWindow()
{
	BView::AttachedToWindow();
	for (int32 i = 0; BView* child = ChildAt(i); i++) {
		if (Key* key = dynamic_cast<Key*>(child))
			key->SetTarget(this);
	}
}


void
SelectorView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	bounds.bottom -= 1;
	DrawTray(this, bounds);
}


void
SelectorView::AddTab(const char* label, BView* page)
{
	BMessage* message = new BMessage(kMsgSelectorKey);
	message->AddInt32("index", CountTabs());
	Key* key = new Key(label, message);
	key->SetLamp(true, false);
	if (fSmall) {
		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size() * 11.5f / 12);
		key->SetFont(&font);
	}
	key->SetExplicitMinSize(BSize(B_SIZE_UNSET, Px(fSmall ? 26 : 32)));
	key->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, Px(fSmall ? 26 : 32)));
	GetLayout()->AddView(key);
	fCards->AddView(page);
	if (fSelection < 0)
		Select(0);
}


int
SelectorView::CountTabs() const
{
	return CountChildren();
}


BView*
SelectorView::PageAt(int index) const
{
	BLayoutItem* item = fCards->ItemAt(index);
	return item != NULL ? item->View() : NULL;
}


void
SelectorView::Select(int index)
{
	if (index < 0 || index >= CountTabs())
		return;
	fSelection = index;
	for (int32 i = 0; BView* child = ChildAt(i); i++) {
		if (Key* key = dynamic_cast<Key*>(child)) {
			key->SetKeyColor(i == index ? kKeyAmber : kKeyPlain);
			key->SetLamp(true, i == index);
		}
	}
	fCards->SetVisibleItem(index);
	if (fWhat != 0 && Window() != NULL) {
		BMessage message(fWhat);
		message.AddInt32("tab", index);
		Window()->PostMessage(&message);
	}
}


void
SelectorView::MessageReceived(BMessage* message)
{
	if (message->what == kMsgSelectorKey) {
		Select(message->GetInt32("index", 0));
		return;
	}
	BView::MessageReceived(message);
}


// #pragma mark - SevenSegmentView


SevenSegmentView::SevenSegmentView(const char* name, int digits, rgb_color color, float height)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fText("0"),
	fDigits(digits),
	fColor(color),
	fHeight(height)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
SevenSegmentView::PreferredSize()
{
	float h = Px(fHeight);
	return BSize(ceilf(SevenSegmentWidth(h, fDigits) + Px(14)), ceilf(h + Px(10)));
}


BSize
SevenSegmentView::MinSize()
{
	return PreferredSize();
}


BSize
SevenSegmentView::MaxSize()
{
	return PreferredSize();
}


void
SevenSegmentView::SetText(const char* text)
{
	if (fText == text)
		return;
	fText = text;
	if ((int)fText.length() > fDigits) {
		fDigits = fText.length();
		InvalidateLayout();
	}
	Invalidate();
}


void
SevenSegmentView::SetValue(long value)
{
	SetText(std::to_string(value).c_str());
}


void
SevenSegmentView::SetColor(rgb_color color)
{
	if (color == fColor)
		return;
	fColor = color;
	Invalidate();
}


void
SevenSegmentView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	bounds.bottom -= 1;
	DrawWell(this, bounds);
	float h = Px(fHeight);
	BRect digits(bounds.left + Px(7), bounds.top + (bounds.Height() - h) / 2,
		bounds.right - Px(7), bounds.top + (bounds.Height() - h) / 2 + h);
	DrawSevenSegment(this, digits, fText.c_str(), fDigits, fColor);
}


// #pragma mark - LedBarView


LedBarView::LedBarView(const char* name, int count, float width, float height)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fCount(count),
	fLit(0),
	fColor(kGreen),
	fGauge(true),
	fWidth(width),
	fHeight(height)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
LedBarView::PreferredSize()
{
	return BSize(ceilf(Px(fWidth + 14)), ceilf(Px(fHeight + 12)));
}


BSize
LedBarView::MinSize()
{
	return PreferredSize();
}


BSize
LedBarView::MaxSize()
{
	return PreferredSize();
}


void
LedBarView::SetLevel(int count, int lit, const rgb_color* color)
{
	bool gauge = color == NULL;
	rgb_color c = gauge ? fColor : *color;
	if (count == fCount && lit == fLit && gauge == fGauge && c == fColor)
		return;
	fCount = count;
	fLit = lit;
	fGauge = gauge;
	fColor = c;
	Invalidate();
}


void
LedBarView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	bounds.bottom -= 1;
	DrawWell(this, bounds);
	rgb_color color = fGauge ? GaugeColor(fCount > 0 ? (float)fLit / fCount : 0) : fColor;
	DrawLedBar(this, bounds.InsetByCopy(Px(7), Px(6)), fCount, fLit, color);
}


// #pragma mark - DialView


DialView::DialView(const char* name, const char* label, float size)
	:
	BView(name, B_WILL_DRAW),
	fLabel(label),
	fReadout(""),
	fValue(0),
	fSize(size)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
DialView::PreferredSize()
{
	return BSize(ceilf(Px(fSize)), ceilf(Px(fSize)));
}


BSize
DialView::MinSize()
{
	return PreferredSize();
}


BSize
DialView::MaxSize()
{
	return PreferredSize();
}


void
DialView::SetValue(float value, const char* readout)
{
	if (value == fValue && fReadout == readout)
		return;
	fValue = value;
	fReadout = readout;
	Invalidate();
}


void
DialView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	DrawDial(this, Bounds(), fValue, fLabel.c_str(), fReadout.c_str());
}


// #pragma mark - HologramView


HologramView::HologramView(const char* name)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
HologramView::MinSize()
{
	return BSize(ceilf(Px(200)), ceilf(Px(120)));
}


BSize
HologramView::PreferredSize()
{
	return BSize(ceilf(Px(330)), ceilf(Px(148)));
}


void
HologramView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	bounds.bottom -= 1;
	float radius = Px(6);
	PushState();
	AlphaMode(this);
	LowerLip(this, bounds, radius, 38);
	SetHighColor(0, 0, 0);
	FillRoundRect(bounds, radius, radius);
	BRect glass = bounds.InsetByCopy(1, 1);
	float w = glass.Width(), h = glass.Height();
	BGradientRadial deep(BPoint(glass.left + w / 2, glass.top + h * 0.8f), std::max(w, h) * 0.65f);
	deep.AddColor(Hex(0x0c3048), 0);
	deep.AddColor(Hex(0x050c18), 204);
	deep.AddColor(Hex(0x050c18), 255);
	FillRoundRect(glass, radius - 1, radius - 1, deep);

	// The beam rises from the pad and widens
	BPoint pad(glass.left + w / 2, glass.bottom - h * 0.1f);
	float padR = std::min(w * 0.15f, Px(48));
	BPoint beam[4] = {
		BPoint(pad.x - padR * 0.85f, pad.y), BPoint(pad.x + padR * 0.85f, pad.y),
		BPoint(pad.x + w * 0.38f, glass.top + h * 0.07f),
		BPoint(pad.x - w * 0.38f, glass.top + h * 0.07f)
	};
	BGradientLinear light(BPoint(pad.x, pad.y), BPoint(pad.x, glass.top + h * 0.07f));
	light.AddColor(make_color(80, 220, 255, 140), 0);
	light.AddColor(make_color(80, 220, 255, 0), 255);
	FillPolygon(beam, 4, light);

	float side = std::min(w * 0.6f, (h * 0.68f) * 100 / 60);
	BRect frame(pad.x - side / 2, glass.top + h * 0.1f, pad.x + side / 2,
		glass.top + h * 0.1f + side * 0.6f);
	DrawContent(frame);

	BGradientRadialFocus padFace(pad, padR, BPoint(pad.x, pad.y - Px(3)));
	padFace.AddColor(Hex(0xbff4ff), 0);
	padFace.AddColor(Hex(0x2aa8d8), 128);
	padFace.AddColor(Hex(0x0a2a44), 255);
	FillEllipse(pad, padR, padR / 6, padFace);
	SetHighColor(159, 232, 255);
	StrokeEllipse(pad, padR, padR / 6);
	SetHighColor(120, 230, 255, 100);
	StrokeEllipse(pad, padR * 1.3f, padR * 1.3f / 6 + Px(2));

	DrawScanlines(this, glass.InsetByCopy(2, 2), 60);
	InnerShadow(this, glass, radius - 1, 200);
	PopState();
}


// #pragma mark - PlateView


PlateView::PlateView(const char* name)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_FRAME_EVENTS)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size() * 14 / 12);
	SetFont(&font);
}


// Room round the name for the plate's edges
static const float kPlatePadding = 30;
// The plate is at most this wide when space is short: wide enough for the
// longest name the game takes (20 letters) in the smallest font
static const float kPlateMaxMinWidth = 172;


BSize
PlateView::PreferredSize()
{
	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float width = std::max(font.StringWidth(fText.c_str()), Px(40));
	return BSize(ceilf(width + Px(kPlatePadding)), ceilf(fh.ascent + fh.descent + Px(8)));
}


BSize
PlateView::MaxSize()
{
	return BSize(B_SIZE_UNLIMITED, PreferredSize().height);
}


BSize
PlateView::MinSize()
{
	// The whole name in the plate's font, unless that takes more room than
	// a long name gets: then a smaller font
	BSize size = PreferredSize();
	size.width = std::min(size.width, ceilf(Px(kPlateMaxMinWidth)));
	return size;
}


bool
PlateView::_Fit(float width, BFont* font)
{
	GetFont(font);
	float room = width - Px(kPlatePadding);
	float smallest = be_plain_font->Size() * 11 / 12;
	while (font->StringWidth(fText.c_str()) > room && font->Size() > smallest)
		font->SetSize(std::max(smallest, font->Size() - 0.5f));
	return font->StringWidth(fText.c_str()) > room;
}


void
PlateView::_UpdateToolTip()
{
	BFont font;
	// Cut short: the full name in a tooltip
	if (_Fit(std::min(Bounds().Width(), PreferredSize().width), &font))
		SetToolTip(fText.c_str());
	else
		SetToolTip((const char*)NULL);
}


void
PlateView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_UpdateToolTip();
}


void
PlateView::SetText(const char* text)
{
	if (fText == text)
		return;
	fText = text;
	InvalidateLayout();
	Invalidate();
	_UpdateToolTip();
}


void
PlateView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	BSize preferred = PreferredSize();
	// As wide as the name, not as wide as the space
	if (bounds.Width() > preferred.width)
		bounds.right = bounds.left + preferred.width;
	bounds.bottom -= 1;
	BFont font;
	_Fit(bounds.Width(), &font);
	PushState();
	SetFont(&font, B_FONT_SIZE);
	DrawPlate(this, bounds, fText.c_str());
	PopState();
}


// #pragma mark - LampView


LampView::LampView(const char* name, rgb_color color, float radius)
	:
	BView(name, B_WILL_DRAW),
	fColor(color),
	fRadius(radius),
	fOn(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


BSize
LampView::MinSize()
{
	float side = ceilf(Px(fRadius) * 2 + Px(8));
	return BSize(side, side);
}


BSize
LampView::MaxSize()
{
	return MinSize();
}


void
LampView::SetOn(bool on)
{
	if (on == fOn)
		return;
	fOn = on;
	Invalidate();
}


void
LampView::SetColor(rgb_color color)
{
	if (color == fColor)
		return;
	fColor = color;
	Invalidate();
}


void
LampView::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	BRect bounds = Bounds();
	DrawLamp(this, BPoint(bounds.left + bounds.Width() / 2, bounds.top + bounds.Height() / 2),
		Px(fRadius), fColor, fOn);
}


// #pragma mark - Toggle


Toggle::Toggle(const char* name, const char* label, BMessage* message)
	:
	BCheckBox(name, label, message)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetFlags(Flags() | B_FULL_UPDATE_ON_RESIZE);
}


void
Toggle::_Geometry(BPoint* lamp, float* radius, BPoint* label)
{
	BRect bounds = Bounds();
	font_height fh;
	GetFontHeight(&fh);
	float textHeight = ceilf(fh.ascent + fh.descent);
	float y = bounds.top + roundf((bounds.Height() + 1 - textHeight) / 2 + fh.ascent);
	float r = roundf(textHeight * 0.32f);
	*radius = r;
	*lamp = BPoint(bounds.left + r + Px(4), roundf(y - fh.ascent / 2 + 1));
	*label = BPoint(lamp->x + r + Px(10), y);
}


BSize
Toggle::MinSize()
{
	font_height fh;
	GetFontHeight(&fh);
	float textHeight = ceilf(fh.ascent + fh.descent);
	float r = roundf(textHeight * 0.32f);
	float width = 2 * r + Px(14) + (Label() != NULL ? StringWidth(Label()) : 0) + Px(4);
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(ceilf(width), ceilf(textHeight + Px(10))));
}


BSize
Toggle::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(B_SIZE_UNLIMITED, MinSize().height));
}


BSize
Toggle::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}


void
Toggle::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	font_height fh;
	GetFontHeight(&fh);
	BPoint center;
	float r;
	BPoint where;
	_Geometry(&center, &r, &where);
	float y = where.y;
	bool on = Value() == B_CONTROL_ON;
	bool enabled = IsEnabled();

	PushState();
	AlphaMode(this);
	// A bezel round the lamp
	SetHighColor(0, 0, 0, 150);
	FillEllipse(center, r + Px(2.5f), r + Px(2.5f));
	SetHighColor(255, 255, 255, 28);
	StrokeEllipse(center, r + Px(2.5f), r + Px(2.5f));
	DrawLamp(this, center, r, kGreen, on && enabled);

	float x = where.x;
	if (Label() != NULL)
		DrawStyledString(this, Label(), BPoint(x, y), enabled ? kStyleText : kStyleDim);

	if (IsFocus() && Window() != NULL && Window()->IsActive()) {
		rgb_color focus = ui_color(B_KEYBOARD_NAVIGATION_COLOR);
		float width = Label() != NULL ? StringWidth(Label()) : 0;
		SetHighColor(Faded(focus, 90));
		SetPenSize(std::max(Px(3), 2.f));
		StrokeLine(BPoint(x, y + fh.descent), BPoint(x + width, y + fh.descent));
		SetPenSize(1);
		SetHighColor(focus);
		StrokeLine(BPoint(x, y + fh.descent), BPoint(x + width, y + fh.descent));
	}
	PopState();
}


// #pragma mark - TextBlock


TextBlock::TextBlock(const char* name, float width, Style style, bool lamps,
		rgb_color lampColor)
	:
	BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fWidth(ceilf(width)),
	fStyle(style),
	fLamps(lamps),
	fLampColor(lampColor)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


void
TextBlock::SetParagraphs(const std::vector<std::string>& paragraphs)
{
	fParagraphs = paragraphs;
	InvalidateLayout();
	Invalidate();
}


void
TextBlock::SetText(const char* text)
{
	SetParagraphs(std::vector<std::string>(1, text != NULL ? text : ""));
}


float
TextBlock::_Layout(bool draw)
{
	BFont font;
	GetFont(&font);
	font_height fh;
	font.GetHeight(&fh);
	float lineHeight = ceilf(fh.ascent + fh.descent + fh.leading + Px(3));
	float indent = fLamps ? Px(18) : 0;
	float width = (draw ? Bounds().Width() : fWidth) - indent;
	float y = ceilf(fh.ascent);
	bool first = true;
	for (const std::string& paragraph : fParagraphs) {
		if (!first)
			y += fLamps ? Px(8) : roundf(lineHeight / 2);
		first = false;
		if (draw && fLamps)
			DrawLamp(this, BPoint(Px(5), y - fh.ascent / 2 + 1), Px(4), fLampColor, true);
		std::string line;
		size_t start = 0;
		while (start <= paragraph.size()) {
			size_t end = paragraph.find_first_of(" \n", start);
			if (end == std::string::npos)
				end = paragraph.size();
			std::string word = paragraph.substr(start, end - start);
			std::string candidate = line.empty() ? word : line + " " + word;
			if (!line.empty() && font.StringWidth(candidate.c_str()) > width) {
				if (draw)
					DrawStyledString(this, line.c_str(), BPoint(indent, y), fStyle);
				y += lineHeight;
				line = word;
			} else
				line = candidate;
			if (end < paragraph.size() && paragraph[end] == '\n') {
				if (draw)
					DrawStyledString(this, line.c_str(), BPoint(indent, y), fStyle);
				y += lineHeight;
				line.clear();
			}
			start = end + 1;
		}
		if (draw)
			DrawStyledString(this, line.c_str(), BPoint(indent, y), fStyle);
		y += lineHeight;
	}
	return ceilf(y - lineHeight + fh.descent + Px(4));
}


void
TextBlock::Draw(BRect updateRect)
{
	DrawBackground(this, updateRect);
	PushState();
	AlphaMode(this);
	_Layout(true);
	PopState();
}


BSize
TextBlock::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(), BSize(fWidth, _Layout(false)));
}


BSize
TextBlock::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(), BSize(B_SIZE_UNLIMITED, _Layout(false)));
}


BSize
TextBlock::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(), MinSize());
}

}	// namespace Skin
