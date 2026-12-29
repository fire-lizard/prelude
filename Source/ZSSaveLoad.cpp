#include "ZSSaveLoad.h"
#include "zsbutton.h"
#include "ZSVerticalScroll.h"
#include "World.h"
#include "zsconfirm.h"
#include "ZsGetText.h"
#include "ZSText.h"
#include "ZSutilities.h"
#include "zsmenubar.h"
#include "keybinds.h"
#include <algorithm>

#define MAX_GAMES_SHOWN 5

typedef enum
{
	IDC_GAME_DELETE,
	IDC_GAME_LOAD,
	IDC_GAME_SAVE,
	IDC_GAME_LIST,
	IDC_GAME_EXIT,
	IDC_GAME_SCROLL,
	IDC_GAME = 10,
	
} SAVELOAD_CONTROLS;

LPDIRECTDRAWSURFACE7 GameWin::GameWinSurface = NULL;
LPDIRECTDRAWSURFACE7 LoadWin::LoadWinSurface = NULL;
LPDIRECTDRAWSURFACE7 SaveWin::SaveWinSurface = NULL;



int GameWin::Command(int IDFrom, int Command, int Param)
{
	char FileName[128];
	char *SaveName;
	GameListWin *list = (GameListWin *)this->GetParent();
	if(Command == COMMAND_BUTTON_CLICKED)
	{
		switch(IDFrom)
		{
			case IDC_GAME_DELETE:
				//pass this on to the parent;
				if(list->HasPreloadedSlot(GameNumber) && Confirm(list,"Delete Game?","yes","no"))
				{
					list->DeleteGame(GameNumber);
				}
				break;
			case IDC_GAME_SAVE:
				if(list->HasPreloadedSlot(GameNumber))
				{
					//overwrite the file this row actually stands for. The row index is
					//not a file number: the list is time sorted and mixes in quicksaves.
					strcpy(FileName, list->GetPreloadedSlot(GameNumber).FileName);
					if(!Confirm(list,"Replace Game?","yes","no"))
					{
						break;
					}
				}
				else
				{
					//"New Game" row - take the first free save slot
					FILE *fp;
					int n = 0;
					do
					{
						sprintf(FileName,"save%i.gam",++n);
						fp = fopen(FileName, "rb");
						if(fp) fclose(fp);
					}while(fp);
				}

				SaveName = GetModalText("Save Name",GetText(),32);
				if(SaveName)
				{
					SetText(SaveName);
					PreludeWorld->SaveGame(FileName, SaveName);
					GetParent()->GetParent()->SetReturnCode(1);
					GetParent()->GetParent()->SetState(WINDOW_STATE_DONE);
					delete[] SaveName;
				}
				break;
			case IDC_GAME_LOAD:
				if(list->HasPreloadedSlot(GameNumber) && Confirm(list,"Load Game?","yes","no"))
				{
					GameListWinGameSlot slot = list->GetPreloadedSlot(GameNumber);

					GetParent()->GetParent()->SetReturnCode(1);
					GetParent()->GetParent()->SetState(WINDOW_STATE_DONE);
					PreludeWorld->LoadGame(slot.FileName);
				}
				break;
		}
	}
	return TRUE;
}
	
void GameWin::SetGameNumber(int n)
{
	GameNumber = n;

	GameListWin * list = (GameListWin*)GetParent();
	ZSText * pText;
	char tmp[256];

	if (list->HasPreloadedSlot(n)) {
		GameListWinGameSlot slot = list->GetPreloadedSlot(n);

		SetText(slot.StoredFileName);

		

		pText = (ZSText *)this->GetChild(-1);

		sprintf(tmp, "Day: %i  %i:%i", slot.TotalTime / DAY_MINUTE_LENGTH, slot.Hour, slot.TotalTime % HOUR_LENGTH);

		pText->SetText(tmp);
	}
	else {
		if (((GameListWin *)GetParent())->IsSave()) {

			SetText("New Game");
			pText = (ZSText *)this->GetChild(-1);

			sprintf(tmp, "Day: %i  Now", PreludeWorld->GetDay());

			pText->SetText(tmp);
		}
		else {
			Hide();
		}
	}
	
}


GameWin::GameWin(int NewID, int x, int y, int width, int height)
{
	Visible = FALSE;
	State = WINDOW_STATE_NORMAL;
	ID = NewID;
	Moveable = FALSE;
	Bounds.left = x;
	Bounds.right = x + width;
	Bounds.top = y;
	Bounds.bottom = y + height;

	int ButtonWidth;
	int ButtonHeight;
	ButtonWidth = (width - 16)/ 3;
	ButtonHeight = (height - 16)/ 2;
	
	ZSButton *pButton;
	pButton = new ZSButton(BUTTON_NORMAL, IDC_GAME_SAVE, x + 8, y + 8 + ButtonHeight, ButtonWidth, ButtonHeight);
	pButton->SetText("Save");
	AddChild(pButton);

	pButton = new ZSButton(BUTTON_NORMAL, IDC_GAME_LOAD, x + 8 + ButtonWidth, y + 8 + ButtonHeight, ButtonWidth, ButtonHeight);
	pButton->SetText("Load");
	AddChild(pButton);

	pButton = new ZSButton(BUTTON_NORMAL, IDC_GAME_DELETE, x + 8 + ButtonWidth + ButtonWidth, y + 8 + ButtonHeight, ButtonWidth, ButtonHeight);
	pButton->SetText("Delete");
	pButton->Show();
	AddChild(pButton);

	ZSText *pText;
	pText = new ZSText(-1, Bounds.right - 128, Bounds.top + 8, "Day: WWW  WW:WW");
	pText->Show();
	AddChild(pText);

	SetText("New");

	if(!GameWinSurface)
	{
		CreateWoodBorderedBackground(8);
		GameWinSurface = BackGroundSurface;
	}

	BackGroundSurface = GameWinSurface;
	BackGroundSurface->AddRef();
}

void GameListWin::SetLoad()
{
	ZSWindow *pWin;
	pWin = GetChild();
	while(pWin)
	{
		if(pWin->GetType() != WINDOW_SCROLLVERTICAL)
		{
			pWin->GetChild(IDC_GAME_LOAD)->Show();
			pWin->GetChild(IDC_GAME_SAVE)->Hide();
		}
		pWin = pWin->GetSibling();
	}	
	Save = FALSE;
}

void GameListWin::SetSave()
{
	ZSWindow *pWin;
	pWin = GetChild();
	while(pWin)
	{
		if(pWin->GetType() != WINDOW_SCROLLVERTICAL)
		{
			pWin->GetChild(IDC_GAME_SAVE)->Show();
			pWin->GetChild(IDC_GAME_LOAD)->Hide();
		}
		pWin = pWin->GetSibling();
	}	
	Save = TRUE;

}

void GameListWin::SortGames()
{
	//count the number of games
	int n = 1;
	FILE *fp = NULL;
	
	//slot 0 is the "New Game" row, which only exists when saving
	int Start = Save ? 0 : 1;
	NumGames = Preloaded.size() + 1 - Start;

	GameWin *pGWin;

	int Limit;
	Limit = NumGames - TopGame;

	if(Limit > MAX_GAMES_SHOWN)
	{
		Limit = MAX_GAMES_SHOWN;
	}

	for(n = Start; n < Limit + Start; n++)
	{
		pGWin = (GameWin *)GetChild(IDC_GAME + n - Start);
		if(pGWin)
		{
			pGWin->Show();
			pGWin->SetGameNumber(TopGame + n);
		}
	}

	for(; n < MAX_GAMES_SHOWN + Start; n++)
	{
		pGWin = (GameWin *)GetChild(IDC_GAME + n - Start);
		if(pGWin)
		{
			pGWin->Hide();
			pGWin->SetGameNumber(0);
		}
	}

	ZSVScroll *pScroll;
	pScroll = (ZSVScroll *)GetChild(IDC_GAME_SCROLL);

	pScroll->SetUpper(NumGames > MAX_GAMES_SHOWN ? NumGames - MAX_GAMES_SHOWN : 0);
	pScroll->SetLower(0);
	pScroll->SetPos(TopGame);
}

void GameListWin::DeleteGame(int num)
{
	if(!HasPreloadedSlot(num)) return;

	remove(GetPreloadedSlot(num).FileName);
	Preloaded.erase(Preloaded.begin() + (num - 1));

	ZSVScroll *pScroll;
	pScroll = (ZSVScroll *)GetChild(IDC_GAME_SCROLL);

	pScroll->SetPos(0);
	TopGame = 0;

	SortGames();

}

void GameListWin::AddGame(int num)
{

}

void GameListWin::LoadPatternSaves(char * pattern) {
	std::vector<findFilesData>::iterator it;
	std::vector<findFilesData> files;

	GenericFindFiles(pattern, &files);

	for (it = files.begin(); it != files.end(); it++) {
		FILE * fp = fopen((*it).name, "rb");
		if(!fp) continue;
		GameListWinGameSlot slot;
		size_t got = fread(slot.StoredFileName, 1, sizeof(slot.StoredFileName), fp);
		got += fread(&slot.Hour, 1, sizeof(slot.Hour), fp);
		got += fread(&slot.TotalTime, 1, sizeof(slot.TotalTime), fp);
		fclose(fp);
		if(got != sizeof(slot.StoredFileName) + sizeof(slot.Hour) + sizeof(slot.TotalTime)) continue;
		slot.StoredFileName[sizeof(slot.StoredFileName) - 1] = 0;
		strcpy(slot.FileName, (*it).name);
		Preloaded.push_back(slot);
	}
}

int slotCompare(const GameListWinGameSlot & a, const GameListWinGameSlot & b) {
	return a.TotalTime > b.TotalTime;
}

void GameListWin::LoadAllSaves() {

#if defined(__linux__) || defined(__APPLE__)
	//regexec is unanchored: without the ^ the first pattern also eats quicksave-*.gam
	LoadPatternSaves("^save.*\\.gam$");
	LoadPatternSaves("^quicksave-.*\\.gam$");
#else
	LoadPatternSaves(".\\save*.gam");
	LoadPatternSaves(".\\quicksave-*.gam");
#endif
	
	std::sort(Preloaded.begin(), Preloaded.end(), slotCompare);
}

void GameListWin::SortFiles()
{

	//count the number of games
	int n = 1;
	FILE *fp = NULL;
	char FileName[64];
	char ThisName[64];
	char NextName[64];

	do
	{
		if(fp) fclose(fp);
	
		sprintf(FileName,"save%i.gam",n);
		
		fp = fopen(FileName,"rb");
		
		if(fp) n++;

	}while(fp);	

	int NumFiles = n;

	int ThisTime;
	int NextTime;

	FILE *nfp;

	int CurGame = 1;
	int NextGame = 2;

	do
	{	
		sprintf(FileName,"save%i.gam",CurGame);
		fp = fopen(FileName,"rb");
		
		sprintf(FileName,"save%i.gam",NextGame);
		nfp = fopen(FileName,"rb");
		
		if(fp && nfp)
		{
			fread(FileName,sizeof(char), 64, fp);
			fread(&ThisTime,sizeof(int), 1, fp);
			fread(&ThisTime,sizeof(int), 1, fp);

			fread(FileName,sizeof(char), 64, nfp);
			fread(&NextTime,sizeof(int), 1, nfp);
			fread(&NextTime,sizeof(int), 1, nfp);

			fclose(fp);
			fclose(nfp);
			
			//switch files if necessary
			if(ThisTime < NextTime)
			{
				sprintf(ThisName,"save%i.gam",CurGame);
				sprintf(NextName,"save%i.gam",NextGame);
				rename(ThisName,"temp.gam");
				rename(NextName,ThisName);
				rename("temp.gam",NextName);
				CurGame = 1;
				NextGame = 2;
			}
			else
			{
				CurGame++;
				NextGame++;
			}
		}
	} while(NextGame < NumFiles);
}

int GameListWin::Command(int IDFrom, int Command, int Param)
{
	//game list win can receive only three commands scroll, and delete
	switch(Command)
	{
		case COMMAND_SCROLL:
			//get the top game
			if(Param >= 0 && Param < NumGames)
			{
				TopGame = Param;
				SortGames();
			}
			break;
		break;
	}

	return TRUE;
}

GameListWin::GameListWin(int NewID, int x, int y, int width, int height, BOOL DoSave)
{
	ID = NewID;
	State = WINDOW_STATE_NORMAL;
	Save = DoSave;
	Moveable = FALSE;
		
	Bounds.left = x;
	Bounds.right = x + width;
	Bounds.top = y;
	Bounds.bottom = y + height;
	
	//gamewindow height = 64
	int GameWindowHeight = 64;
	int GameWindowWidth = width - 48;

	GamesShown = height / GameWindowHeight;
	
	GameWin *pGameWin;

	for(int n = 0; n < GamesShown; n++)
	{
		pGameWin = new GameWin(IDC_GAME + n, x+32, y + n*GameWindowHeight, GameWindowWidth, GameWindowHeight);
		AddChild(pGameWin);
	}

	ZSVScroll *pScroll;
	pScroll = new ZSVScroll(IDC_GAME_SCROLL,x,y,32,height);
	pScroll->Show();
	AddChild(pScroll);
	pScroll->SetPage(1);
	
	TopGame = 0;

	LoadAllSaves();

	//SortFiles();

	SortGames();
}

int LoadWin::Command(int IDFrom, int Command, int Param)
{
	if(Command == COMMAND_BUTTON_CLICKED)
	{
		if(IDFrom == IDC_GAME_EXIT)
		{
			State = WINDOW_STATE_DONE;
		}
	}
	return TRUE;
}


int LoadWin::HandleKeys(BYTE *CurrentKeys, BYTE *LastKeys)
{
	if(TAPPED(DIK_ESCAPE) || TAPPED(GameKeys[KEY_LOAD]) || TAPPED(GameKeys[KEY_OPTIONS]))
	{
		State = WINDOW_STATE_DONE;
		return TRUE;
	}
	return ZSWindow::HandleKeys(CurrentKeys, LastKeys);
}

LoadWin::LoadWin(int NewID, int x, int y, int width, int height)
{
	ID = NewID;
	BarIcon = IDC_INTERFACEBAR_OPTIONS;
	State = WINDOW_STATE_NORMAL;
	ReturnCode = 0;
	Moveable = FALSE;
	Bounds.left = x;
	Bounds.right = x + width;
	Bounds.top = y;
	Bounds.bottom = y + height;
	
	if(!LoadWinSurface)
	{
		CreateWoodBorderedBackground(12);
		LoadWinSurface = BackGroundSurface;
	}

	BackGroundSurface = LoadWinSurface;
	BackGroundSurface->AddRef();

	//exit button
	GameListWin *pGL;
	pGL = new GameListWin(IDC_GAME_LIST, x + 12, y + 12, width - 24, height - 48, FALSE);
	pGL->Show();
	AddChild(pGL);
	pGL->SetLoad();

	ZSButton *pButton;
	pButton = new ZSButton(BUTTON_NORMAL, IDC_GAME_EXIT, (x + width)-76, (y + height - 36), 64, 24);
	pButton->SetText("Exit");
	pButton->Show();
	AddChild(pButton);
}

int SaveWin::Command(int IDFrom, int Command, int Param)
{
	if(Command == COMMAND_BUTTON_CLICKED)
	{
		if(IDFrom == IDC_GAME_EXIT)
		{
			State = WINDOW_STATE_DONE;
		}
	}
	return TRUE;
}

int SaveWin::HandleKeys(BYTE *CurrentKeys, BYTE *LastKeys)
{
	if(TAPPED(DIK_ESCAPE) || TAPPED(GameKeys[KEY_OPTIONS])
		|| (TAPPED(GameKeys[KEY_SAVE]) && (CurrentKeys[DIK_LCONTROL] & 0x80 || CurrentKeys[DIK_RCONTROL] & 0x80)))
	{
		State = WINDOW_STATE_DONE;
		return TRUE;
	}
	return ZSWindow::HandleKeys(CurrentKeys, LastKeys);
}

SaveWin::SaveWin(int NewID, int x, int y, int width, int height)
{
	ID = NewID;
	BarIcon = IDC_INTERFACEBAR_OPTIONS;
	State = WINDOW_STATE_NORMAL;
	ReturnCode = 0;
	Moveable = FALSE;
	Bounds.left = x;
	Bounds.right = x + width;
	Bounds.top = y;
	Bounds.bottom = y + height;
	
	if(!SaveWinSurface)
	{
		CreateWoodBorderedBackground(12);
		SaveWinSurface = BackGroundSurface;
	}

	BackGroundSurface = SaveWinSurface;
	BackGroundSurface->AddRef();
	
	//exit button
	GameListWin *pGL;
	pGL = new GameListWin(IDC_GAME_LIST, x + 12, y + 12, width - 24, height - 48, TRUE);
	pGL->Show();
	AddChild(pGL);
	pGL->SetSave();

	ZSButton *pButton;
	pButton = new ZSButton(BUTTON_NORMAL, IDC_GAME_EXIT, (x + width)-76, (y + height - 36), 64, 24);
	pButton->SetText("Exit");
	pButton->Show();
	AddChild(pButton);

}





