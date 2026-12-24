// What the game code needs from the front end. The Palm original did all
// of this through forms; here the game calls these and the front end
// (src/haiku) implements them. Dialog hooks are synchronous: they return
// once the player has answered.
#ifndef UI_HOOKS_H
#define UI_HOOKS_H

#include "palm/PalmOS.h"

#ifdef __cplusplus
extern "C" {
#endif

// An alert from Resources.c, with ^1..^3 replaced by s1..s3 (any may be
// NULL). Returns the index of the button pressed.
int ui_alert(int alertId, const char* s1, const char* s2, const char* s3);
// FrmGotoForm: show the screen for a Palm form ID (MerchantRsc.h)
void ui_goto_form(int formId);
// FrmHelp: show a help text from Resources.c
void ui_help(int stringId);

// Saved games and high scores, as whole files in the settings folder
Boolean ui_read_file(const char* name, void* data, long size);
Boolean ui_write_file(const char* name, const void* data, long size);
void ui_delete_file(const char* name);

// One shot in a battle round, for the encounter animation
enum { kShotMissed = 0, kShotHitShields = 1, kShotHitHull = 2 };
void ui_shot(Boolean commanderFires, int outcome, long shieldDamage, long hullDamage);

#ifdef __cplusplus
}
#endif

#endif
