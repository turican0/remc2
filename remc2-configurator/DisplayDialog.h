#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include <wx/statline.h>
#include <wx/display.h>
#include <vector>

class DisplayDialog : public SaveCancelDialog
{
public:
	DisplayDialog(wxWindow* parent, const Config::Settings::Graphics& cfg);
	Config::Settings::Graphics GetSettings() const;

private:
	// Controls
	wxSpinCtrl* m_spinDisplay;
	wxSpinCtrl* m_spinUiScale;
	wxSpinCtrl* m_spinMapEntityScale;
	wxChoice* m_choiceRes;
	wxChoice* m_choiceInGame;
	wxCheckBox* m_chkAspect;
	wxCheckBox* m_chkWindowed;

	Config::Settings::Graphics m_cfg;

	// Tracks custom resolutions entered by the user
	int m_customWidth = 1920, m_customHeight = 1080;
	int m_customIGWidth = 1920, m_customIGHeight = 1080;

	// Helpers
	void OnOK(wxCommandEvent& evt);
	void OnResolutionChanged(wxCommandEvent& evt);
	void OnInGameResolutionChanged(wxCommandEvent& evt);
	int GetInGameWidth() const;
	static int CalculateUiScale(int gameWidth);
	static int MaxUiScale(int gameWidth);

	// Common resolutions list  { label, width, height }
	struct ResEntry { const char* label; int w; int h; };
	static const ResEntry s_resolutions[];

	// the entries of both resolution lists: the common ones and the modes of the connected displays, by width
	// then height; "Custom..." comes after them (its index is the size of this)
	struct Resolution { int w; int h; };
	std::vector<Resolution> m_resolutions;
	static std::vector<Resolution> ListResolutions();
	int CustomIndex() const { return (int)m_resolutions.size(); }
	int FindResIndex(int w, int h) const;
};