// Settings: the original's Options and Options 2 dialogs in one window.
// They are the game's own options, kept with the saved game, so the window
// shows the current game's whenever it comes to the front, and a change
// applies at once.
#include <LayoutBuilder.h>
#include <TextControl.h>
#include <Window.h>

#include <stdlib.h>

#include <algorithm>
#include <string>
#include <vector>

#include "Hooks.h"
#include "Screens.h"
#include "Skin.h"
#include "Game.h"

using namespace Skin;

namespace {

const uint32 kMsgOption = 'optn';		// "index": into fOptions
const uint32 kMsgLeaveEmpty = 'lvem';
const uint32 kMsgActivate = 'actv';

class SettingsWindow : public BWindow {
public:
						SettingsWindow();

	virtual	void		MessageReceived(BMessage* message);
	virtual	void		WindowActivated(bool active);

private:
			Toggle*		_Option(const char* label, Boolean* value);
			void		_Load();

			struct Option {
				Boolean* value;
				Toggle* box;
			};
			std::vector<Option>	fOptions;
			BTextControl*	fLeaveEmpty;
};

// The window, while it's open
BMessenger sWindow;


SettingsWindow::SettingsWindow()
	:
	BWindow(BRect(0, 0, 100, 100), "Settings", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE)
{
	fLeaveEmpty = new BTextControl("leave empty", NULL, "", new BMessage(kMsgLeaveEmpty));
	fLeaveEmpty->SetModificationMessage(new BMessage(kMsgLeaveEmpty));
	for (uint32 c = 0; c < 256; c++) {
		if (c < '0' || c > '9')
			fLeaveEmpty->TextView()->DisallowChar(c);
	}
	fLeaveEmpty->TextView()->SetMaxBytes(2);
	fLeaveEmpty->SetExplicitMaxSize(
		BSize(be_plain_font->StringWidth("0") * 5 + Px(12), B_SIZE_UNSET));
	// The field's frame is drawn over the inset's enamel
	fLeaveEmpty->SetViewColor(make_color(0x16, 0x20, 0x36));
	fLeaveEmpty->SetLowColor(fLeaveEmpty->ViewColor());
	Label* leaveEmpty = new Label("label", "Cargo bays to leave empty:", kStyleText);

	InsetView* encounters = new InsetView("encounters", "Always ignore when it is safe");
	InsetView* arrival = new InsetView("arrival", "On arrival");
	InsetView* other = new InsetView("other", "Trading and fighting");
	InsetView* game = new InsetView("game", "Other");
	InsetView* insets[] = { encounters, arrival, other, game };
	for (InsetView* inset : insets)
		inset->SetLamp(true, kGreen);
	const float spacing = Px(2);

	BLayoutBuilder::Group<>(encounters, B_VERTICAL, spacing)
		.SetInsets(Px(14), encounters->TitleHeight(), Px(14), Px(10))
		.AddGroup(B_HORIZONTAL, Px(16))
			.Add(_Option("Police", &AlwaysIgnorePolice))
			.Add(_Option("Pirates", &AlwaysIgnorePirates))
			.Add(_Option("Traders", &AlwaysIgnoreTraders))
			.AddGlue()
		.End()
		.Add(_Option("Traders offering deals in orbit", &AlwaysIgnoreTradeInOrbit));

	BLayoutBuilder::Group<>(arrival, B_VERTICAL, spacing)
		.SetInsets(Px(14), arrival->TitleHeight(), Px(14), Px(10))
		.Add(_Option("Get a full tank", &AutoFuel))
		.Add(_Option("Get the hull fully repaired", &AutoRepair))
		.Add(_Option("Stop tracking a system once there", &TrackAutoOff));

	BLayoutBuilder::Group<>(other, B_VERTICAL, spacing)
		.SetInsets(Px(14), other->TitleHeight(), Px(14), Px(10))
		.Add(_Option("Reserve money for warp costs", &ReserveMoney))
		.Add(_Option("Continuous attack and flight", &Continuous))
		.Add(_Option("Always pay for the newspaper", &NewsAutoPay))
		.AddGroup(B_HORIZONTAL, Px(8))
			.SetInsets(Px(4), Px(4), 0, 0)
			.Add(leaveEmpty)
			.Add(fLeaveEmpty)
			.AddGlue()
		.End();

	BLayoutBuilder::Group<>(game, B_VERTICAL, spacing)
		.SetInsets(Px(14), game->TitleHeight(), Px(14), Px(10))
		.Add(_Option("Remind about loans", &RemindLoans))
		.Add(_Option("Say which game is loaded at startup", &IdentifyStartup));

	ModuleView* module = new ModuleView("module");
	BLayoutBuilder::Group<>(module, B_VERTICAL, Px(10))
		.SetInsets(Px(18), Px(18), Px(18), Px(18))
		.Add(encounters)
		.Add(arrival)
		.Add(other)
		.Add(game);
	ConsoleView* console = new ConsoleView("console");
	BLayoutBuilder::Group<>(console, B_VERTICAL, 0)
		.SetInsets(Px(10))
		.Add(module);
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(console);

	_Load();
	ResizeToPreferred();
	CenterOnScreen();
}


Toggle*
SettingsWindow::_Option(const char* label, Boolean* value)
{
	BMessage* message = new BMessage(kMsgOption);
	message->AddInt32("index", fOptions.size());
	Toggle* box = new Toggle(label, label, message);
	fOptions.push_back(Option{value, box});
	return box;
}


void
SettingsWindow::_Load()
{
	CoreLocker lock(gCoreLock);
	for (const Option& option : fOptions)
		option.box->SetValue(*option.value ? B_CONTROL_ON : B_CONTROL_OFF);
	// Only touch the field when the game's value changed, so typing isn't
	// interrupted
	std::string leaveEmpty = std::to_string(std::min(99, LeaveEmpty));
	if (atoi(fLeaveEmpty->Text()) != std::min(99, LeaveEmpty) || fLeaveEmpty->Text()[0] == '\0')
		fLeaveEmpty->SetText(leaveEmpty.c_str());
}


void
SettingsWindow::WindowActivated(bool active)
{
	// Another game may have been started or switched to meanwhile
	if (active)
		_Load();
	BWindow::WindowActivated(active);
}


void
SettingsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgOption:
		{
			int32 index = message->GetInt32("index", -1);
			if (index < 0 || index >= (int32)fOptions.size())
				break;
			CoreLocker lock(gCoreLock);
			*fOptions[index].value = fOptions[index].box->Value() == B_CONTROL_ON;
			break;
		}
		case kMsgLeaveEmpty:
		{
			// An empty field leaves no bays empty, as in the original
			CoreLocker lock(gCoreLock);
			LeaveEmpty = atoi(fLeaveEmpty->Text());
			break;
		}
		case kMsgActivate:
			Activate();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}

}	// namespace


void
ShowSettings(BWindow* parent)
{
	{
		// As the original did when opening its options
		CoreLocker lock(gCoreLock);
		AutoAttack = false;
		AutoFlee = false;
	}
	if (sWindow.SendMessage(kMsgActivate) != B_OK) {
		SettingsWindow* window = new SettingsWindow();
		sWindow = BMessenger(window);
		window->Show();
	}
}
