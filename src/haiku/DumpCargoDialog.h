// The original's Jettison Cargo dialog (DumpCargoForm, which it ran with
// DiscardCargoFormHandleEvent) as a native dialog, for ui_do_dialog
#ifndef DUMP_CARGO_DIALOG_H
#define DUMP_CARGO_DIALOG_H

// Shows the dialog until the player is done; returns DumpCargoDoneButton.
// Runs the game actions in the calling thread, which holds gCoreLock.
int DoDumpCargoDialog();

#endif
