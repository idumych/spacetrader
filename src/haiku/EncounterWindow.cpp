#include "EncounterWindow.h"

#include <GradientLinear.h>
#include <GradientRadial.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <MessageRunner.h>
#include <SpaceLayoutItem.h>

#include <math.h>

#include <algorithm>
#include <string>
#include <vector>

#include "EncounterView.h"
#include "Messages.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

// The Palm's nilEvent came about once a second during an automatic fight
static const bigtime_t kAutoRoundDelay = 900000;

// The teletype's phosphor
static const rgb_color kPhosphor = {0x8d, 0xff, 0xa6, 255};


// What happens, typed out in green phosphor on dark glass
class TeletypeView : public BView {
public:
	TeletypeView()
		:
		BView("text", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		BFont font(be_fixed_font);
		font.SetSize(be_plain_font->Size() * 1.04f);
		SetFont(&font);
	}

	void SetText(const char* text)
	{
		if (fText == text)
			return;
		fText = text;
		Invalidate();
	}

	virtual BSize MinSize()
	{
		// Three lines; a fourth and fifth squeeze in
		return BSize(Px(400), ceilf(_LineHeight() * 3 + Px(18)));
	}

	virtual BSize PreferredSize()
	{
		return BSize(Px(688), MinSize().height);
	}

	virtual void Draw(BRect updateRect)
	{
		DrawBackground(this, updateRect);
		BRect bounds = Bounds();
		float radius = Px(6);

		// Dark green glass set into the console
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		SetHighColor(255, 255, 255, 38);
		FillRoundRect(bounds, radius, radius);
		BRect glass = bounds;
		glass.bottom -= 1;
		SetHighColor(0, 0, 0);
		FillRoundRect(glass, radius, radius);
		BRect face = glass.InsetByCopy(1, 1);
		BGradientRadial fill(BPoint(face.left + face.Width() / 2, face.top + face.Height() * 0.4f),
			face.Width() * 0.55f);
		fill.AddColor(make_color(0x0b, 0x2a, 0x18), 0);
		fill.AddColor(make_color(0x04, 0x10, 0x0a), 217);
		fill.AddColor(make_color(0x04, 0x10, 0x0a), 255);
		FillRoundRect(face, radius - 1, radius - 1, fill);
		for (int i = 0; i < 5; i++) {
			SetHighColor(0, 0, 0, (uint8)(120 - i * 24));
			StrokeRoundRect(face.InsetByCopy(i, i), radius - 1, radius - 1);
		}

		// The text, wrapped, then a block cursor after it
		std::vector<std::string> lines = _Wrap(face.Width() - Px(28));
		font_height fh;
		GetFontHeight(&fh);
		float lineHeight = std::min(_LineHeight(),
			(face.Height() - Px(14)) / std::max<size_t>(1, lines.size()));
		float x = face.left + Px(14);
		float y = face.top + Px(9) + (lineHeight - fh.ascent - fh.descent) / 2 + fh.ascent;
		for (const std::string& line : lines) {
			DrawGlowString(this, line.c_str(), BPoint(x, y), kPhosphor);
			y += lineHeight;
		}
		y -= lineHeight;
		float cx = x + (lines.empty() ? 0 : StringWidth(lines.back().c_str())) + Px(3);
		BRect cursor(cx, y - fh.ascent + 1, cx + Px(8), y + fh.descent - 1);
		SetHighColor(70, 255, 120, 60);
		FillRect(cursor.InsetByCopy(-2, -2));
		SetHighColor(kPhosphor);
		FillRect(cursor);

		DrawScanlines(this, face, 28);
		// A faint reflection across the top
		BGradientLinear shine(face.LeftTop(), face.LeftBottom());
		shine.AddColor(make_color(255, 255, 255, 14), 0);
		shine.AddColor(make_color(255, 255, 255, 0), 120);
		shine.AddColor(make_color(255, 255, 255, 0), 255);
		FillRoundRect(face, radius - 1, radius - 1, shine);
	}

private:
	float _LineHeight()
	{
		font_height fh;
		GetFontHeight(&fh);
		return ceilf((fh.ascent + fh.descent) * 1.35f);
	}

	// The text's lines, broken between words to fit `width`
	std::vector<std::string> _Wrap(float width)
	{
		std::vector<std::string> lines;
		size_t start = 0;
		while (start <= fText.size()) {
			size_t end = fText.find('\n', start);
			if (end == std::string::npos)
				end = fText.size();
			std::string paragraph = fText.substr(start, end - start);
			std::string line;
			size_t pos = 0;
			while (pos < paragraph.size()) {
				size_t space = paragraph.find(' ', pos);
				if (space == std::string::npos)
					space = paragraph.size();
				std::string word = paragraph.substr(pos, space - pos);
				std::string candidate = line.empty() ? word : line + " " + word;
				if (!line.empty() && StringWidth(candidate.c_str()) > width) {
					lines.push_back(line);
					line = word;
				} else
					line = candidate;
				pos = space + 1;
			}
			lines.push_back(line);
			start = end + 1;
		}
		while (lines.size() > 1 && lines.back().empty())
			lines.pop_back();
		return lines;
	}

	std::string	fText;
};


// A ship's hull and shields as LED bars, in an enamel module
class ShipModule : public ModuleView {
public:
	ShipModule(bool commander)
		:
		ModuleView(commander ? "you" : "opponent"),
		fCommander(commander)
	{
		fLamp = new LampView("lamp", kAmber, 4);
		fLamp->SetOn(true);
		fTitle = new Label("title", commander ? "Your ship" : "", kStyleEngraved, true);
		fHullLabel = new Label("hull", "Hull", kStyleGreen, true);
		fHull = new LedBarView("hull bar", 20, 190, 12);
		fHullPercent = _Percent();
		fShieldsLabel = new Label("shields", "Shields", kStyleCyan, true);
		fShields = new LedBarView("shields bar", 20, 190, 12);
		fNoShields = new Label("none", "none", kStyleDim, true);
		fShieldsPercent = _Percent();

		BFont small(be_bold_font);
		small.SetSize(be_bold_font->Size() * 0.96f);
		fTitle->SetFont(&small);
		fHullLabel->SetFont(&small);
		fShieldsLabel->SetFont(&small);

		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.SetInsets(Px(18), Px(8), Px(22), Px(10))
			.AddGroup(B_HORIZONTAL, Px(3))
				.SetInsets(0, 0, 0, Px(3))
				.Add(fLamp)
				.Add(fTitle)
				.AddGlue()
			.End()
			.AddGrid(Px(8), Px(2))
				.Add(fHullLabel, 0, 0)
				.Add(fHull, 1, 0)
				.Add(fHullPercent, 2, 0)
				.Add(fShieldsLabel, 0, 1)
				.AddGroup(B_HORIZONTAL, 0, 1, 1)
					.Add(fShields)
					.Add(fNoShields)
				.End()
				.Add(fShieldsPercent, 2, 1)
				.SetColumnWeight(1, 1)
			.End();
		fNoShields->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
		// As tall as the bar it stands in for, so both modules line up
		fNoShields->SetExplicitMinSize(BSize(B_SIZE_UNSET, fShields->PreferredSize().height));
		fNoShields->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
		fNoShields->Hide();
	}

	virtual BSize PreferredSize()
	{
		BSize size = ModuleView::PreferredSize();
		size.width = std::max(size.width, Px(336));
		return size;
	}

	void Update()
	{
		SHIP* ship = fCommander ? &Ship : &Opponent;
		if (!fCommander) {
			std::string title = _OpponentName();
			if (title != fTitle->Text())
				fTitle->SetText(title.c_str());
			fLamp->SetColor(_OpponentLamp());
		}

		long full = fCommander ? GetHullStrength() : Shiptype[ship->Type].HullStrength;
		float hull = full > 0 ? std::max(0.0f, std::min(1.0f, (float)ship->Hull / full)) : 0;
		fHull->SetLevel(20, (int)ceilf(hull * 20 - 0.001f));
		fHullPercent->SetText(_PercentText(hull).c_str());
		fHullPercent->SetStyle(hull < 0.25f ? kStyleRed : hull < 0.5f ? kStyleAmber
			: kStyleGreen);

		long shieldsFull = TotalShields(ship);
		bool hasShields = shieldsFull > 0 && ship->Hull > 0;
		if (hasShields) {
			float shields = (float)TotalShieldStrength(ship) / shieldsFull;
			fShields->SetLevel(20, (int)ceilf(shields * 20 - 0.001f), &kCyan);
			fShieldsPercent->SetText(_PercentText(shields).c_str());
		} else
			fShieldsPercent->SetText("");
		fShieldsLabel->SetStyle(hasShields ? kStyleCyan : kStyleDim);
		if (hasShields == fShields->IsHidden()) {
			if (hasShields) {
				fNoShields->Hide();
				fShields->Show();
			} else {
				fShields->Hide();
				fNoShields->Show();
			}
		}
	}

private:
	Label* _Percent()
	{
		Label* label = new Label("percent", "", kStyleGreen, true);
		label->SetAlignment(B_ALIGN_RIGHT);
		label->SetExplicitMinSize(BSize(label->StringWidth("100%") + Px(4), B_SIZE_UNSET));
		return label;
	}

	static std::string _PercentText(float fraction)
	{
		return std::to_string((int)roundf(fraction * 100)) + "%";
	}

	// As the encounter text names it: "Police firefly", "Captain Ahab"
	static std::string _OpponentName()
	{
		std::string kind;
		if (ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER)
			kind = "Police";
		else if (ENCOUNTERPIRATE(EncounterType))
			kind = Opponent.Type == MANTISTYPE ? "Alien" : "Pirate";
		else if (ENCOUNTERTRADER(EncounterType))
			kind = "Trader";
		else if (EncounterType == MARIECELESTEENCOUNTER)
			return "Drifting ship";
		else if (EncounterType == CAPTAINAHABENCOUNTER)
			return "Captain Ahab";
		else if (EncounterType == CAPTAINCONRADENCOUNTER)
			return "Captain Conrad";
		else if (EncounterType == CAPTAINHUIEENCOUNTER)
			return "Captain Huie";
		else if (EncounterType == BOTTLEOLDENCOUNTER || EncounterType == BOTTLEGOODENCOUNTER)
			return "Floating bottle";
		else if (!ENCOUNTERMONSTER(EncounterType))
			kind = "Stolen";
		std::string name = Shiptype[Opponent.Type].Name;
		if (kind.empty())
			return name;
		name[0] = tolower(name[0]);
		return kind + " " + name;
	}

	static rgb_color _OpponentLamp()
	{
		if (ENCOUNTERPOLICE(EncounterType) || EncounterType == POSTMARIEPOLICEENCOUNTER)
			return make_color(0x4f, 0x8c, 0xff);
		if (ENCOUNTERPIRATE(EncounterType))
			return kRed;
		if (ENCOUNTERTRADER(EncounterType))
			return kGreen;
		return kMagenta;
	}

	bool		fCommander;
	LampView*	fLamp;
	Label*		fTitle;
	Label*		fHullLabel;
	LedBarView*	fHull;
	Label*		fHullPercent;
	Label*		fShieldsLabel;
	LedBarView*	fShields;
	Label*		fNoShields;
	Label*		fShieldsPercent;
};


// Fighting keys red, getting away amber, giving in green, money brass
static KeyColor
ButtonColor(int id)
{
	switch (id) {
		case EncounterAttackButton:		return kKeyRed;
		case EncounterFleeButton:		return kKeyAmber;
		case EncounterSubmitButton:
		case EncounterSurrenderButton:
		case EncounterYieldButton:		return kKeyGreen;
		case EncounterBribeButton:		return kKeyBrass;
		case EncounterTradeButton:
		case EncounterBoardButton:
		case EncounterPlunderButton:	return kKeyBlue;
		default:						return kKeyPlain;
	}
}


EncounterWindow::EncounterWindow(BWindow* parent)
	:
	BWindow(BRect(0, 0, 560, 440), "Encounter", B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS),
	fAutoRound(NULL),
	fActing(false)
{
	fScene = new EncounterView();
	fText = new TeletypeView();
	fYou = new ShipModule(true);
	fOpponent = new ShipModule(false);

	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);
	BLayoutBuilder::Group<>(console, B_VERTICAL, Px(10))
		.SetInsets(Px(10), Px(10), Px(10), Px(14))
		.Add(fScene)
		.AddGroup(B_HORIZONTAL, Px(16))
			.Add(fYou)
			.Add(fOpponent)
		.End()
		.Add(fText)
		.AddGroup(B_HORIZONTAL, Px(12))
			.SetInsets(0, Px(2), Px(4), 0)
			.GetLayout(&fButtons)
			// Room for the keys before there are any, so the window opens
			// at its full size; and empty, the row would keep the window
			// from growing wider
			.Add(BSpaceLayoutItem::CreateVerticalStrut(ceilf(Px(28))))
			.AddGlue()
		.End();

	BSize size = GetLayout()->PreferredSize();
	ResizeTo(size.width, size.height);
	if (parent != NULL) {
		BRect frame = parent->Frame();
		MoveTo(frame.left + (frame.Width() - Bounds().Width()) / 2, frame.top + 60);
	}
}


EncounterWindow::~EncounterWindow()
{
	delete fAutoRound;
}


bool
EncounterWindow::QuitRequested()
{
	// The window has no close button, so this is the app quitting: the game
	// saves the encounter and shows it again next time
	return true;
}


void
EncounterWindow::StartEncounter()
{
	{
		CoreLocker lock(gCoreLock);
		ClearScreenText();
		DrawEncounterForm();
	}
	UpdateFromGame();
}


void
EncounterWindow::UpdateGauges()
{
	fYou->Update();
	fOpponent->Update();
}


void
EncounterWindow::UpdateFromGame()
{
	UpdateGauges();
	// Mid-round (an alert is about to show) the text isn't written yet
	if (fActing) {
		fScene->Invalidate();
		return;
	}
	_ShowText();
	_ShowButtons();
	fScene->Invalidate();
}


void
EncounterWindow::_ShowText()
{
	// The lines the original drew, joined where a sentence goes on
	// Top to bottom: the original doesn't always draw in that order
	std::vector<ScreenTextItem> items(gScreenText, gScreenText + gScreenTextCount);
	std::stable_sort(items.begin(), items.end(),
		[](const ScreenTextItem& a, const ScreenTextItem& b) { return a.y < b.y; });
	std::string text;
	int lastY = -100;
	for (const ScreenTextItem& item : items) {
		if (!text.empty())
			text += item.y - lastY <= 14 && text.back() != '.' && text.back() != '!'
				&& text.back() != '"' ? " " : "\n";
		text += item.text;
		lastY = item.y;
	}
	fText->SetText(text.c_str());
}


void
EncounterWindow::_ShowButtons()
{
	// The strut and the glue stay
	while (BLayoutItem* item = fButtons->RemoveItem((int32)2)) {
		delete item->View();
		delete item;
	}
	FormPtr form = ScreenForm();
	if (form == NULL || form->resource->id != EncounterForm)
		return;
	BButton* first = NULL;
	for (int i = 0; i < form->resource->objectCount; i++) {
		const FormObject& o = form->resource->objects[i];
		if (o.kind != kObjButton || form->hidden[i] || o.id >= EncounterTribble0Button)
			continue;
		BMessage* message = new BMessage(kMsgEncounterButton);
		message->AddInt32("id", o.id);
		// The Palm had no room to spell it out
		const char* label = o.id == EncounterInterruptButton ? "Interrupt" : o.text;
		Key* button = new Key(label, message, ButtonColor(o.id));
		// As wide as the bold label (BButton measured it before Key made
		// it bold), and no narrower than the mockup's keys
		button->SetExplicitSize(BSize(std::max(Px(96),
			ceilf(be_bold_font->StringWidth(label) + Px(24))), ceilf(Px(28))));
		fButtons->AddView(button);
		if (first == NULL)
			first = button;
	}
	if (first != NULL)
		first->MakeFocus(true);
}


void
EncounterWindow::_Act(int buttonId)
{
	delete fAutoRound;
	fAutoRound = NULL;

	int generation;
	bool automatic;
	{
		CoreLocker lock(gCoreLock);
		generation = gFormGeneration;
		ClearScreenText();
		fActing = true;
		EncounterAction(buttonId);
		fActing = false;
		automatic = AutoAttack || AutoFlee;
		if (gFormGeneration == generation)
			EncounterButtons();
	}
	// When the encounter ended, the main window gets the next screen
	if (gFormGeneration != generation)
		return;
	UpdateFromGame();
	if (automatic) {
		BMessage round(kMsgAutoRound);
		fAutoRound = new BMessageRunner(BMessenger(this), &round, kAutoRoundDelay, 1);
	}
}


void
EncounterWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgEncounterButton:
			_Act(message->GetInt32("id", 0));
			break;
		case kMsgAutoRound:
			_Act(0);
			break;
		case kMsgStartEncounter:
			StartEncounter();
			break;
		case kMsgEndEncounter:
			delete fAutoRound;
			fAutoRound = NULL;
			if (!IsHidden())
				Hide();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}
