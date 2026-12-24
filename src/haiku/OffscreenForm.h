// Runs the original's drawing code for a screen that isn't the current one
// (the System tab while the game is on the Newspaper form, say): the code
// fills in this form and draws its text here, and the current screen's form
// and text are back as they were afterwards. Hold gCoreLock meanwhile.
#ifndef OFFSCREEN_FORM_H
#define OFFSCREEN_FORM_H

#include <string>
#include <vector>

#include "Game.h"

class OffscreenForm {
public:
								OffscreenForm(int formId);
								~OffscreenForm();

			FormPtr				Form() const { return fForm; }
			// The text a label was set to
			const char*			Label(int id) const;
			bool				IsVisible(int id) const;
			// The lines drawn so far, in drawing order
			std::vector<ScreenTextItem>	Text() const;

private:
			FormPtr				fForm;
			FormPtr				fPrevious;
			ScreenTextItem		fSavedText[MAX_SCREEN_TEXT];
			int					fSavedCount;
};

// The lines of `text` as paragraphs: a line that follows the one before it
// within `gap` Palm pixels goes on with it
std::vector<std::string> Paragraphs(const std::vector<ScreenTextItem>& text, int gap);

#endif
