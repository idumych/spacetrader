#include "OffscreenForm.h"

#include <string.h>


OffscreenForm::OffscreenForm(int formId)
	:
	fForm(FrmInitForm(formId)),
	fSavedCount(gScreenTextCount)
{
	memcpy(fSavedText, gScreenText, sizeof(fSavedText));
	fPrevious = SwapScreenForm(fForm);
	ClearScreenText();
}


OffscreenForm::~OffscreenForm()
{
	SwapScreenForm(fPrevious);
	FrmDeleteForm(fForm);
	memcpy(gScreenText, fSavedText, sizeof(fSavedText));
	gScreenTextCount = fSavedCount;
}


const char*
OffscreenForm::Label(int id) const
{
	int index = FrmGetObjectIndex(fForm, id);
	if (index >= fForm->resource->objectCount)
		return "";
	return FormObjectText(fForm, index);
}


bool
OffscreenForm::IsVisible(int id) const
{
	int index = FrmGetObjectIndex(fForm, id);
	return index < fForm->resource->objectCount && !fForm->hidden[index];
}


std::vector<ScreenTextItem>
OffscreenForm::Text() const
{
	return std::vector<ScreenTextItem>(gScreenText, gScreenText + gScreenTextCount);
}


std::vector<std::string>
Paragraphs(const std::vector<ScreenTextItem>& text, int gap)
{
	std::vector<std::string> paragraphs;
	int lastY = -1000;
	for (const ScreenTextItem& item : text) {
		std::string line = item.text;
		// Some lines were padded with spaces to cover what was there before
		while (!line.empty() && line.back() == ' ')
			line.pop_back();
		if (!paragraphs.empty() && item.y - lastY <= gap)
			paragraphs.back() += " " + line;
		else
			paragraphs.push_back(line);
		lastY = item.y;
	}
	return paragraphs;
}
