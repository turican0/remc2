#pragma once
#include "SaveCancelDialog.h"
#include "Globals.h"
#include <wx/statline.h>
#include <wx/display.h>
#include "GraphicsFoldersDialog.h"
#include "ThreadingDialog.h"
#include "HardwareDialog.h"
#include "LookingGlassDialog.h"
#include "AnaglyphDialog.h"
#include "VrDialog.h"

class GraphicsDialog : public SaveCancelDialog
{
public:
	GraphicsDialog(wxWindow* parent, const Config::Settings::Graphics& cfg);
	Config::Settings::Graphics GetSettings() const;

private:
	// Controls
	wxCheckBox* m_chkSky;
	wxCheckBox* m_chkReflections;
	wxCheckBox* m_chkDynamicLighting;
	wxCheckBox* m_chkInterpolation = nullptr;
	wxTextCtrl* m_txtInterpolationFps = nullptr;
	wxSpinCtrl* m_spinViewDistanceScale;
	wxSpinCtrlDouble* m_spinFogScale = nullptr;
	wxChoice* m_choiceRender = nullptr;
	wxButton* m_btnHardwareSettings = nullptr;
	wxButton* m_btnLookingGlass = nullptr;
	wxButton* m_btnAnaglyph = nullptr;
	wxButton* m_btnVr = nullptr;
	wxButton* m_btnRenderThreads = nullptr;

	Config::Settings::Graphics m_cfg;

	// Renderer drop down entries
	enum { RENDER_HARDWARE = 0, RENDER_SOFTWARE = 1 };

	// Interpolation fps: shown in the field while it is off, and the lowest number above 0
	static constexpr int kDefaultInterpolationFps = 60;
	static constexpr int kMinInterpolationFps = 30;

	// Helpers
	void OnOK(wxCommandEvent& evt);
	int InterpolationFps() const;	// -1 = off (unticked), 0 = the display refresh rate (ticked and blank), else the field
	void UpdateRenderButtons();	// shows the settings button for the chosen renderer

	// Common resolutions list  { label, width, height }
	struct ResEntry { const char* label; int w; int h; };
	static const ResEntry s_resolutions[];
	static constexpr int CUSTOM_INDEX = -1;
	static int FindResIndex(int w, int h);
};