// The encounter scene: your ship and the opponent seen through the riveted
// canopy, over a nebula and a planet, with battle animation, explosions and
// police lights
#ifndef ENCOUNTER_VIEW_H
#define ENCOUNTER_VIEW_H

#include <View.h>

#include <vector>

class BBitmap;
class BMessageRunner;

class EncounterView : public BView {
public:
						EncounterView();
	virtual				~EncounterView();

	virtual	void		AttachedToWindow();
	virtual	void		DetachedFromWindow();
	virtual	void		Draw(BRect updateRect);
	virtual	void		FrameResized(float width, float height);
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		MouseDown(BPoint where);
	virtual	BSize		MinSize();
	virtual	BSize		PreferredSize();

	// Animates one shot at once, in the calling window thread (ui_shot)
			void		PlayShot(bool commanderFires, int outcome, long shieldDamage,
							long hullDamage);

private:
	struct Spark {
		BPoint			position;
		BPoint			velocity;
	};

			float		_Scale() const;
			BRect		_Glass() const;
			BRect		_ShipFrame(bool commander) const;
			BPoint		_TribblePoint(int x, int y) const;
			void		_BuildBackground();
			void		_DrawScene(BView* view);
			void		_DrawShip(BView* view, bool commander);
			void		_DrawHull(BView* view, bool commander, bool withShields);
			void		_DrawWreck(BView* view, bool commander, float t);
			void		_DrawPoliceLights(BView* view);
			void		_DrawEffects(BView* view);
			void		_DrawGlassOverlay(BView* view);
			void		_Frame(bigtime_t duration);

			BMessageRunner*	fPulse;
			int			fLightPhase;
			BBitmap*	fBackground;	// console, canopy frame and space
			BBitmap*	fOffscreen;		// each frame is drawn here first
			BView*		fOffscreenView;

	// The shot being animated
			bool		fShooting;
			bool		fCommanderFires;
			int			fOutcome;
			float		fProgress;		// 0..1 along the beam, then the impact
			float		fImpact;		// 0..1 of the impact flash
			std::vector<Spark>	fSparks;
			BPoint		fShake;

	// The ship hit by the shot blowing up
			bool		fIntact;		// still drawn whole: the bolt is on its way
			float		fExplosion;		// 0..1 while it explodes, then 1
};

#endif
