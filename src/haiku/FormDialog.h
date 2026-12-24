// A Palm dialog form (FrmInitForm … FrmDoDialog) as a native modal window,
// laid out from the form's resources: label lines that follow each other
// become one paragraph, rows with several objects become a grid, and the
// buttons go at the bottom right.
#ifndef FORM_DIALOG_H
#define FORM_DIALOG_H

#include <Window.h>

#include "Game.h"

class FormDialog : public BWindow {
public:
						FormDialog(FormPtr form);
	virtual				~FormDialog();

	// Shows the dialog and returns the ID of the button pressed, letting the
	// calling window redraw meanwhile
			int			Go();

	virtual	void		MessageReceived(BMessage* message);
	virtual	bool		QuitRequested();

private:
			void		_Build();
			void		_Finish(int buttonId);

			FormPtr		fForm;
			sem_id		fDone;
			int			fResult;
			int			fCancelButton;
			BView*		fViews[MAX_FORM_OBJECTS];
};

// Waits for the semaphore, keeping the calling window drawn (as BAlert::Go)
void WaitKeepingWindowDrawn(sem_id sem);

#endif
