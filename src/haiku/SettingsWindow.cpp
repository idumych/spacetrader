// Settings: the original's Options and Options 2 dialogs in one window.
// They are the game's own options, kept with the saved game, so the window
// shows the current game's whenever it comes to the front, and a change
// applies at once.
#include <Box.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include <stdlib.h>

#include <algorithm>
#include <string>
#include <vector>

#include "Hooks.h"
#include "Screens.h"
#include "Game.h"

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
			BCheckBox*	_Option(const char* label, Boolean* value);
			void		_Load();

			struct Option {
				Boolean* value;
				BCheckBox* box;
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
	fLeaveEmpty = new BTextControl("leave empty", "Cargo bays to leave empty:", "",
		new BMessage(kMsgLeaveEmpty));
	fLeaveEmpty->SetModificationMessage(new BMessage(kMsgLeaveEmpty));
	for (uint32 c = 0; c < 256; c++) {
		if (c < '0' || c > '9')
			fLeaveEmpty->TextView()->DisallowChar(c);
	}
	fLeaveEmpty->TextView()->SetMaxBytes(2);
	fLeaveEmpty->TextView()->SetExplicitMaxSize(
		BSize(be_plain_font->StringWidth("0") * 5, B_SIZE_UNSET));

	BBox* encounters = new BBox("encounters");
	encounters->SetLabel("Always ignore when it is safe");
	BBox* arrival = new BBox("arrival");
	arrival->SetLabel("On arrival");
	BBox* other = new BBox("other");
	other->SetLabel("Trading and fighting");
	BBox* game = new BBox("game");
	game->SetLabel("Other");

	BLayoutBuilder::Group<>(encounters, B_VERTICAL, 0)
		.SetInsets(B_USE_ITEM_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS, B_USE_ITEM_INSETS)
		.AddGroup(B_HORIZONTAL)
			.Add(_Option("Police", &AlwaysIgnorePolice))
			.Add(_Option("Pirates", &AlwaysIgnorePirates))
			.Add(_Option("Traders", &AlwaysIgnoreTraders))
			.AddGlue()
		.End()
		.Add(_Option("Traders offering deals in orbit", &AlwaysIgnoreTradeInOrbit));

	BLayoutBuilder::Group<>(arrival, B_VERTICAL, 0)
		.SetInsets(B_USE_ITEM_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS, B_USE_ITEM_INSETS)
		.Add(_Option("Get a full tank", &AutoFuel))
		.Add(_Option("Get the hull fully repaired", &AutoRepair))
		.Add(_Option("Stop tracking a system once there", &TrackAutoOff));

	BLayoutBuilder::Group<>(other, B_VERTICAL, 0)
		.SetInsets(B_USE_ITEM_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS, B_USE_ITEM_INSETS)
		.Add(_Option("Reserve money for warp costs", &ReserveMoney))
		.Add(_Option("Continuous attack and flight", &Continuous))
		.Add(_Option("Always pay for the newspaper", &NewsAutoPay))
		.AddGroup(B_HORIZONTAL)
			.SetInsets(0, B_USE_HALF_ITEM_SPACING, 0, 0)
			.Add(fLeaveEmpty->CreateLabelLayoutItem())
			.Add(fLeaveEmpty->CreateTextViewLayoutItem())
			.AddGlue()
		.End();

	BLayoutBuilder::Group<>(game, B_VERTICAL, 0)
		.SetInsets(B_USE_ITEM_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS, B_USE_ITEM_INSETS)
		.Add(_Option("Remind about loans", &RemindLoans))
		.Add(_Option("Say which game is loaded at startup", &IdentifyStartup));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(encounters)
		.Add(arrival)
		.Add(other)
		.Add(game);

	_Load();
	ResizeToPreferred();
	CenterOnScreen();
}


BCheckBox*
SettingsWindow::_Option(const char* label, Boolean* value)
{
	BMessage* message = new BMessage(kMsgOption);
	message->AddInt32("index", fOptions.size());
	BCheckBox* box = new BCheckBox(label, label, message);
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
