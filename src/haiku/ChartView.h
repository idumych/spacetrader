// The galactic chart with your range, and the panel under it that tells
// about the system you picked and warps there
#ifndef CHART_VIEW_H
#define CHART_VIEW_H

#include <View.h>

class BButton;
class BStringView;

class ChartView : public BView {
public:
						ChartView();

	virtual	void		Draw(BRect updateRect);
	virtual	void		MouseDown(BPoint where);
	virtual	void		MouseMoved(BPoint where, uint32 transit, const BMessage* drag);
	virtual	BSize		MinSize();
	virtual	BSize		PreferredSize();

private:
			BPoint		_Place(int system) const;
			int			_SystemAt(BPoint where) const;

			int			fHover;
};

class TargetView : public BView {
public:
						TargetView();

	virtual	void		AttachedToWindow();
			void		UpdateFromGame();

private:
			BStringView*	fName;
			BStringView*	fDescription;
			BStringView*	fDistance;
			BStringView*	fActivity;
			BStringView*	fCosts;
			BButton*	fWarp;
			BButton*	fTrack;
};

#endif
