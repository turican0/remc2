#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include "../remc2/portability/Config.h"

class GameDialog : public SaveCancelDialog {
public:
	GameDialog(wxWindow* parent, const Config::Settings::Game& g, const Config::Settings::Graphics& graphics);
	Config::Settings::Game GetSettings() const;
	// the graphics with the changes of the Enhanced / Classic buttons; GraphicsChanged false without them
	Config::Settings::Graphics GetGraphics() const { return m_graphics; }
	bool GraphicsChanged() const { return m_graphicsChanged; }

private:
	void ApplyPreset(bool enhanced);

	Config::Settings::Graphics m_graphics;
	bool m_graphicsChanged = false;
	std::string m_previousLanguage;
	wxChoice* m_language = nullptr; // 0 ask, then GameLanguages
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
	wxCheckBox* m_mc1ContinuousManaBars = nullptr;
	wxCheckBox* m_mc2LargeMapScreen = nullptr;
	wxCheckBox* m_mc2MapDiscs = nullptr;
	wxCheckBox* m_mc2MapEdgeFlags = nullptr;
	wxSpinCtrl* m_menuFps = nullptr;
};