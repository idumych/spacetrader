#include <Application.h>
#include <File.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <Screen.h>

#include "Hooks.h"
#include "MainWindow.h"
#include "Settings.h"
#include "Game.h"

static const char* kSignature = "application/x-vnd.idumych-SpaceTrader";


static BPath
FrontEndSettingsPath()
{
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	path.Append("Space Trader");
	create_directory(path.Path(), 0755);
	path.Append("Window");
	return path;
}


BRect
LoadWindowFrame(BRect fallback)
{
	BFile file(FrontEndSettingsPath().Path(), B_READ_ONLY);
	BMessage settings;
	BRect frame;
	if (settings.Unflatten(&file) != B_OK || settings.FindRect("frame", &frame) != B_OK)
		return fallback;
	// Keep it on the screen, which may have shrunk since
	BRect screen = BScreen().Frame();
	if (!screen.Intersects(frame))
		return fallback;
	return frame;
}


void
SaveWindowFrame(BRect frame)
{
	BMessage settings;
	settings.AddRect("frame", frame);
	BFile file(FrontEndSettingsPath().Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	settings.Flatten(&file);
}


class App : public BApplication {
public:
	App()
		:
		BApplication(kSignature)
	{
	}

	virtual void ReadyToRun()
	{
		// The first time, the window opens at its minimum size (it grows to
		// it), which fits a 1024x768 screen
		BRect frame = LoadWindowFrame(BRect(8, 32, 808, 632));
		MainWindow* window = new MainWindow(frame);
		gMainWindow = BMessenger(window);
		gMainWindowPointer = window;
		window->Show();
		// Load the game saved on quit; it says which screen to show
		CoreLocker lock(gCoreLock);
		// A different galaxy and different luck every time, as on the Palm
		SysRandom((Int32)(system_time() ^ real_time_clock_usecs()) | 1);
		GameStart();
	}
};


int
main()
{
	App app;
	app.Run();
	return 0;
}
