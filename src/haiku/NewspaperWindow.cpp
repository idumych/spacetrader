// The newspaper: the original's NewspaperForm, as a window over the main
// window: a news display on the console, the masthead glowing over the
// headlines
#include <LayoutBuilder.h>
#include <Window.h>

#include <math.h>

#include <algorithm>
#include <string>
#include <vector>

#include "Hooks.h"
#include "Screens.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

const uint32 kMsgDone = 'done';

struct Newspaper {
	std::string masthead;
	std::vector<std::string> headlines;
};


// The original's DrawNewspaperForm. Its headlines were cut off where the
// Palm screen ended; a window has room for all of them.
Newspaper
WriteNewspaper()
{
	Newspaper paper;
	char text[64];
	std::string system = SolarSystemName[CURSYSTEM.NameIndex];
	std::string commander = NameCommander;
	auto headline = [&paper](const std::string& s) { paper.headlines.push_back(s); };

	SysStringByIndex(AnarchyMastheadsStringList + CURSYSTEM.Politics * 100,
		WarpSystem % MAXMASTHEADS, text, 50);
	if (text[0] == '*')
		paper.masthead = "The " + system + (text + 1);
	else if (text[0] == '+')
		paper.masthead = system + (text + 1);
	else
		paper.masthead = text;

	RandSeed(WarpSystem, Days);

	// Special events get to go first, crowding out other news
	if (isNewsEvent(CAPTAINHUIEATTACKED))
		headline("Famed Captain Huie Attacked by Brigand!");
	if (isNewsEvent(EXPERIMENTPERFORMED))
		headline("Travelers Report Timespace Damage, Warp Problems!");
	if (isNewsEvent(CAPTAINHUIEDESTROYED))
		headline("Citizens Mourn Destruction of Captain Huie's Ship!");
	if (isNewsEvent(CAPTAINAHABATTACKED))
		headline("Thug Assaults Captain Ahab!");
	if (isNewsEvent(CAPTAINAHABDESTROYED))
		headline("Destruction of Captain Ahab's Ship Causes Anger!");
	if (isNewsEvent(CAPTAINCONRADATTACKED))
		headline("Captain Conrad Comes Under Attack By Criminal!");
	if (isNewsEvent(CAPTAINCONRADDESTROYED))
		headline("Captain Conrad's Ship Destroyed by Villain!");
	if (isNewsEvent(MONSTERKILLED))
		headline("Hero Slays Space Monster! Parade, Honors Planned for Today.");
	if (isNewsEvent(WILDARRESTED))
		headline("Notorious Criminal Jonathan Wild Arrested!");
	if (CURSYSTEM.Special == MONSTERKILLED && MonsterStatus == 1)
		headline("Space Monster Threatens Homeworld!");
	if (CURSYSTEM.Special == SCARABDESTROYED && ScarabStatus == 1)
		headline("Wormhole Travelers Harassed by Unusual Ship!");
	if (isNewsEvent(EXPERIMENTSTOPPED))
		headline("Scientists Cancel High-profile Test! Committee to Investigate Design.");
	if (isNewsEvent(EXPERIMENTNOTSTOPPED))
		headline("Huge Explosion Reported at Research Facility.");
	if (isNewsEvent(DRAGONFLY))
		headline("Experimental Craft Stolen! Critics Demand Security Review.");
	if (isNewsEvent(SCARAB))
		headline("Security Scandal: Test Craft Confirmed Stolen.");
	if (isNewsEvent(FLYBARATAS))
		headline("Investigators Report Strange Craft.");
	if (isNewsEvent(FLYMELINA))
		headline("Rumors Continue: Melina Orbitted by Odd Starcraft.");
	if (isNewsEvent(FLYREGULAS))
		headline("Strange Ship Observed in Regulas Orbit.");
	if (CURSYSTEM.Special == DRAGONFLYDESTROYED && DragonflyStatus == 4
		&& !isNewsEvent(DRAGONFLYDESTROYED))
		headline("Unidentified Ship: A Threat to Zalkon?");
	if (isNewsEvent(DRAGONFLYDESTROYED))
		headline("Spectacular Display as Stolen Ship Destroyed in Fierce Space Battle.");
	if (isNewsEvent(SCARABDESTROYED))
		headline("Wormhole Traffic Delayed as Stolen Craft Destroyed.");
	if (isNewsEvent(MEDICINEDELIVERY))
		headline("Disease Antidotes Arrive! Health Officials Optimistic.");
	if (isNewsEvent(JAPORIDISEASE))
		headline("Editorial: We Must Help Japori!");
	if (isNewsEvent(ARTIFACTDELIVERY))
		headline("Scientist Adds Alien Artifact to Museum Collection.");
	if (isNewsEvent(JAREKGETSOUT))
		headline("Ambassador Jarek Returns from Crisis.");
	if (isNewsEvent(WILDGETSOUT))
		headline("Rumors Suggest Known Criminal J. Wild May Come to Kravat!");
	if (isNewsEvent(GEMULONRESCUED))
		headline("Invasion Imminent! Plans in Place to Repel Hostile Invaders.");
	if (CURSYSTEM.Special == GEMULONRESCUED && !isNewsEvent(GEMULONRESCUED))
		headline("Alien Invasion Devastates Planet!");
	if (isNewsEvent(ALIENINVASION))
		headline("Editorial: Who Will Warn Gemulon?");
	if (isNewsEvent(ARRIVALVIASINGULARITY))
		headline("Travelers Claim Sighting of Ship Materializing in Orbit!");

	// Local system status information
	switch (CURSYSTEM.Status) {
		case WAR:
			headline("War News: Offensives Continue!");
			break;
		case PLAGUE:
			headline("Plague Spreads! Outlook Grim.");
			break;
		case DROUGHT:
			headline("No Rain in Sight!");
			break;
		case BOREDOM:
			headline("Editors: Won't Someone Entertain Us?");
			break;
		case COLD:
			headline("Cold Snap Continues!");
			break;
		case CROPFAILURE:
			headline("Serious Crop Failure! Must We Ration?");
			break;
		case LACKOFWORKERS:
			headline("Jobless Rate at All-Time Low!");
			break;
	}

	// Character-specific news
	if (PoliceRecordScore <= VILLAINSCORE) {
		switch (GetRandom2(4)) {
			case 0:
				headline("Police Warning: " + commander + " Will Dock At " + system + "!");
				break;
			case 1:
				headline("Notorious Criminal " + commander + " Sighted in " + system + "!");
				break;
			case 2:
				headline("Locals Rally to Deny Spaceport Access to " + commander + "!");
				break;
			case 3:
				headline("Terror Strikes Locals on Arrival of " + commander + "!");
				break;
		}
	}
	if (PoliceRecordScore == HEROSCORE) {
		switch (GetRandom2(3)) {
			case 0:
				headline("Locals Welcome Visiting Hero " + commander + "!");
				break;
			case 1:
				headline("Famed Hero " + commander + " to Visit System!");
				break;
			case 2:
				headline("Large Turnout At Spaceport to Welcome " + commander + "!");
				break;
		}
	}
	if (isNewsEvent(CAUGHTLITTERING))
		headline("Police Trace Orbiting Space Litter to " + commander + ".");

	// And now, finally, useful news (if any): the chance of a story is
	// higher on high-tech systems and at the easier levels of play
	bool realNews = false;
	for (int i = 0; i < MAXSOLARSYSTEM; i++) {
		if (i == COMMANDER.CurSystem || SolarSystem[i].Status <= 0
			|| (RealDistance(CURSYSTEM, SolarSystem[i]) > Shiptype[Ship.Type].FuelTanks
				&& !WormholeExists(COMMANDER.CurSystem, i)))
			continue;
		std::string name = SolarSystemName[i];
		// Stories that always get shown: moon, tribble buyer
		if (SolarSystem[i].Special == MOONFORSALE)
			headline("Seller in " + name + " System has Utopian Moon available.");
		if (SolarSystem[i].Special == BUYTRIBBLE)
			headline("Collector in " + name + " System seeks to purchase Tribbles.");

		if (GetRandom2(100) <= STORYPROBABILITY * CURSYSTEM.TechLevel + 10 * (5 - Difficulty)) {
			static const char* kIntros[] = { "Reports of", "News of", "New Rumors of",
				"Sources say", "Notice:", "Evidence Suggests" };
			static const char* kStories[] = { "", "Strife and War", "Plague Outbreaks",
				"Severe Drought", "Terrible Boredom", "Cold Weather", "Crop Failures",
				"Labor Shortages" };
			std::string story = kIntros[GetRandom2(6)];
			story += " ";
			if (SolarSystem[i].Status < (int)(sizeof(kStories) / sizeof(kStories[0])))
				story += kStories[(int)SolarSystem[i].Status];
			headline(story + " in the " + name + " System.");
			realNews = true;
		}
	}

	// If there's no useful news, at least one from the canned news
	if (!realNews) {
		bool shown[MAXSTORIES] = {};
		for (int i = 0; i <= GetRandom2(MAXSTORIES); i++) {
			int j = GetRandom2(MAXSTORIES);
			if (!shown[j]) {
				SysStringByIndex(AnarchyHeadlinesStringList + CURSYSTEM.Politics * 100, j,
					text, 63);
				headline(text);
				shown[j] = true;
			}
		}
	}
	return paper;
}


// A glowing amber rule, the width of the screen
class LampRule : public BView {
public:
	LampRule()
		:
		BView("rule", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(Px(40), ceilf(Px(6))));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, ceilf(Px(6))));
	}

	virtual void Draw(BRect updateRect)
	{
		DrawBackground(this, updateRect);
		BRect bounds = Bounds();
		float y = roundf(bounds.top + bounds.Height() / 2);
		PushState();
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		for (int pass = 3; pass >= 1; pass--) {
			SetHighColor(WithAlpha(kAmber, 0.12f));
			FillRect(BRect(bounds.left, y - pass, bounds.right, y + pass));
		}
		SetHighColor(kAmber);
		StrokeLine(BPoint(bounds.left, y), BPoint(bounds.right, y));
		PopState();
	}
};


class NewspaperWindow : public BWindow, public OverWindow {
public:
						NewspaperWindow(BWindow* parent, const Newspaper& paper);

	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			void		_Done();
};


NewspaperWindow::NewspaperWindow(BWindow* parent, const Newspaper& paper)
	:
	BWindow(BRect(0, 0, 100, 100), paper.masthead.c_str(), B_TITLED_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE)
{
	Label* masthead = new Label("masthead", paper.masthead.c_str(), kStyleAmber, true);
	BFont big(be_bold_font);
	big.SetSize(be_plain_font->Size() * 22 / 12);
	masthead->SetFont(&big);
	masthead->SetAlignment(B_ALIGN_CENTER);
	masthead->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	Label* heading = new Label("heading", "Headlines", kStyleHeading, true);

	float width = std::max(be_plain_font->StringWidth("m") * 36, big.StringWidth(
		paper.masthead.c_str()) + Px(20));
	TextBlock* headlines = new TextBlock("headlines", width, kStyleWhite, true, kCyan);
	BFont bold(be_bold_font);
	headlines->SetFont(&bold);
	headlines->SetParagraphs(paper.headlines);

	// A rule under the masthead
	BView* rule = new LampRule();

	GlassView* screen = new GlassView("screen");
	BLayoutBuilder::Group<>(screen, B_VERTICAL, Px(8))
		.SetInsets(Px(20), Px(16), Px(20), Px(20))
		.Add(masthead)
		.Add(rule)
		.Add(heading)
		.Add(headlines)
		.AddGlue();

	Key* done = new Key("Done", new BMessage(kMsgDone), kKeyGreen);
	done->SetExplicitMinSize(BSize(std::max(ceilf(Px(96)), done->PreferredSize().width),
		ceilf(Px(28))));
	ModuleView* module = new ModuleView("module");
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(12))
		.SetInsets(Px(18), Px(18), Px(18), Px(16))
		.Add(screen)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(done)
		.End();
	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);
	SetDefaultButton(done);

	ResizeToPreferred();
	if (parent != NULL)
		CenterIn(parent->Frame());
	else
		CenterOnScreen();
}


void
NewspaperWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgDone) {
		_Done();
		Quit();
		return;
	}
	BWindow::MessageReceived(message);
}


bool
NewspaperWindow::QuitRequested()
{
	// Escape or the close button put the paper down, like Done; when the
	// app quits, the game keeps the paper as its screen
	if (find_thread(NULL) == Thread())
		_Done();
	return true;
}


// The original's NewspaperFormHandleEvent: back to the system
void
NewspaperWindow::_Done()
{
	CoreLocker lock(gCoreLock);
	CurForm = SystemInformationForm;
	FrmGotoForm(CurForm);
}

}	// namespace


void
ShowNewspaper(BWindow* parent)
{
	Newspaper paper;
	{
		CoreLocker lock(gCoreLock);
		paper = WriteNewspaper();
	}
	(new NewspaperWindow(parent, paper))->Show();
}
