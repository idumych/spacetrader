// Test aid: writes a "Current game" with a strong ship, money, cargo,
// tribbles and a special event at the start system, for trying screens
// that are hard to reach by playing. Copy the file into
// ~/config/settings/Space Trader/ while the app is not running.
//
// usage: make-save OUTDIR [special-event-id] [seed] [plunder]
// "plunder" starts at the Plunder screen with a surrendered pirate and a
// nearly full hold. Build: make obj/test/make-save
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
	CURSYSTEM.Special = argc > 2 ? atoi(argv[2]) : LOTTERYWINNER;
	CurForm = SystemInformationForm;
	if (argc > 4 && strcmp(argv[4], "plunder") == 0) {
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
