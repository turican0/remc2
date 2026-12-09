#include "GraphicsDialog.h"

// ── GraphicsDialog ────────────────────────────────────────────────────────────
GraphicsDialog::GraphicsDialog(wxWindow* parent, const Config::Settings::Graphics& cfg)
	: SaveCancelDialog(parent, wxID_ANY, "Graphics Settings",
		wxDefaultPosition, wxSize(260, 505),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX)
{
	m_cfg = cfg;

	auto* main = new wxBoxSizer(wxVERTICAL);
	auto* grid = new wxFlexGridSizer(/*rows*/6, /*cols*/2, /*vgap*/10, /*hgap*/12);
	grid->AddGrowableCol(1, 1);

	// ── Sky ───────────────────────────────────────────────────────────────────
	grid->Add(new wxStaticText(this, wxID_ANY, "Sky On:"),
		0, wxALIGN_CENTER_VERTICAL);
	m_chkSky = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	m_chkSky->SetValue(cfg.m_GameDetail.m_Sky);
	m_chkSky->SetToolTip("Turns the sky on or off. Can be changed in-game.");
	grid->Add(m_chkSky, 0);

	// ── Reflections ───────────────────────────────────────────────────────────
	grid->Add(new wxStaticText(this, wxID_ANY, "Reflections On:"),
		0, wxALIGN_CENTER_VERTICAL);
	m_chkReflections = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	m_chkReflections->SetValue(cfg.m_GameDetail.m_Reflections);
	m_chkReflections->SetToolTip("Turns the reflections on or off. Can be changed in-game.");
	grid->Add(m_chkReflections, 0);

	// ── Dynamic Lighting ──────────────────────────────────────────────────────
	grid->Add(new wxStaticText(this, wxID_ANY, "Dynamic lighting:"),
		0, wxALIGN_CENTER_VERTICAL);
	m_chkDynamicLighting = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	m_chkDynamicLighting->SetValue(cfg.m_GameDetail.m_DynamicLighting);
	m_chkDynamicLighting->SetToolTip("Turns the dynamic terrain lighting on or off. Can be changed in-game");
	grid->Add(m_chkDynamicLighting, 0);

	// ── Interpolation ─────────────────────────────────────────────────────────
	// interpolationFps: -1 = off (unticked), 0 = the display refresh rate (ticked, blank or 0), else 30 or more
	grid->Add(new wxStaticText(this, wxID_ANY, "Interpolation:"),
		0, wxALIGN_CENTER_VERTICAL);
	auto* interpolationRow = new wxBoxSizer(wxHORIZONTAL);
	const int interpolationFps = cfg.m_GameDetail.m_InterpolationFps;
	m_chkInterpolation = new wxCheckBox(this, wxID_ANY, wxEmptyString);
	m_chkInterpolation->SetValue(interpolationFps >= 0);
	m_chkInterpolation->SetToolTip("Interpolation: Creates extra frames to smooth movement, but delays control input by 15-20 ms.");
	interpolationRow->Add(m_chkInterpolation, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
	m_txtInterpolationFps = new wxTextCtrl(this, wxID_ANY,
		wxString::Format("%d", interpolationFps >= 0 ? interpolationFps : kDefaultInterpolationFps),
		wxDefaultPosition, wxSize(FromDIP(50), -1), 0, wxTextValidator(wxFILTER_DIGITS));
	m_txtInterpolationFps->SetMaxLength(4);
	m_txtInterpolationFps->SetToolTip("Enter \"0\" to use your display refresh rate.");
	m_txtInterpolationFps->Enable(interpolationFps >= 0);
	interpolationRow->Add(m_txtInterpolationFps, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
	interpolationRow->Add(new wxStaticText(this, wxID_ANY, "fps"), 0, wxALIGN_CENTER_VERTICAL);
	grid->Add(interpolationRow, 0);
	m_chkInterpolation->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
		m_txtInterpolationFps->Enable(m_chkInterpolation->GetValue());
		});

	// ── View Distance Scale ───────────────────────────────────────────────────
	grid->Add(new wxStaticText(this, wxID_ANY, "Increase View Distance"),
		0, wxALIGN_CENTER_VERTICAL);
	m_spinViewDistanceScale = new wxSpinCtrl(this, wxID_ANY,
		wxEmptyString, wxDefaultPosition, wxDefaultSize,
		wxSP_ARROW_KEYS, 1, 6, cfg.m_GameDetail.m_ViewDistanceScale);
	m_spinViewDistanceScale->SetToolTip("Increases the view distance (will effect performance). '1' = Original distance, '2' = 2x, up to '6' = 6x (Max)");
	grid->Add(m_spinViewDistanceScale, 0, wxEXPAND);

	// ── Fog Scale ─────────────────────────────────────────────────────────────
	grid->Add(new wxStaticText(this, wxID_ANY, "Fog Scale:"),
		0, wxALIGN_CENTER_VERTICAL);
	m_spinFogScale = new wxSpinCtrlDouble(this, wxID_ANY,
		wxEmptyString, wxDefaultPosition, wxDefaultSize,
		wxSP_ARROW_KEYS, 0.1, 2.0, cfg.m_GameDetail.m_FogScale, 0.1);
	m_spinFogScale->SetDigits(1);
	m_spinFogScale->SetToolTip("Moves the fog (NG renderer). '1.0' = Original, '2.0' = twice as far (up to the view distance), '0.5' = closer");
	grid->Add(m_spinFogScale, 0, wxEXPAND);

	main->Add(grid, 1, wxEXPAND | wxALL, 14);
	main->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 14);

	// ── Renderer ──────────────────────────────────────────────────────────────
	auto* renderRow = new wxBoxSizer(wxHORIZONTAL);
	renderRow->Add(new wxStaticText(this, wxID_ANY, "Renderer:"),
		0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 12);
	m_choiceRender = new wxChoice(this, wxID_ANY);
	m_choiceRender->Append("Hardware");
	m_choiceRender->Append("Software");
	m_choiceRender->SetSelection(cfg.m_Render == "HW" ? RENDER_HARDWARE : RENDER_SOFTWARE);
	m_choiceRender->SetToolTip("Hardware renders with the GPU (Vulkan). Software renders with the CPU.");
	renderRow->Add(m_choiceRender, 1, wxEXPAND);
	main->Add(renderRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 14);

	// ── Hardware Settings button (hardware renderer only) ─────────────────────
	m_btnHardwareSettings = new wxButton(this, wxID_ANY, "Hardware Settings...");
	main->Add(m_btnHardwareSettings, 0, wxALIGN_CENTER | wxLEFT | wxTOP | wxBOTTOM, 10);

	// ── VR Headset button (hardware renderer only) ────────────────────────────
	m_btnVr = new wxButton(this, wxID_ANY, "VR Headset...");
	m_btnVr->SetToolTip("VR headset output through OpenXR, and the eye resolution. Hardware renderer only.");
	main->Add(m_btnVr, 0, wxALIGN_CENTER | wxLEFT | wxBOTTOM, 10);
	m_btnVr->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		VrDialog dlg(this, m_cfg.m_Hardware.m_OpenXR, m_cfg.m_GameDetail.m_MapEntityScale);
		if (dlg.ShowModal() == wxID_OK)
		{
			// Turned on: the map markings and the UI positions it needs (the dialog told the user when it was ticked)
			if (dlg.TurnedOn())
			{
				if (m_cfg.m_GameDetail.m_MapEntityScale < VrDialog::kMapEntityScale)
					m_cfg.m_GameDetail.m_MapEntityScale = VrDialog::kMapEntityScale;
				auto& ui = m_cfg.m_InGameUi;
				ui.m_TopBar.m_MarginY = VrDialog::kUiMarginTop;
				ui.m_SpellIcons.m_MarginY = VrDialog::kUiMarginTop;
				ui.m_SpellMenu.m_Alignment = "center";
				ui.m_SpellMenu.m_MarginX = 0;
				ui.m_SpellMenu.m_MarginY = VrDialog::kSpellMenuMarginBottom;
				MarkChanged();
			}
			m_cfg.m_Hardware.m_OpenXR = dlg.GetSettings();
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
			// One or the other: a VR headset turns Looking Glass off
			if (m_cfg.m_Hardware.m_OpenXR.m_Enabled)
				m_cfg.m_Hardware.m_LookingGlass.m_Enabled = false;
		}
		});

	// ── Looking Glass button (hardware renderer only) ─────────────────────────
	m_btnLookingGlass = new wxButton(this, wxID_ANY, "Looking Glass...");
	m_btnLookingGlass->SetToolTip("Settings for Looking Glass light field displays.");
	main->Add(m_btnLookingGlass, 0, wxALIGN_CENTER | wxLEFT | wxBOTTOM, 10);
	m_btnLookingGlass->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		LookingGlassDialog dlg(this, m_cfg.m_Hardware.m_LookingGlass);
		SetDialogMinSize(dlg, wxSize(455, 460));
		if (dlg.ShowModal() == wxID_OK)
		{
			m_cfg.m_Hardware.m_LookingGlass = dlg.GetSettings();
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
			// One or the other: Looking Glass turns the VR headset off
			if (m_cfg.m_Hardware.m_LookingGlass.m_Enabled)
				m_cfg.m_Hardware.m_OpenXR.m_Enabled = false;
			// Turned on: the view distance and UI margins it needs (the dialog told the user when it was ticked)
			if (dlg.TurnedOn())
			{
				m_spinViewDistanceScale->SetValue(LookingGlassDialog::kViewDistanceScale);
				auto& ui = m_cfg.m_InGameUi;
				for (Config::Settings::UiElement* element : { &ui.m_TopBar, &ui.m_SpellIcons, &ui.m_SpellMenu })
				{
					// a centred element's X margin is its offset from the middle: it stays centred
					if (element->m_Alignment != "center")
						element->m_MarginX = LookingGlassDialog::kUiMargin;
					element->m_MarginY = LookingGlassDialog::kUiMargin;
				}
			}
		}
		});

	// ── Anaglyph 3D button (hardware renderer only) ───────────────────────────
	m_btnAnaglyph = new wxButton(this, wxID_ANY, "Anaglyph 3D...");
	m_btnAnaglyph->SetToolTip("Lens colours for anaglyph (red / cyan glasses) 3D. F11 in game turns it on and off.");
	main->Add(m_btnAnaglyph, 0, wxALIGN_CENTER | wxLEFT | wxBOTTOM, 10);
	m_btnAnaglyph->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		AnaglyphDialog dlg(this, m_cfg.m_Hardware.m_Anaglyph);
		SetDialogMinSize(dlg, wxSize(675, 650));
		if (dlg.ShowModal() == wxID_OK)
		{
			m_cfg.m_Hardware.m_Anaglyph = dlg.GetSettings();
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
		}
		});

	// ── Render Threads button (software renderer only) ────────────────────────
	m_btnRenderThreads = new wxButton(this, wxID_ANY, "Render Threads...");
	main->Add(m_btnRenderThreads, 0, wxALIGN_CENTER | wxLEFT | wxTOP | wxBOTTOM, 10);
	m_choiceRender->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { UpdateRenderButtons(); });
	m_btnHardwareSettings->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		HardwareDialog dlg(this, m_cfg.m_Hardware);
		SetDialogMinSize(dlg, wxSize(286, 170));
		if (dlg.ShowModal() == wxID_OK)
		{
			m_cfg.m_Hardware = dlg.GetSettings();
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
		}
		});
	m_btnRenderThreads->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		ThreadingDialog dlg(this, m_cfg.m_Threading);
		SetDialogMinSize(dlg, wxSize(286, 220));
		if (dlg.ShowModal() == wxID_OK)
		{
			auto threadingSettings = dlg.GetSettings();
			m_cfg.m_Threading.m_IsActive = threadingSettings.m_IsActive;
			m_cfg.m_Threading.m_NumberOfRenderThreads = threadingSettings.m_NumberOfRenderThreads;
			m_cfg.m_Threading.m_AssignToSpecificCores = threadingSettings.m_AssignToSpecificCores;
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
		}
		});

	main->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 14);

	// ── Enhanced Graphics button ──────────────────────────────────────────────
	auto* btnEnhanced = new wxButton(this, wxID_ANY, "Enhanced Graphics...");
	main->Add(btnEnhanced, 0, wxALIGN_CENTER | wxLEFT | wxTOP | wxBOTTOM, 10);
	btnEnhanced->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		GraphicsFoldersDialog dlg(this, m_cfg.m_GameDetail);
		SetDialogMinSize(dlg, wxSize(600, 300));
		if (dlg.ShowModal() == wxID_OK)
		{
			auto folderSettings = dlg.GetFolders();
			m_cfg.m_GameDetail.m_Paths = folderSettings.m_Paths;
			if (dlg.HasChanges()) // Save with nothing changed is no change
				MarkChanged();
		}
		});

	main->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 14);

	// ── OK / Cancel ───────────────────────────────────────────────────────────
	auto* btnSizer = new wxStdDialogButtonSizer();
	auto* btnOK = new wxButton(this, wxID_OK, "OK");
	auto* btnCancel = new wxButton(this, wxID_CANCEL, "Cancel");
	btnOK->SetDefault();
	btnSizer->AddButton(btnOK);
	btnSizer->AddButton(btnCancel);
	btnSizer->Realize();
	main->Add(btnSizer, 0, wxEXPAND | wxALL, 10);

	SetSizer(main);
	btnOK->Bind(wxEVT_BUTTON, &GraphicsDialog::OnOK, this);

	UpdateRenderButtons();
	Fit();
	Centre();
}

void GraphicsDialog::OnOK(wxCommandEvent&)
{
	const int fps = InterpolationFps();
	if (fps > 0 && fps < kMinInterpolationFps)
	{
		wxMessageBox(wxString::Format("Interpolation must be 0 (the display refresh rate) or %d fps or more.",
			kMinInterpolationFps), "Interpolation", wxOK | wxICON_WARNING, this);
		m_txtInterpolationFps->SetFocus();
		m_txtInterpolationFps->SelectAll();
		return;
	}
	EndModal(wxID_OK);
}

int GraphicsDialog::InterpolationFps() const
{
	if (!m_chkInterpolation->GetValue())
		return -1; // off
	long fps = 0;   // blank: the display refresh rate
	const wxString text = m_txtInterpolationFps->GetValue().Trim().Trim(false);
	if (!text.empty() && (!text.ToLong(&fps) || fps < 0))
		fps = 0;
	return static_cast<int>(fps);
}

void GraphicsDialog::UpdateRenderButtons()
{
	bool hardware = m_choiceRender->GetSelection() == RENDER_HARDWARE;
	m_btnHardwareSettings->Show(hardware);
	m_btnLookingGlass->Show(hardware);
	m_btnAnaglyph->Show(hardware);
	m_btnVr->Show(hardware);
	m_btnRenderThreads->Show(!hardware);
	Layout();
}

Config::Settings::Graphics GraphicsDialog::GetSettings() const
{
	Config::Settings::Graphics cfg = m_cfg;

	cfg.m_GameDetail.m_Sky = m_chkSky->GetValue();
	cfg.m_GameDetail.m_Reflections = m_chkReflections->GetValue();
	cfg.m_GameDetail.m_DynamicLighting = m_chkDynamicLighting->GetValue();
	cfg.m_GameDetail.m_InterpolationFps = InterpolationFps();
	cfg.m_GameDetail.m_ViewDistanceScale = m_spinViewDistanceScale->GetValue();
	cfg.m_GameDetail.m_FogScale = static_cast<float>(m_spinFogScale->GetValue());
	cfg.m_Render = m_choiceRender->GetSelection() == RENDER_HARDWARE ? "HW" : "NG";
	// A VR headset (OpenXR) only with the hardware renderer
	if (cfg.m_Render != "HW")
		cfg.m_Hardware.m_OpenXR.m_Enabled = false;

	return cfg;
}
