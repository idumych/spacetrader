// Plays random games of Space Trader against the core with no front end:
// it answers alerts and dialogs at random, trades, warps to systems in
// range and picks a random button in every encounter, checking the
// game's invariants after each step.
//
// usage: bot [games] [steps per game] [seed]
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "external.h"
#include "PalmForm.h"
#include "UiHooks.h"

static int sForm;
static long sAlerts, sDialogs, sShots[3], sEncounters, sWarps, sDockedSteps;

// Saved files live in memory, so save and load are exercised too
static struct { char name[32]; char* data; long size; } sFiles[8];

static int Random(int n)
{
	return rand() % n;
}

int ui_alert(int alertId, const char* s1, const char* s2, const char* s3)
{
	const AlertResource* alert = FindAlert(alertId);
	if (alert == NULL) {
		fprintf(stderr, "unknown alert %d\n", alertId);
		abort();
	}
	sAlerts++;
	return Random(alert->buttonCount);
}

void ui_goto_form(int formId)
{
	if (FindForm(formId) == NULL) {
		fprintf(stderr, "unknown form %d\n", formId);
		abort();
	}
	sForm = formId;
}

void ui_help(int stringId)
{
}

int ui_do_dialog(FormPtr form)
{
	int i, buttons[MAX_FORM_OBJECTS], count = 0;
	char amount[8];
	sDialogs++;
	for (i = 0; i < form->resource->objectCount; i++) {
		const FormObject* object = &form->resource->objects[i];
		if (form->hidden[i])
			continue;
		if (object->kind == kObjButton)
			buttons[count++] = object->id;
		else if (object->kind == kObjField) {
			sprintf(amount, "%d", Random(20));
			FormSetObjectText(form, i, amount);
		}
	}
	return count > 0 ? buttons[Random(count)] : 0;
}

Boolean ui_read_file(const char* name, void* data, long size)
{
	int i;
	for (i = 0; i < 8; i++)
		if (sFiles[i].data != NULL && strcmp(sFiles[i].name, name) == 0) {
			assert(sFiles[i].size == size);
			memcpy(data, sFiles[i].data, size);
			return true;
		}
	return false;
}

Boolean ui_write_file(const char* name, const void* data, long size)
{
	int i;
	for (i = 0; i < 8; i++)
		if (sFiles[i].data == NULL || strcmp(sFiles[i].name, name) == 0) {
			free(sFiles[i].data);
			strcpy(sFiles[i].name, name);
			sFiles[i].data = malloc(size);
			sFiles[i].size = size;
			memcpy(sFiles[i].data, data, size);
			return true;
		}
	return false;
}

void ui_delete_file(const char* name)
{
}

void ui_shot(Boolean commanderFires, int outcome, long shieldDamage, long hullDamage)
{
	assert(outcome >= kShotMissed && outcome <= kShotHitHull);
	assert(shieldDamage >= 0 && hullDamage >= 0);
	assert(outcome != kShotHitHull || hullDamage > 0);
	sShots[outcome]++;
}

static const char* sLastAction = "";

static void CheckInvariants(void)
{
	int i;
	if (FilledCargoBays() > TotalCargoBays())
		fprintf(stderr, "after %s: form %d, encounter %d, cargo %d of %d bays, special %d\n",
			sLastAction, sForm, EncounterType, FilledCargoBays(), TotalCargoBays(), CURSYSTEM.Special);
	assert(Ship.Hull >= 0);
	assert(Ship.Fuel <= GetFuelTanks());
	for (i = 0; i < MAXTRADEITEM; i++)
		assert(Ship.Cargo[i] >= 0);
	assert(FilledCargoBays() <= TotalCargoBays());
	assert(COMMANDER.CurSystem < MAXSOLARSYSTEM);
	assert(Days >= 0);
}

// One of the visible buttons of the current screen in [first, last]
static int RandomVisibleButton(int first, int last)
{
	FormPtr form = ScreenForm();
	int i, buttons[MAX_FORM_OBJECTS], count = 0;
	for (i = 0; i < form->resource->objectCount; i++) {
		const FormObject* object = &form->resource->objects[i];
		if (object->kind == kObjButton && !form->hidden[i] && object->id >= first
			&& object->id <= last)
			buttons[count++] = object->id;
	}
	return count > 0 ? buttons[Random(count)] : 0;
}

static Boolean IsVisible(int id)
{
	FormPtr form = ScreenForm();
	int index = FrmGetObjectIndex(form, id);
	return index < form->resource->objectCount && !form->hidden[index];
}

static void Docked(void)
{
	int i, reachable[MAXSOLARSYSTEM], count = 0;

	// Sell everything, then buy something
	for (i = 0; i < MAXTRADEITEM; i++)
		if (Ship.Cargo[i] > 0 && SellPrice[i] > 0)
			SellCargo(i, Ship.Cargo[i], SELLCARGO);
	i = Random(MAXTRADEITEM);
	if (BuyPrice[i] > 0 && CURSYSTEM.Qty[i] > 0 && Debt <= DEBTTOOLARGE)
		BuyCargo(i, 1 + Random(20), false);
	BuyFuel(999);
	if (Random(3) == 0)
		BuyRepairs(999);
	if (sForm != SystemInformationForm)
		FrmGotoForm(SystemInformationForm);
	DrawSystemInformationForm();
	if (IsVisible(SystemInformationSpecialButton) && Random(2) == 0) {
		CurForm = SpecialEventForm;
		FrmGotoForm(CurForm);
		return;
	}

	for (i = 0; i < MAXSOLARSYSTEM; i++)
		if (i != COMMANDER.CurSystem && RealDistance(CURSYSTEM, SolarSystem[i]) <= GetFuel())
			reachable[count++] = i;
	if (count == 0)
		return;
	WarpSystem = reachable[Random(count)];
	sWarps++;
	DoWarp(false);
}

static void PlayGame(int steps)
{
	int step, id;

	StartNewGame();
	assert(sForm == NewCommanderForm);
	COMMANDER.Pilot = COMMANDER.Fighter = COMMANDER.Trader = COMMANDER.Engineer = 5;
	Difficulty = Random(MAXDIFFICULTY);
	DeterminePrices(COMMANDER.CurSystem);
	CurForm = SystemInformationForm;
	FrmGotoForm(CurForm);

	for (step = 0; step < steps && sForm != MainForm; step++) {
		switch (sForm) {
			case EncounterForm:
				sEncounters++;
				ClearScreenText();
				DrawEncounterForm();
				id = RandomVisibleButton(EncounterAttackButton, EncounterTribble0Button - 1);
				assert(id != 0);
				sLastAction = "encounter";
				EncounterAction(id);
				while (sForm == EncounterForm && (AutoAttack || AutoFlee) && Random(8) != 0)
					EncounterAction(0);
				break;
			case SpecialEventForm:
				sLastAction = "special event";
				SpecialEventAction(Random(2) ? SpecialEventYesButton : SpecialEventNoButton);
				break;
			case PlunderForm:
				sLastAction = "plunder";
				PlunderCargo(Random(MAXTRADEITEM), 999);
				Travel();
				break;
			case DestroyedForm:
			case RetireForm:
			case UtopiaForm:
				return;
			default:
				if (sForm == SystemInformationForm)
					sDockedSteps++;
				sLastAction = "docked";
				Docked();
				if (Random(50) == 0) {
					assert(SaveGame(1));
					assert(LoadGame(1));
				}
				break;
		}
		CheckInvariants();
	}
}

int main(int argc, char** argv)
{
	int games = argc > 1 ? atoi(argv[1]) : 200;
	int steps = argc > 2 ? atoi(argv[2]) : 400;
	int seed = argc > 3 ? atoi(argv[3]) : 1;
	int g;

	srand(seed);
	SysRandom(seed);
	GameStart();
	assert(sForm == MainForm);
	for (g = 0; g < games; g++)
		PlayGame(steps);
	GameStop();

	printf("%d games: %ld warps, %ld docked steps, %ld encounters, %ld alerts, %ld dialogs, "
		"shots %ld missed / %ld shields / %ld hull\n", games, sWarps, sDockedSteps, sEncounters,
		sAlerts, sDialogs, sShots[0], sShots[1], sShots[2]);
	assert(sWarps > 0 && sEncounters > 0 && sShots[2] > 0);
	return 0;
}
