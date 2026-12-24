// The front end's own settings (the game keeps its options in the saved game)
#ifndef SETTINGS_H
#define SETTINGS_H

#include <Rect.h>

// The main window's frame from last time, or `fallback`
BRect LoadWindowFrame(BRect fallback);
void SaveWindowFrame(BRect frame);

#endif
