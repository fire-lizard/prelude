#include "keybinds.h"
#include "ZSinput.h"
#include "defs.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

int GameKeys[NUM_GAME_KEYS] =
{
	DIK_TAB,	// KEY_MAP
	DIK_TAB,	// KEY_NEXT_TARGET
	DIK_O,		// KEY_OPTIONS
	DIK_R,		// KEY_REST
	DIK_I,		// KEY_CHARACTER
	DIK_1, DIK_2, DIK_3, DIK_4, DIK_5, DIK_6,	// KEY_MEMBER1-6
	DIK_Q,		// KEY_QUICKSAVE
	DIK_F5,		// KEY_QUICKSAVE_ALT
	DIK_L,		// KEY_LOAD
	DIK_S,		// KEY_SAVE (with Ctrl)
	DIK_D,		// KEY_DEFEND
	DIK_W,		// KEY_WAIT
	DIK_SLASH,	// KEY_HELP
};

// names used in keys.ini, in GameKey order
static const char *ActionNames[NUM_GAME_KEYS] =
{
	"MAP", "NEXT_TARGET", "OPTIONS", "REST", "CHARACTER",
	"MEMBER1", "MEMBER2", "MEMBER3", "MEMBER4", "MEMBER5", "MEMBER6",
	"QUICKSAVE", "QUICKSAVE_ALT", "LOAD", "SAVE", "DEFEND", "WAIT", "HELP",
};

#define K(x) { #x, DIK_##x }
static const struct { const char *Name; int Code; } KeyNames[] =
{
	K(A), K(B), K(C), K(D), K(E), K(F), K(G), K(H), K(I), K(J), K(K), K(L), K(M),
	K(N), K(O), K(P), K(Q), K(R), K(S), K(T), K(U), K(V), K(W), K(X), K(Y), K(Z),
	K(0), K(1), K(2), K(3), K(4), K(5), K(6), K(7), K(8), K(9),
	K(F2), K(F3), K(F4), K(F5), K(F6), K(F7), K(F8), K(F9), K(F10), K(F11), K(F12),
	K(NUMPAD0), K(NUMPAD1), K(NUMPAD2), K(NUMPAD3), K(NUMPAD4),
	K(NUMPAD5), K(NUMPAD6), K(NUMPAD7), K(NUMPAD8), K(NUMPAD9),
	K(TAB), K(SPACE), K(RETURN), K(BACK), K(MINUS), K(EQUALS),
	K(LBRACKET), K(RBRACKET), K(SEMICOLON), K(APOSTROPHE), K(GRAVE), K(BACKSLASH),
	K(COMMA), K(PERIOD), K(SLASH), K(ADD), K(SUBTRACT), K(MULTIPLY), K(DIVIDE), K(DECIMAL),
	K(INSERT), K(DELETE), K(HOME), K(END), K(PRIOR), K(NEXT),
	K(UP), K(DOWN), K(LEFT), K(RIGHT), K(CAPITAL),
	{ "ENTER", DIK_RETURN }, { "BACKSPACE", DIK_BACK },
	{ "PGUP", DIK_PRIOR }, { "PGDN", DIK_NEXT },
};
#undef K
// ponytail: ESCAPE and F1 are deliberately absent, so they can't be rebound away

static int SameText(const char *a, const char *b)
{
	while(*a && *b)
	{
		if(toupper((unsigned char)*a) != toupper((unsigned char)*b))
			return 0;
		a++;
		b++;
	}
	return *a == *b;
}

int KeyFromName(const char *name)
{
	for(unsigned n = 0; n < sizeof(KeyNames) / sizeof(KeyNames[0]); n++)
	{
		if(SameText(KeyNames[n].Name, name))
			return KeyNames[n].Code;
	}
	return -1;
}

// trims leading and trailing whitespace in place
static char *Trim(char *s)
{
	while(isspace((unsigned char)*s))
		s++;
	char *end = s + strlen(s);
	while(end > s && isspace((unsigned char)end[-1]))
		*--end = '\0';
	return s;
}

void LoadKeyBindings(const char *filename)
{
	FILE *fp = fopen(filename, "rt");
	if(!fp)
		return;	// no file: keep the defaults

	char line[256];
	while(fgets(line, sizeof(line), fp))
	{
		char *comment = strchr(line, ';');
		if(comment)
			*comment = '\0';
		char *eq = strchr(line, '=');
		if(!eq)
			continue;	// blank lines and the [KEYS] header
		*eq = '\0';
		char *action = Trim(line);
		char *key = Trim(eq + 1);

		int a;
		for(a = 0; a < NUM_GAME_KEYS; a++)
		{
			if(SameText(ActionNames[a], action))
				break;
		}
		int code = KeyFromName(key);
		if(a == NUM_GAME_KEYS || code < 0)
		{
			debug_info("keys.ini: ignoring '%s = %s'", action, key);
			continue;
		}
		GameKeys[a] = code;
	}
	fclose(fp);
}
