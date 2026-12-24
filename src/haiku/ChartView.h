// The galactic chart, a CRT in a steel bezel, with your range; and the
// module under it that tells about the system you picked and warps there
#ifndef CHART_VIEW_H
#define CHART_VIEW_H

#include "Skin.h"

class ChartView : public BView {
public:
						ChartView();

	virtual	void		Draw(BRect updateRect);
	virtual	void		MouseDown(BPoint where);
	virtual	void		MouseMoved(BPoint where, uint32 transit, const BMessage* drag);
	virtual	BSize		MinSize();
	virtual	BSize		MaxSize();
	virtual	BSize		PreferredSize();

private:
			BRect		_Screen() const;
			float		_Scale() const;
			BPoint		_Place(int system) const;
			int			_SystemAt(BPoint where) const;
			void		_DrawChart(BRect screen);
			void		_DrawName(int system, BRect screen, rgb_color color, bool beside,
							bool below = false);

			int			fHover;
};

class TargetView : public Skin::ModuleView {
public:
						TargetView();

	virtual	void		AttachedToWindow();
			void		UpdateFromGame();

private:
			Skin::Label*	fName;
			Skin::Label*	fDescription;
			Skin::Label*	fDistance;
			Skin::Label*	fActivity;
			Skin::Label*	fCosts;
			Skin::Label*	fRange;
			Skin::Label*	fPick;
			Skin::WarpButton*	fWarp;
			Skin::Key*	fTrack;
			Skin::LampView*	fTrackLamp;
};

#endif
