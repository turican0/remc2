#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include <wx/dirdlg.h>

class GraphicsFoldersDialog : public SaveCancelDialog
{
public:
	GraphicsFoldersDialog(wxWindow* parent, const Config::Settings::GameDetail& d);
	Config::Settings::GameDetail GetFolders() const; // the folders in the paths of each game

private:
	// the games of the dropdown; Magic Carpet 1 / Hidden Worlds only have the high-res and fixed menu folders
	static constexpr int kGameCount = 3;
	static constexpr int kMagicCarpet2 = 2;
	static const char* const kGameNames[kGameCount];  // the "name" of the paths entry
	static const char* const kGameLabels[kGameCount]; // shown in the dropdown

	wxChoice* m_gameChoice;
	int m_currentGame = kMagicCarpet2;
	Config::Settings::Paths m_paths; // the edited paths of all the games
	Config::Settings::UsesList m_uses; // the edited uses of all the games

	wxCheckBox* m_chkHighRes;
	wxTextCtrl* m_graphicsFolderCtrl;
	wxButton* m_btnGraphicsBrowse;

	wxCheckBox* m_chkFixedMenu;
	wxTextCtrl* m_menuFolderCtrl;
	wxButton* m_btnMenuBrowse;

	wxCheckBox* m_chkFixedTmaps;
	wxTextCtrl* m_tmapsFolderCtrl;
	wxButton* m_btnTmapsBrowse;

	wxCheckBox* m_chkFonts;
	wxTextCtrl* m_fontFolderCtrl;
	wxButton* m_btnFontsBrowse;

	wxBoxSizer* m_rowTmaps;
	wxBoxSizer* m_rowFonts;
	wxBoxSizer* m_mainSizer;
	wxPanel* m_panel;

	Config::Settings::GameDetail m_initialDetail;

	struct FolderRow
	{
		wxCheckBox* chk;
		wxTextCtrl* ctrl;
		wxButton* btn;
		wxString    prompt;
	};
	FolderRow m_rows[4];

	wxBoxSizer* MakeFolderRow(wxPanel* panel, const wxString& labelText,
		wxCheckBox*& outChk, int chkId,
		wxTextCtrl*& outCtrl,
		wxButton*& outBtn, int browseId);

	void OnBrowse(wxCommandEvent& evt);
	void OnCheckChanged(wxCommandEvent& evt);
	void OnGameChanged(wxCommandEvent& evt);

	void LoadGame(int game); // the uses and folders of the game to the controls; hides the rows the game does not use
	void StoreGame(Config::Settings::Paths& paths, Config::Settings::UsesList& uses, int game) const; // the controls to the game
	static void SetPath(Config::Settings::Paths& paths, int game, const char* key, const wxString& value);
};
