#include "FormDialog.h"

#include <Button.h>
#include <CheckBox.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <Screen.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>

#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "Hooks.h"
#include "Game.h"

static const uint32 kMsgButton = 'fbtn';

BString
SentenceCase(const char* label)
{
	static const char* const kNames[] = { "Ahab", "Conrad", "Huie", "Marie", "Celeste",
		"Morgan's", "Wild", "OK", "I", "I'm" };
	std::string text = label != NULL ? label : "";
	bool first = true;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] < 'A' || text[i] > 'Z' || (i > 0 && text[i - 1] != ' '))
			continue;
		size_t end = text.find_first_of(" ,.!?", i);
		std::string word = text.substr(i, end == std::string::npos ? std::string::npos : end - i);
		bool keep = first || (word.size() > 1 && word[1] >= 'A' && word[1] <= 'Z');
		for (const char* name : kNames)
			keep |= word == name;
		if (!keep)
			text[i] = text[i] - 'A' + 'a';
		first = false;
	}
	return BString(text.c_str());
}


// Dialogs whose Go() loop is running, oldest first. Only the thread running
// the game code opens dialogs, so this needs no lock.
static std::vector<BWindow*> sOpenDialogs;


OpenDialog::OpenDialog(BWindow* dialog)
	:
	fDialog(dialog)
{
	sOpenDialogs.push_back(dialog);
}


OpenDialog::~OpenDialog()
{
	sOpenDialogs.erase(std::find(sOpenDialogs.begin(), sOpenDialogs.end(), fDialog));
}


void
StayAboveCaller(BWindow* dialog)
{
	BWindow* caller = dynamic_cast<BWindow*>(BLooper::LooperForThread(find_thread(NULL)));
	if (caller == NULL || caller == dialog || !dialog->Lock())
		return;
	// An alert or dialog opened from inside another dialog's loop (the
	// jettison dialog's warnings) must stay above that dialog too. The
	// app_server never puts a window in the subset of one with the same
	// feel, so it stays modal to the whole app instead
	bool nested = std::find_if(sOpenDialogs.begin(), sOpenDialogs.end(),
		[dialog](BWindow* open) { return open != dialog; }) != sOpenDialogs.end();
	if (nested)
		dialog->SetFeel(B_MODAL_APP_WINDOW_FEEL);
	else {
		dialog->SetFeel(B_MODAL_SUBSET_WINDOW_FEEL);
		dialog->AddToSubset(caller);
		if (gMainWindowPointer != NULL && gMainWindowPointer != caller)
			dialog->AddToSubset(gMainWindowPointer);
	}
	dialog->Unlock();
}


void
WaitKeepingWindowDrawn(sem_id sem)
{
	BWindow* caller = dynamic_cast<BWindow*>(BLooper::LooperForThread(find_thread(NULL)));
	while (acquire_sem_etc(sem, 1, B_RELATIVE_TIMEOUT, 50000) == B_TIMED_OUT) {
		if (caller != NULL)
			caller->UpdateIfNeeded();
	}
}


FormDialog::FormDialog(FormPtr form)
	:
	BWindow(BRect(0, 0, 100, 100), "", B_TITLED_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fForm(form),
	fDone(create_sem(0, "form dialog")),
	fResult(0),
	fCancelButton(form->resource->defaultButton)
{
	memset(fViews, 0, sizeof(fViews));
	SetTitle(SentenceCase(form->title != NULL ? form->title : form->resource->title));
	_Build();
}


FormDialog::~FormDialog()
{
	delete_sem(fDone);
}


struct Row {
	int y;
	std::vector<int> objects;	// indexes, in x order
};


void
FormDialog::_Build()
{
	const FormResource* res = fForm->resource;

	// Rows of visible objects, top to bottom; buttons go in their own row
	std::vector<int> order, buttons;
	for (int i = 0; i < res->objectCount; i++) {
		if (fForm->hidden[i] || res->objects[i].kind == kObjList)
			continue;
		if (res->objects[i].kind == kObjButton)
			buttons.push_back(i);
		else if (res->objects[i].kind != kObjLabel || FormObjectText(fForm, i)[0] != '\0')
			order.push_back(i);
	}
	std::sort(order.begin(), order.end(), [res](int a, int b) {
		const FormObject& oa = res->objects[a];
		const FormObject& ob = res->objects[b];
		return oa.y != ob.y ? oa.y < ob.y : oa.x < ob.x;
	});
	std::vector<Row> rows;
	for (int i : order) {
		const FormObject& o = res->objects[i];
		if (rows.empty() || o.y - rows.back().y > 4)
			rows.push_back(Row{o.y, {}});
		rows.back().objects.push_back(i);
	}

	// Columns: the distinct left edges in rows with more than one object
	std::vector<int> columns;
	for (const Row& row : rows) {
		if (row.objects.size() < 2)
			continue;
		for (int i : row.objects) {
			int x = res->objects[i].x;
			bool found = false;
			for (int c : columns)
				found |= abs(c - x) <= 6;
			if (!found)
				columns.push_back(x);
		}
	}
	std::sort(columns.begin(), columns.end());
	int columnCount = std::max<int>(1, columns.size());
	auto columnOf = [&](int x) {
		int best = 0;
		for (int c = 0; c < (int)columns.size(); c++)
			if (abs(columns[c] - x) < abs(columns[best] - x))
				best = c;
		return best;
	};

	BGridLayout* grid;
	BGroupLayout* buttonRow;
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_HALF_ITEM_SPACING)
			.GetLayout(&grid)
		.End()
		.AddGroup(B_HORIZONTAL)
			.GetLayout(&buttonRow)
			.AddGlue()
		.End();

	float paragraphWidth = be_plain_font->StringWidth("m") * 34;
	int gridRow = 0;
	for (size_t r = 0; r < rows.size(); r++) {
		const Row& row = rows[r];
		const FormObject& first = res->objects[row.objects[0]];
		if (row.objects.size() == 1 && first.kind == kObjLabel) {
			// Label lines that follow each other closely are one paragraph
			std::string text = FormObjectText(fForm, row.objects[0]);
			int y = row.y;
			while (r + 1 < rows.size() && rows[r + 1].objects.size() == 1
				&& res->objects[rows[r + 1].objects[0]].kind == kObjLabel
				&& rows[r + 1].y - y <= 14) {
				r++;
				y = rows[r].y;
				text += " ";
				text += FormObjectText(fForm, rows[r].objects[0]);
			}
			BTextView* paragraph = new BTextView("paragraph");
			paragraph->SetText(text.c_str());
			paragraph->MakeEditable(false);
			paragraph->MakeSelectable(false);
			paragraph->SetWordWrap(true);
			paragraph->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
			paragraph->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
			paragraph->SetHighUIColor(B_PANEL_TEXT_COLOR);
			paragraph->SetExplicitMinSize(BSize(paragraphWidth, B_SIZE_UNSET));
			grid->AddView(paragraph, 0, gridRow++, columnCount, 1);
			continue;
		}
		for (size_t k = 0; k < row.objects.size(); k++) {
			int i = row.objects[k];
			const FormObject& o = res->objects[i];
			int column = row.objects.size() == 1 ? 0 : columnOf(o.x);
			int span = 1;
			if (k + 1 == row.objects.size())
				span = columnCount - column;
			BView* view = NULL;
			switch (o.kind) {
				case kObjLabel:
				case kObjPopTrigger:
				{
					BStringView* label = new BStringView("label", FormObjectText(fForm, i));
					label->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_CENTER));
					view = label;
					break;
				}
				case kObjCheckbox:
				{
					BCheckBox* box = new BCheckBox("check",
						SentenceCase(FormObjectText(fForm, i)), NULL);
					box->SetValue(fForm->value[i] ? B_CONTROL_ON : B_CONTROL_OFF);
					view = box;
					break;
				}
				case kObjField:
				{
					BTextControl* field = new BTextControl("field", NULL,
						FormObjectText(fForm, i), NULL);
					// The game's fields are amounts, apart from names
					if (o.maxChars <= 8) {
						for (uint32 c = 0; c < 256; c++)
							if (c < '0' || c > '9')
								field->TextView()->DisallowChar(c);
					}
					field->TextView()->SetMaxBytes(o.maxChars);
					float width = be_plain_font->StringWidth("0") * (std::max(o.maxChars, 4) + 2);
					field->TextView()->SetExplicitMinSize(BSize(width, B_SIZE_UNSET));
					view = field;
					break;
				}
			}
			if (view != NULL) {
				fViews[i] = view;
				grid->AddView(view, column, gridRow, span, 1);
				// Only an attached view can take the focus
				if (o.kind == kObjField && fForm->focus == o.id)
					view->MakeFocus(true);
			}
		}
		gridRow++;
	}

	// Buttons right-aligned, the first one of the Palm form at the right
	for (auto it = buttons.rbegin(); it != buttons.rend(); ++it) {
		int i = *it;
		BMessage* message = new BMessage(kMsgButton);
		message->AddInt32("id", res->objects[i].id);
		BButton* button = new BButton("button", SentenceCase(FormObjectText(fForm, i)), message);
		buttonRow->AddView(button);
		if (it == buttons.rend() - 1)
			SetDefaultButton(button);
	}
	if (buttons.size() == 1)
		fCancelButton = res->objects[buttons[0]].id;

	// Wide enough for the whole title in the tab (the empty high score list
	// is narrower than its name)
	buttonRow->SetExplicitMinSize(BSize(be_bold_font->StringWidth(Title()) + 50,
		B_SIZE_UNSET));
}


void
FormDialog::MessageReceived(BMessage* message)
{
	if (message->what == kMsgButton)
		_Finish(message->GetInt32("id", 0));
	else
		BWindow::MessageReceived(message);
}


bool
FormDialog::QuitRequested()
{
	// Closing the window or Escape: the form's default button, Palm's choice
	// for a dialog that is dismissed
	if (fResult == 0) {
		_Finish(fCancelButton);
		return false;
	}
	return true;
}


void
FormDialog::_Finish(int buttonId)
{
	const FormResource* res = fForm->resource;
	for (int i = 0; i < res->objectCount; i++) {
		if (BTextControl* field = dynamic_cast<BTextControl*>(fViews[i]))
			FormSetObjectText(fForm, i, field->Text());
		else if (BCheckBox* box = dynamic_cast<BCheckBox*>(fViews[i]))
			fForm->value[i] = box->Value() == B_CONTROL_ON;
	}
	fResult = buttonId;
	release_sem(fDone);
}


int
FormDialog::Go()
{
	CenterOnScreen();
	StayAboveCaller(this);
	Show();
	{
		OpenDialog open(this);
		WaitKeepingWindowDrawn(fDone);
	}
	int result = fResult;
	Lock();
	Quit();
	return result;
}
