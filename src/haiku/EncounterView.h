// The encounter scene: your ship and the opponent over a star field, with
// hull and shield gauges, battle animation and police lights
#ifndef ENCOUNTER_VIEW_H
#define ENCOUNTER_VIEW_H

#include <View.h>

#include <vector>

class BMessageRunner;

class EncounterView : public BView {
public:
						EncounterView();
	virtual				~EncounterView();

	virtual	void		AttachedToWindow();
	virtual	void		DetachedFromWindow();
	virtual	void		Draw(BRect updateRect);
	virtual	void		MessageReceived(BMessage* message);
	virtual	void		MouseDown(BPoint where);
	virtual	BSize		MinSize();

	// Animates one shot at once, in the calling window thread (ui_shot)
			void		PlayShot(bool commanderFires, int outcome, long shieldDamage,
							long hullDamage);

private:
	struct Spark {
		BPoint			position;
		BPoint			velocity;
	};

			BRect		_ShipFrame(bool commander) const;
			void		_DrawShip(bool commander);
			void		_DrawGauges(bool commander);
			void		_DrawPoliceLights();
			void		_DrawEffects();
			void		_Frame(bigtime_t duration);

			BMessageRunner*	fPulse;
			int			fLightPhase;
			std::vector<BPoint>	fStars;

	// The shot being animated
			bool		fShooting;
			bool		fCommanderFires;
			int			fOutcome;
			float		fProgress;		// 0..1 along the beam, then the impact
			float		fImpact;		// 0..1 of the impact flash
			std::vector<Spark>	fSparks;
			BPoint		fShake;
};

#endif
