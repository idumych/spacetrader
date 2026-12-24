// Test aid: writes a "Current game" with a strong ship, money, cargo,
// tribbles and a special event at the start system, for trying screens
// that are hard to reach by playing. Copy the file into
// ~/config/settings/Space Trader/ while the app is not running.
//
// usage: make-save OUTDIR [special-event-id] [seed] [MODE]
// MODE "plunder" starts at the Plunder screen with a surrendered pirate and
// a nearly full hold; "shipyard" docks at a hi-tech system with a
// mercenary for hire; "destroyed" starts in an encounter with a pirate
// that destroys our Flea at its first shot; "utopia" docks at Utopia with
// the moon bought, so its special event ends the game; "police" starts at
// a police inspection; "pirate" in a fight with a pirate Gnat that one hit
// destroys.
// Build: make obj/test/make-save
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "external.h"
#include "PalmForm.h"
#include "UiHooks.h"
static const char* sDir;
int ui_alert(int a, const char* s1, const char* s2, const char* s3) { return 0; }
void ui_goto_form(int f) {}
void ui_help(int s) {}
int ui_do_dialog(FormPtr f) { return 0; }
void ui_shot(Boolean c, int o, long s, long h) {}
void ui_delete_file(const char* n) {}
Boolean ui_read_file(const char* n, void* d, long s) { return false; }
Boolean ui_write_file(const char* n, const void* d, long s)
{
	char path[512]; snprintf(path, sizeof path, "%s/%s", sDir, n);
	FILE* f = fopen(path, "wb"); if (!f) return false;
	fwrite(d, 1, s, f); fclose(f); return true;
}
int main(int argc, char** argv)
{
	int i;
	sDir = argv[1];
	SysRandom(argc > 3 ? atoi(argv[3]) : 4242);
	GameStart();
	StartNewGame();
	strcpy(NameCommander, "Shelby");
	COMMANDER.Pilot = 8; COMMANDER.Fighter = 8; COMMANDER.Trader = 2; COMMANDER.Engineer = 2;
	Difficulty = NORMAL;
	DeterminePrices(COMMANDER.CurSystem);
	CreateShip(9);	/* Wasp */
	Ship.Weapon[0] = MILITARYLASERWEAPON; Ship.Weapon[1] = MILITARYLASERWEAPON;
	Ship.Weapon[2] = BEAMLASERWEAPON;
	Ship.Shield[0] = REFLECTIVESHIELD; Ship.ShieldStrength[0] = RSHIELDPOWER;
	Ship.Shield[1] = ENERGYSHIELD; Ship.ShieldStrength[1] = ESHIELDPOWER;
	Ship.Hull = Shiptype[9].HullStrength * 3 / 4;
	Ship.Fuel = GetFuelTanks();
	Ship.Tribbles = 3000;
	Ship.Cargo[FURS] = 10; BuyingPrice[FURS] = 2500;
	Ship.Cargo[GAMES] = 8; BuyingPrice[GAMES] = 1800;
	Credits = 85000;
	const char* mode = argc > 4 ? argv[4] : "";
	if (strcmp(mode, "shipyard") == 0) {
		for (i = 0; i < MAXSOLARSYSTEM; i++) {
			COMMANDER.CurSystem = i;
			if (SolarSystem[i].TechLevel >= MAXTECHLEVEL - 1 && GetForHire() >= 0)
				break;
		}
	} else if (strcmp(mode, "utopia") == 0) {
		COMMANDER.CurSystem = UTOPIASYSTEM;
		MoonBought = true;
	}
	DeterminePrices(COMMANDER.CurSystem);
	if (strcmp(mode, "utopia") != 0)
		CURSYSTEM.Special = argc > 2 ? atoi(argv[2]) : LOTTERYWINNER;
	CurForm = SystemInformationForm;
	if (strcmp(mode, "destroyed") == 0) {
		/* a pirate Wasp attacks our bare Flea, hull 1 */
		Opponent = Ship;
		Opponent.Type = 9;
		CreateShip(0);
		Ship.Hull = 1;
		Ship.Tribbles = 0;
		COMMANDER.Pilot = 1;	/* fleeing rarely works */
		EscapePod = false;
		WarpSystem = COMMANDER.CurSystem;
		Clicks = 10;
		EncounterType = PIRATEATTACK;
		CurForm = EncounterForm;
	}
	if (strcmp(mode, "police") == 0 || strcmp(mode, "pirate") == 0) {
		int police = strcmp(mode, "police") == 0;
		Opponent = Ship;
		Opponent.Type = police ? 2 : 1;	/* Firefly, Gnat */
		Opponent.Hull = police ? Shiptype[2].HullStrength : 1;
		for (i = 0; i < MAXSHIELD; i++) {
			Opponent.Shield[i] = -1;
			Opponent.ShieldStrength[i] = 0;
		}
		Ship.Tribbles = 0;
		WarpSystem = COMMANDER.CurSystem;
		Clicks = 3;
		EncounterType = police ? POLICEINSPECTION : PIRATEATTACK;
		CurForm = EncounterForm;
	}
	if (strcmp(mode, "plunder") == 0) {
		/* a surrendered pirate Beetle with cargo; our hold nearly full */
		Opponent = Ship;
		Opponent.Type = 5;
		for (i = 0; i < MAXTRADEITEM; i++)
			Opponent.Cargo[i] = (i % 3 == 0) ? 6 : 0;
		Opponent.Hull = 10;
		Ship.Cargo[ORE] = 15;
		EncounterType = PIRATESURRENDER;
		CurForm = PlunderForm;
	}
	SaveGame(0);
	printf("saved: %s\n", SolarSystemName[CURSYSTEM.NameIndex]);
	return 0;
}
