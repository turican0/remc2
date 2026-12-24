#pragma once
#include "SettingsDialog.h"

SettingsDialog::SettingsDialog(wxWindow* parent, Config* config)
	: wxDialog(parent, wxID_ANY, "Settings", wxDefaultPosition, wxSize(300, 290),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX),
	m_ptrConfig(config)
{
	wxPanel* panel = new wxPanel(this, wxID_ANY);

	auto* btnGame = new wxButton(panel, wxID_ANY, "Game");
	btnGame->SetMinSize(wxSize(-1, 40));
	auto* btnControls = new wxButton(panel, wxID_ANY, "Controls");
	btnControls->SetMinSize(wxSize(-1, 40));
	auto* btnSound = new wxButton(panel, wxID_ANY, "Sound");
	btnSound->SetMinSize(wxSize(-1, 40));
	auto* btnDisplay = new wxButton(panel, wxID_ANY, "Display");
	btnDisplay->SetMinSize(wxSize(-1, 40));
	auto* btnGraphics = new wxButton(panel, wxID_ANY, "Graphics");
	btnGraphics->SetMinSize(wxSize(-1, 40));

	auto* buttonSizer = new wxBoxSizer(wxVERTICAL);
	const auto flags = wxSizerFlags(0).Expand().Border(wxTOP | wxBOTTOM, 4);
	buttonSizer->Add(btnGame, flags);
	buttonSizer->Add(btnControls, flags);
	buttonSizer->Add(btnSound, flags);
	buttonSizer->Add(btnDisplay, flags);
	buttonSizer->Add(btnGraphics, flags);
	buttonSizer->SetMinSize(wxSize(300, -1));

	wxBoxSizer* vSizer = new wxBoxSizer(wxVERTICAL);
	vSizer->Add(buttonSizer, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT, 8));

	wxBoxSizer* outerSizer = new wxBoxSizer(wxVERTICAL);
	outerSizer->AddStretchSpacer(1);
	outerSizer->Add(vSizer, wxSizerFlags(0).Centre());
	outerSizer->AddStretchSpacer(1);

	panel->SetSizer(outerSizer);

	auto* dlgSizer = new wxBoxSizer(wxVERTICAL);
	dlgSizer->Add(panel, wxSizerFlags(1).Expand());
	SetSizer(dlgSizer);

	btnGame->Bind(wxEVT_BUTTON, &SettingsDialog::OnGame, this);
	btnControls->Bind(wxEVT_BUTTON, &SettingsDialog::OnControls, this);
	btnSound->Bind(wxEVT_BUTTON, &SettingsDialog::OnSound, this);
	btnDisplay->Bind(wxEVT_BUTTON, &SettingsDialog::OnDisplay, this);
	btnGraphics->Bind(wxEVT_BUTTON, &SettingsDialog::OnGraphics, this);

	Centre();
}
void SettingsDialog::OnGame(wxCommandEvent&)
{
	auto settings = m_ptrConfig->GetSettingsFromDoc();
	GameDialog dlg(this, settings.m_Game, settings.m_Graphics);
	SetDialogMinSize(dlg, wxSize(300, 520));
	if (dlg.ShowModal() == wxID_OK) {
		m_ptrConfig->SaveGameToDoc(dlg.GetSettings());
		if (dlg.GraphicsChanged()) // the Enhanced / Classic buttons
			m_ptrConfig->SaveGraphicsToDoc(dlg.GetGraphics());
		m_ptrConfig->SaveToFile();
	}
}

void SettingsDialog::OnControls(wxCommandEvent&)
{
	auto settings = m_ptrConfig->GetSettingsFromDoc();
	ControlsDialog dlg(this, settings.m_Controls);
	SetDialogMinSize(dlg, wxSize(666, 950));
	if (dlg.ShowModal() == wxID_OK) {
		m_ptrConfig->SaveControlsToDoc(dlg.GetSettings());
		m_ptrConfig->SaveToFile();
	}
}

void SettingsDialog::OnSound(wxCommandEvent&)
{
	auto settings = m_ptrConfig->GetSettingsFromDoc();
	SoundDialog dlg(this, settings.m_Sound);
	SetDialogMinSize(dlg, wxSize(450, 450));
	if (dlg.ShowModal() == wxID_OK) {
		m_ptrConfig->SaveSoundToDoc(dlg.GetSettings());
		m_ptrConfig->SaveToFile();
	}
}

void SettingsDialog::OnDisplay(wxCommandEvent&)
{
	auto settings = m_ptrConfig->GetSettingsFromDoc();
	DisplayDialog dlg(this, settings.m_Graphics);
	SetDialogMinSize(dlg, wxSize(270, 350));
	if (dlg.ShowModal() == wxID_OK) {
		m_ptrConfig->SaveGraphicsToDoc(dlg.GetSettings());
		m_ptrConfig->SaveToFile();
	}
}

void SettingsDialog::OnGraphics(wxCommandEvent&)
{
	auto settings = m_ptrConfig->GetSettingsFromDoc();
	GraphicsDialog dlg(this, settings.m_Graphics);
	SetDialogMinSize(dlg, wxSize(260, 505));
	if (dlg.ShowModal() == wxID_OK) {
		const auto graphics = dlg.GetSettings();
		m_ptrConfig->SaveGraphicsToDoc(graphics);
		// The VR headset was turned on: the controls for its hand controllers (VrDialog told the user when it was ticked)
		if (graphics.m_Hardware.m_OpenXR.m_Enabled && !settings.m_Graphics.m_Hardware.m_OpenXR.m_Enabled)
		{
			ControlsDialog::SetVrPreset(settings.m_Controls.m_GamePad);
			m_ptrConfig->SaveControlsToDoc(settings.m_Controls);
		}
		m_ptrConfig->SaveToFile();
	}
}