#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include "../remc2/portability/Config.h"

class SoundDialog : public SaveCancelDialog {
public:
	SoundDialog(wxWindow* parent, const Config::Settings::Sound& s);
	Config::Settings::Sound GetSettings() const;

private:
#include <wx/choice.h>

	// the games of the drop down, in its order (as GameFilesDialog)
	struct GameInfo
	{
		const char* name;  // the "name" of the paths entry
		const char* label; // shown in the drop down
	};
	static const GameInfo s_games[];
	static constexpr int kMagicCarpet2 = 2; // the index of Magic Carpet 2 in s_games, shown first

	void OnGameChanged(wxCommandEvent& evt);
	void ShowGame(int index);  // the folders of the game into the fields
	void StoreGame(int index); // the fields into the folders of the game
	Config::Settings::Paths WithFields(int index) const; // all the folders, the fields as those of the game index
	void UpdateLayout(bool relayout); // the controls of the music type and of the game shown or hidden

	wxChoice* m_gameChoice = nullptr;
	wxChoice* m_musicType = nullptr;
	wxTextCtrl* m_aweRomPath = nullptr;
	wxCheckBox* m_useMC1Music = nullptr;
	wxCheckBox* m_aweGmIntroMusic = nullptr;
	wxSpinCtrl* m_aweBufferMs = nullptr;
	wxSpinCtrl* m_dlcSpeechVolume = nullptr;
	wxTextCtrl* m_oggFolder = nullptr;
	wxCheckBox* m_oggMusicAlternative = nullptr;
	wxCheckBox* m_fixSpeedSound = nullptr;
	wxSpinCtrl* m_maxSimSounds = nullptr;
	wxTextCtrl* m_speechFolder = nullptr;
	wxCheckBox* m_autoShowObjectives = nullptr;

	wxPanel* m_panel = nullptr;
	wxStaticBoxSizer* m_musicBox = nullptr;
	wxBoxSizer* m_aweGroup = nullptr;
	wxBoxSizer* m_oggGroup = nullptr;
	wxStaticBoxSizer* m_fxBox = nullptr;
	wxBoxSizer* m_speechRow = nullptr;

	Config::Settings::Paths m_paths; // the folders of all the games, the shown one as it was when it was selected
	int m_shownGame = kMagicCarpet2;
};
