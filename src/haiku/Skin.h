// The trading console look: a navy enamel console with steel and brass
// trim, glass and LCD displays, lit keys, LED bars, seven-segment readouts
// and a dial. Everything is drawn in code and scales with the plain font
// (12 pt is 1x).
//
// Surfaces (the console, modules, steel bands, glass, LCDs) are views that
// other views sit on. A view drawn over a surface paints the surface
// under it first with DrawBackground(), so it looks transparent: labels,
// keys and readouts do this.
#ifndef SKIN_H
#define SKIN_H

#include <Button.h>
#include <CheckBox.h>
#include <StringView.h>
#include <View.h>

#include <string>
#include <vector>

class BCardLayout;
class BGroupLayout;
class BShape;

namespace Skin {

// 1 at a 12 pt plain font
float		Scale();
// n pixels at 1x, scaled
inline float	Px(float n) { return n * Scale(); }

// The palette
extern const rgb_color kAmber;		// prices, active keys, Track
extern const rgb_color kGreen;		// credits, Buy, visited systems
extern const rgb_color kCyan;		// offers, range, shields
extern const rgb_color kRed;		// losses, debt, Attack, Dump
extern const rgb_color kMagenta;	// wormholes
extern const rgb_color kWhite;		// plain values on glass
extern const rgb_color kDim;		// "not sold", empty cells (on glass)
extern const rgb_color kText;		// body text on enamel
extern const rgb_color kSoftText;	// secondary text on enamel
extern const rgb_color kEngraved;	// labels engraved in enamel
extern const rgb_color kEtched;		// labels etched in steel
extern const rgb_color kLcdInk;
extern const rgb_color kHeading;	// column headings on glass

// What a text or a key looks like
enum Style {
	kStyleText,			// plain text on enamel
	kStyleSoft,			// secondary text on enamel
	kStyleEngraved,		// bold label engraved in enamel
	kStyleEtched,		// bold label etched in steel
	kStyleLcd,			// dark ink on an LCD
	kStyleHeading,		// table heading on glass
	kStyleDim,			// dim text on glass
	kStyleWhite,		// glowing values on glass
	kStyleAmber,
	kStyleGreen,
	kStyleCyan,
	kStyleRed,
	kStyleMagenta
};

rgb_color	StyleColor(Style style);
bool		StyleGlows(Style style);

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

// #pragma mark - Drawing primitives (all coordinates in the view's own)

void		DrawEnamel(BView* view, BRect rect);
void		DrawModule(BView* view, BRect rect, bool brassScrews = true);
void		DrawSteel(BView* view, BRect rect, float radius, bool screws = true);
void		DrawScrew(BView* view, BPoint center, float angle, bool brass = false);
void		DrawGlass(BView* view, BRect rect, float radius);
void		DrawScanlines(BView* view, BRect rect, uint8 alpha = 50);
void		DrawLcd(BView* view, BRect rect);
// A recessed black well, what LED bars and readouts sit in
void		DrawWell(BView* view, BRect rect);
// A rounded inset well a group of keys sits in (the selector tray)
void		DrawTray(BView* view, BRect rect);
// An inset sub-panel in a module (the Shipyard's Fuel, Hull…)
void		DrawInset(BView* view, BRect rect);
void		DrawLamp(BView* view, BPoint center, float radius, rgb_color color, bool on);
// n segments, lit ones in `color`
void		DrawLedBar(BView* view, BRect rect, int count, int lit, rgb_color color);
// Right-aligned digits (and '-', ' ') in `digits` cells, the unlit
// segments of every cell faintly visible
void		DrawSevenSegment(BView* view, BRect rect, const char* text, int digits,
				rgb_color color);
float		SevenSegmentWidth(float height, int digits);
// value 0…1 over a 240° arc with red, amber and green zones
void		DrawDial(BView* view, BRect rect, float value, const char* label,
				const char* readout);
void		DrawPlate(BView* view, BRect rect, const char* text);
// Text drawn with a soft glow (a few passes with alpha), then solid
void		DrawGlowString(BView* view, const char* text, BPoint where, rgb_color color,
				bool glow = true);
// Text in a style: glowing, engraved or plain
void		DrawStyledString(BView* view, const char* text, BPoint where, Style style);
// The state colour of a gauge: green, amber below 50%, red below 25%
rgb_color	GaugeColor(float fraction);

// #pragma mark - Surfaces


// A view others sit on. DrawSurface() draws it in its own coordinates into
// any view (itself, or a child that paints what is under it).
class Surface : public BView {
public:
						Surface(const char* name, uint32 flags = 0);

	virtual	void		Draw(BRect updateRect);
	virtual	void		FrameResized(float width, float height);
	virtual	void		DrawSurface(BView* view, BRect updateRect) = 0;
			// Redraws the surface and everything on it
			void		InvalidateSurface();
};

// Paints whatever surface `view` sits on, under updateRect, so the view
// looks transparent. Call it first in Draw(); a view that does should have
// B_TRANSPARENT_COLOR as its view colour.
void		DrawBackground(BView* view, BRect updateRect);

// Paints the surface `view` sits on into `into` (an off-screen view the
// size of `view`), so a view drawn off screen looks set into the console
void		DrawSurfaceBehind(BView* into, BView* view);


// A plain container that shows the surface under it: use it for groups of
// views on a surface, so the gaps between them don't show stale pixels
class ClearView : public BView {
public:
						ClearView(const char* name, BLayout* layout = NULL);

	virtual	void		Draw(BRect updateRect);
};


// The console: enamel all over
class ConsoleView : public Surface {
public:
						ConsoleView(const char* name);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
};

// A raised enamel module with four screws
class ModuleView : public Surface {
public:
						ModuleView(const char* name, bool brassScrews = true);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
private:
			bool		fBrass;
};

// A brushed-steel band with screws
class SteelView : public Surface {
public:
						SteelView(const char* name);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
};

// Dark glass with scanlines and a reflection
class GlassView : public Surface {
public:
						GlassView(const char* name);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
};

// Glass with a table on it: a line between rows, and a wash in `wash`
// (fading from `fromAlpha` to `toAlpha`) on highlighted rows. Rows are
// known by their first view.
class TableView : public GlassView {
public:
						TableView(const char* name, rgb_color wash, uint8 fromAlpha,
							uint8 toAlpha);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
			void		SetRow(int index, BView* first);
			void		SetHighlight(int index, bool highlight);
private:
			std::vector<BView*>	fRows;
			std::vector<bool>	fHighlighted;
			rgb_color	fWash;
			uint8		fFromAlpha;
			uint8		fToAlpha;
};

// A pale green backlit LCD
class LcdView : public Surface {
public:
						LcdView(const char* name);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
};

// An inset sub-panel, optionally with a title and a lamp
class InsetView : public Surface {
public:
						InsetView(const char* name, const char* title = NULL);
	virtual	void		DrawSurface(BView* view, BRect updateRect);
			void		SetLamp(bool on, rgb_color color);
			void		SetTitle(const char* title);
			// Room at the top for the title
			float		TitleHeight() const;
private:
			std::string	fTitle;
			bool		fLampOn;
			rgb_color	fLampColor;
};

// #pragma mark - Controls and readouts


// A BStringView drawn in a style over its surface
class Label : public BStringView {
public:
						Label(const char* name, const char* text, Style style = kStyleText,
							bool bold = false);

	virtual	void		Draw(BRect updateRect);
			void		SetStyle(Style style);
			Style		GetStyle() const { return fStyle; }
			void		SetBold(bool bold);
private:
			Style		fStyle;
};

// A lit key cap
enum KeyColor { kKeyPlain, kKeyGreen, kKeyAmber, kKeyRed, kKeyBlue, kKeyBrass };

class Key : public BButton {
public:
						Key(const char* label, BMessage* message, KeyColor color = kKeyPlain);

	virtual	void		Draw(BRect updateRect);
	virtual	void		SetFont(const BFont* font, uint32 mask = B_FONT_ALL);
	virtual	BSize		MaxSize();
			void		SetKeyColor(KeyColor color);
			KeyColor	GetKeyColor() const { return fColor; }
			// A small lamp left of the label, lit while `on`
			void		SetLamp(bool show, bool on = false);
private:
			KeyColor	fColor;
			bool		fShowLamp;
			bool		fLampOn;
};

// The big round Warp push button: lit orange when enabled
class WarpButton : public BButton {
public:
						WarpButton(const char* label, BMessage* message);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
};

// Selector keys over pages, in place of a BTabView: the active key is lit
// amber with an LED. Keys are buttons, so keyboard navigation works.
class SelectorView : public BView {
public:
						SelectorView(const char* name, bool small = false);

	virtual	void		AttachedToWindow();
	virtual	void		Draw(BRect updateRect);
	virtual	void		MessageReceived(BMessage* message);

			// The page goes into Pages(), a view the caller places
			void		AddTab(const char* label, BView* page);
			void		Select(int index);
			int			Selection() const { return fSelection; }
			BView*		PageAt(int index) const;
			int			CountTabs() const;
			// The pages, one at a time: put this view in your layout
			BView*		Pages() const { return fPages; }
			BCardLayout*	Cards() const { return fCards; }
			// Sent to the window when the selection changes ("tab": int32)
			void		SetSelectionMessage(uint32 what) { fWhat = what; }
private:
			BView*		fPages;
			BCardLayout*	fCards;
			int			fSelection;
			bool		fSmall;
			uint32		fWhat;
};

// A seven-segment readout in a well
class SevenSegmentView : public BView {
public:
						SevenSegmentView(const char* name, int digits, rgb_color color,
							float height = 24);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
			void		SetValue(long value);
			void		SetText(const char* text);
			void		SetColor(rgb_color color);
private:
			std::string	fText;
			int			fDigits;
			rgb_color	fColor;
			float		fHeight;
};

// n LED segments in a well
class LedBarView : public BView {
public:
						LedBarView(const char* name, int count, float width = 112,
							float height = 16);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
			// Lit segments; colour NULL: the gauge's state colour
			void		SetLevel(int count, int lit, const rgb_color* color = NULL);
private:
			int			fCount;
			int			fLit;
			rgb_color	fColor;
			bool		fGauge;
			float		fWidth;
			float		fHeight;
};

class DialView : public BView {
public:
						DialView(const char* name, const char* label, float size = 76);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
			void		SetValue(float value, const char* readout);
private:
			std::string	fLabel;
			std::string	fReadout;
			float		fValue;
			float		fSize;
};

// A hologram on a projector pad under a cyan beam, in glass with
// scanlines: subclasses draw what it shows in DrawContent()
class HologramView : public BView {
public:
						HologramView(const char* name);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		PreferredSize();
	virtual	void		DrawContent(BRect frame) = 0;
};

// An engraved brass name plate
class PlateView : public BView {
public:
						PlateView(const char* name);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
	virtual	void		FrameResized(float width, float height);
			void		SetText(const char* text);
private:
			// The font the name fits in at `width` (smaller for a long
			// name), and whether even the smallest needs it cut short
			bool		_Fit(float width, BFont* font);
			void		_UpdateToolTip();

			std::string	fText;
};

// A small lamp
class LampView : public BView {
public:
						LampView(const char* name, rgb_color color, float radius = 4.5);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
			void		SetOn(bool on);
			void		SetColor(rgb_color color);
private:
			rgb_color	fColor;
			float		fRadius;
			bool		fOn;
};


// A check box as a lit toggle: a lamp, lit green while on, and its label
class Toggle : public BCheckBox {
public:
						Toggle(const char* name, const char* label, BMessage* message);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();

private:
			// Where the lamp's centre and the label are
			void		_Geometry(BPoint* lamp, float* radius, BPoint* label);
};


// Word-wrapped paragraphs in a style, `width` wide and as tall as they
// need; optionally each with a lamp before it. A '\n' in a paragraph
// breaks the line.
class TextBlock : public BView {
public:
						TextBlock(const char* name, float width, Style style = kStyleText,
							bool lamps = false, rgb_color lampColor = kAmber);

	virtual	void		Draw(BRect updateRect);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();
			void		SetParagraphs(const std::vector<std::string>& paragraphs);
			void		SetText(const char* text);

private:
			// Lays the lines out, drawing them if `draw`; returns the height
			float		_Layout(bool draw);

			std::vector<std::string>	fParagraphs;
			float		fWidth;
			Style		fStyle;
			bool		fLamps;
			rgb_color	fLampColor;
};

}	// namespace Skin

#endif
