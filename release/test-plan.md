# Test plan: Space Trader

A self-contained game: no fixture beyond a saved game that `tests/make-save.c`
writes on the host.

## Fixtures
`make obj/test/make-save && obj/test/make-save <dir>` writes `<dir>/Current game`:
commander Shelby, docked at Somari (seed 4242), 85000 credits, a strong ship
with cargo and tribbles, and the Lottery winner special event at Somari. Copy
it into the app's settings folder (below) while the app isn't running.

## Fresh state
Quit the app first, then delete its settings folder:
- Renku: `rm -rf ~/config/settings/"Space Trader"`
- V\OS: `rm -rf ~/config/settings/"Space Trader"`
- Linux (AppImage): `rm -rf ~/.config/cosmoe/"Space Trader"`

A fresh start shows the welcome screen in the "Space Trader" window, with a
"New game" button.

## Feature checks
### new-game
Steps: fresh state; start the app; click "New game". In the "New commander"
window, select the "Name:" field, type `Test{p}` and click "OK". Wait 2 s,
screenshot the "Space Trader" window; `ocr-find.sh --text` of the shot
`> {p}-new-game.txt`.
PASS when: OCR reads `Docked at` (the location display under the chart, which
shows only in a running game), and the shot shows the galactic chart and the
System, Market, Shipyard, Bank and Commander buttons, with `Test{p}` on the
commander button.

### saved-game
Steps: quit; fresh state; copy the fixture's `Current game` into the settings
folder; start the app. Wait 3 s, screenshot the "Space Trader" window;
`ocr-find.sh --text` of the shot `> {p}-saved-game.txt`. Then click "Market",
screenshot it (recorded, not gated), and quit with Game > Quit.
PASS when: OCR reads `Docked at Somari` and the `Special event` button (only
the fixture's game has one at the start system), and the shot shows Shelby on
the commander button and 85000 on the credits display.

### encounter (recorded, not gated)
Steps: quit; copy a save made with `make-save <dir> 0 4242 destroyed`; start
the app.
PASS when: the "Encounter" window opens with both ships drawn, the pirate
inside its shield, and Attack, Flee and Surrender buttons; clicking Attack
shows the laser and then the game-over screen.
