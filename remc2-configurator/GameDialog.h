#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include "../remc2/portability/Config.h"

class GameDialog : public SaveCancelDialog {
public:
	GameDialog(wxWindow* parent, const Config::Settings::Game& g);
	Config::Settings::Game GetSettings() const;

private:
	wxSpinCtrl* m_maxGameFps = nullptr;
	wxCheckBox* m_skipIntro = nullptr;
	wxSpinCtrl* m_mc1EntityLimit = nullptr;
	wxCheckBox* m_mc1SpellMenu = nullptr;
	wxCheckBox* m_mc1FollowFix = nullptr;
	wxChoice* m_mc1Mode = nullptr;
	wxCheckBox* m_mc1FarActive = nullptr;
	wxCheckBox* m_mc1FarReflections = nullptr;
	wxCheckBox* m_mc1MapEdgeFlags = nullptr;
	wxCheckBox* m_mc1MapDiscs = nullptr;
	wxCheckBox* m_mc1LargeMapScreen = nullptr;
	wxSpinCtrl* m_menuFps = nullptr;
};