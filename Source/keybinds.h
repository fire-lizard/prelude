// Remappable gameplay keys, loaded from keys.ini in the game folder.
// Escape, F1, modifiers, camera and developer keys stay hard-coded.
#ifndef KEYBINDS_H
#define KEYBINDS_H

enum GameKey
{
	KEY_MAP,
	KEY_NEXT_TARGET,
	KEY_OPTIONS,
	KEY_REST,
	KEY_CHARACTER,
	KEY_MEMBER1,
	KEY_MEMBER2,
	KEY_MEMBER3,
	KEY_MEMBER4,
	KEY_MEMBER5,
	KEY_MEMBER6,
	KEY_QUICKSAVE,
	KEY_QUICKSAVE_ALT,
	KEY_LOAD,
	KEY_SAVE,
	KEY_DEFEND,
	KEY_WAIT,
	KEY_HELP,
	NUM_GAME_KEYS
};

// DIK_ scan code bound to each GameKey
extern int GameKeys[NUM_GAME_KEYS];

// Reads "ACTION = KEY" lines; unknown, reserved or missing entries keep their defaults.
void LoadKeyBindings(const char *filename);

// a fresh press of key x inside a HandleKeys; a key still held from before does not count
#define TAPPED(x) ((CurrentKeys[x] & 0x80) && !(LastKeys[x] & 0x80))

// DIK_ code for a key name such as "TAB" or "NUMPAD5", or -1
int KeyFromName(const char *name);

#endif
