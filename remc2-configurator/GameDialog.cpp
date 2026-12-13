#include "GameDialog.h"
#include "PathHelpers.h"
#include <wx/checkbox.h>
#include <wx/dirdlg.h>
#include <wx/statbox.h>

GameDialog::GameDialog(wxWindow* parent, const Config::Settings::Game& g)
	: SaveCancelDialog(parent, wxID_ANY, "Game Settings",
		wxDefaultPosition, wxSize(300, 300), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX)
{
	wxPanel* panel = new wxPanel(this, wxID_ANY);

	// ── Max Game FPS row ─────────────────────────────────────────────────────
	auto* maxGameLabel = new wxStaticText(panel, wxID_ANY, "Game Frames per Second (20 default):");
	m_maxGameFps = new wxSpinCtrl(panel, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize,
		wxSP_ARROW_KEYS, 0, 340, g.m_MaxGameFps);
	m_maxGameFps->SetToolTip("Frames Per Second in the game for all the games (Magic Carpet 2, Magic Carpet 1 and Hidden Worlds). Locks the frame rate. Set to 0 to unlock.");
	wxBoxSizer* maxRow = new wxBoxSizer(wxHORIZONTAL);
	maxRow->Add(maxGameLabel, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	maxRow->Add(m_maxGameFps, wxSizerFlags(0));

	// ── Menu FPS row ─────────────────────────────────────────────────────────
	auto* menuFpsLabel = new wxStaticText(panel, wxID_ANY, "Menu Frames per Second (30 default):");
	m_menuFps = new wxSpinCtrl(panel, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize,
		wxSP_ARROW_KEYS, 0, 255, g.m_MenuFps);
	m_menuFps->SetToolTip("Frames Per Second in the menus of both games (also the pause menu of Magic Carpet 1). Set to 0 to unlock.");
	wxBoxSizer* menuFpsRow = new wxBoxSizer(wxHORIZONTAL);
	menuFpsRow->Add(menuFpsLabel, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	menuFpsRow->Add(m_menuFps, wxSizerFlags(0));

	// ── Skip Intro checkbox ──────────────────────────────────────────────────
	m_skipIntro = new wxCheckBox(panel, wxID_ANY, "Skip Intro");
	m_skipIntro->SetValue(g.m_SkipIntro);
	m_skipIntro->SetToolTip("Skip the intro sequence on startup.");

	// ── Magic Carpet 1 group: its options (also Hidden Worlds) ───────────────
	auto* mc1Box = new wxStaticBoxSizer(wxVERTICAL, panel, "Magic Carpet 1 and Hidden Worlds");
	wxStaticBox* mc1Parent = mc1Box->GetStaticBox();

	auto* entityLabel = new wxStaticText(mc1Parent, wxID_ANY, "Entities (1000 original):");
	m_mc1EntityLimit = new wxSpinCtrl(mc1Parent, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize,
		wxSP_ARROW_KEYS, 1000, 32767, g.m_Mc1EntityLimit);
	m_mc1EntityLimit->SetToolTip("Entities of Magic Carpet 1 and Hidden Worlds: 1000 as the original, more for big levels.");
	wxBoxSizer* entityRow = new wxBoxSizer(wxHORIZONTAL);
	entityRow->Add(entityLabel, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	entityRow->Add(m_mc1EntityLimit, wxSizerFlags(0));

	m_mc1SpellMenu = new wxCheckBox(mc1Parent, wxID_ANY, "Spell Menu (Ctrl)");
	m_mc1SpellMenu->SetValue(g.m_Mc1SpellMenu);
	m_mc1SpellMenu->SetToolTip("Magic Carpet 1 and Hidden Worlds: holding Ctrl in flight shows a spell menu");

	m_mc1FollowFix = new wxCheckBox(mc1Parent, wxID_ANY, "Fixed creature chains");
	m_mc1FollowFix->SetValue(g.m_Mc1FollowFix);
	m_mc1FollowFix->SetToolTip("Far dragon segments stay behind each other (the original stretches or collapses the chain); a creature of a dead leader goes alone (the original can freeze a puff of smoke).");

	auto* modeLabel = new wxStaticText(mc1Parent, wxID_ANY, "Mode:");
	const wxString modes[] = { "Enhanced", "Classic" };
	m_mc1Mode = new wxChoice(mc1Parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, 2, modes);
	m_mc1Mode->SetSelection(g.m_Mc1Enhanced ? 0 : 1);
	m_mc1Mode->SetToolTip("Enhanced: the creatures and the mana balls move as far as the view reaches, the entities, the view distance and the reflections by the settings. Classic: the limits of the original (24 tiles, 1000 entities, its view distance and reflections), the fixes and the UI of the port kept.");
	wxBoxSizer* modeRow = new wxBoxSizer(wxHORIZONTAL);
	modeRow->Add(modeLabel, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	modeRow->Add(m_mc1Mode, wxSizerFlags(0));

	m_mc1FarActive = new wxCheckBox(mc1Parent, wxID_ANY, "Far mana balls and creatures move");
	m_mc1FarActive->SetValue(g.m_Mc1FarActive);
	m_mc1FarActive->SetToolTip("Enhanced: the mana balls fall and roll everywhere and the creatures move as far as the view reaches (the original freezes them 24 tiles away). Not while recording for DOSBox.");
	m_mc1FarReflections = new wxCheckBox(mc1Parent, wxID_ANY, "Reflections from high up");
	m_mc1FarReflections->SetValue(g.m_Mc1FarReflections);
	m_mc1FarReflections->SetToolTip("Enhanced: the water reflects also from high up (the original switches the reflection off over the height 4096).");
	m_mc1MapEdgeFlags = new wxCheckBox(mc1Parent, wxID_ANY, "Castle flags at the map edge");
	m_mc1MapEdgeFlags->SetValue(g.m_Mc1MapEdgeFlags);
	m_mc1MapEdgeFlags->SetToolTip("The castles out of the map shown by their flags at its edge, towards them.");
	m_mc1MapDiscs = new wxCheckBox(mc1Parent, wxID_ANY, "Round map dots");
	m_mc1MapDiscs->SetValue(g.m_Mc1MapDiscs);
	m_mc1MapDiscs->SetToolTip("The dots of the map as a cross of 5 pixels at 640x480 and discs at higher resolutions (else squares).");
	m_mc1LargeMapScreen = new wxCheckBox(mc1Parent, wxID_ANY, "Large map screen");
	m_mc1LargeMapScreen->SetValue(g.m_Mc1LargeMapScreen);
	m_mc1LargeMapScreen->SetToolTip("Over 640x480 the map screen has the map down to the bottom and a bigger spells table, the view of the world smaller.");

	const wxSizerFlags innerFlags = wxSizerFlags(0).Expand().Border(wxALL, 6);
	mc1Box->Add(modeRow, innerFlags);
	mc1Box->Add(entityRow, innerFlags);
	mc1Box->Add(m_mc1SpellMenu, innerFlags);
	mc1Box->Add(m_mc1FollowFix, innerFlags);
	mc1Box->Add(m_mc1FarActive, innerFlags);
	mc1Box->Add(m_mc1FarReflections, innerFlags);
	mc1Box->Add(m_mc1MapEdgeFlags, innerFlags);
	mc1Box->Add(m_mc1MapDiscs, innerFlags);
	mc1Box->Add(m_mc1LargeMapScreen, innerFlags);

	// ── OK / Cancel ──────────────────────────────────────────────────────────
	wxStdDialogButtonSizer* btnSizer = new wxStdDialogButtonSizer();
	btnSizer->AddButton(new wxButton(panel, wxID_OK));
	btnSizer->AddButton(new wxButton(panel, wxID_CANCEL));
	btnSizer->Realize();

	// ── Main sizer ───────────────────────────────────────────────────────────
	const wxSizerFlags rowFlags = wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12);
	wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
	mainSizer->Add(maxRow, rowFlags);
	mainSizer->Add(menuFpsRow, rowFlags);
	mainSizer->Add(m_skipIntro, wxSizerFlags(0).Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(mc1Box, rowFlags);
	mainSizer->AddStretchSpacer(1);
	mainSizer->Add(btnSizer, wxSizerFlags(0).Expand().Border(wxALL, 8));
	panel->SetSizer(mainSizer);

	wxBoxSizer* dialogSizer = new wxBoxSizer(wxVERTICAL);
	dialogSizer->Add(panel, wxSizerFlags(1).Expand());
	SetSizer(dialogSizer);
	dialogSizer->SetSizeHints(this); // the rows added (menu FPS, MC1) fit
	Centre();
}

Config::Settings::Game GameDialog::GetSettings() const
{
	Config::Settings::Game g;
	g.m_MaxGameFps = m_maxGameFps->GetValue();
	g.m_MenuFps = m_menuFps->GetValue();
	g.m_SkipIntro = m_skipIntro->GetValue();
	g.m_Mc1EntityLimit = m_mc1EntityLimit->GetValue();
	g.m_Mc1SpellMenu = m_mc1SpellMenu->GetValue();
	g.m_Mc1FollowFix = m_mc1FollowFix->GetValue();
	g.m_Mc1Enhanced = m_mc1Mode->GetSelection() != 1;
	g.m_Mc1FarActive = m_mc1FarActive->GetValue();
	g.m_Mc1FarReflections = m_mc1FarReflections->GetValue();
	g.m_Mc1MapEdgeFlags = m_mc1MapEdgeFlags->GetValue();
	g.m_Mc1MapDiscs = m_mc1MapDiscs->GetValue();
	g.m_Mc1LargeMapScreen = m_mc1LargeMapScreen->GetValue();
	return g;
}