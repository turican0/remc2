#include "GameDialog.h"
#include "GameFilesCheck.h"
#include "PathHelpers.h"
#include <wx/checkbox.h>
#include <wx/dirdlg.h>
#include <wx/statbox.h>

GameDialog::GameDialog(wxWindow* parent, const Config::Settings::Game& g, const Config::Settings::Graphics& graphics)
	: SaveCancelDialog(parent, wxID_ANY, "Game Settings",
		wxDefaultPosition, wxSize(300, 520), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX),
	m_graphics(graphics)
{
	wxPanel* panel = new wxPanel(this, wxID_ANY);

	// ── Enhanced / Classic presets ───────────────────────────────────────────
	auto* btnEnhanced = new wxButton(panel, wxID_ANY, "Enhanced");
	btnEnhanced->SetMinSize(wxSize(-1, 40));
	btnEnhanced->SetToolTip("The games as you remember them, not as they actually were. HD, longer draw distance, fixed render issues and a larger entity limit.");
	btnEnhanced->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ApplyPreset(true); });
	auto* btnClassic = new wxButton(panel, wxID_ANY, "Classic");
	btnClassic->SetMinSize(wxSize(-1, 40));
	btnClassic->SetToolTip("The game as it actually was. VGA, release bugs and stability issues. A 1000 entity limit.");
	btnClassic->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ApplyPreset(false); });
	wxBoxSizer* presetRow = new wxBoxSizer(wxHORIZONTAL);
	presetRow->Add(btnEnhanced, wxSizerFlags(1).Expand().Border(wxRIGHT, 6));
	presetRow->Add(btnClassic, wxSizerFlags(1).Expand());

	// ── Language row ─────────────────────────────────────────────────────────
	auto* languageLabel = new wxStaticText(panel, wxID_ANY, "Language:");
	m_previousLanguage = g.m_Language;
	m_language = new wxChoice(panel, wxID_ANY);
	m_language->Append("Ask in the game");
	m_language->SetSelection(0);
	for (const GameLanguage& language : GameLanguages)
	{
		m_language->Append(language.m_Name);
		if (g.m_Language == language.m_Code)
			m_language->SetSelection((int)m_language->GetCount() - 1);
	}
	m_language->SetToolTip("The language of all the games (Magic Carpet 2, Magic Carpet 1 and Hidden Worlds). The same setting as the language screens in the games.");
	wxBoxSizer* languageRow = new wxBoxSizer(wxHORIZONTAL);
	languageRow->Add(languageLabel, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	languageRow->Add(m_language, wxSizerFlags(0));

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

	// ── Magic Carpet 2 group: its maps ───────────────────────────────────────
	auto* mc2Box = new wxStaticBoxSizer(wxVERTICAL, panel, "Magic Carpet 2 and its DLC");
	wxStaticBox* mc2Parent = mc2Box->GetStaticBox();
	m_mc2LargeMapScreen = new wxCheckBox(mc2Parent, wxID_ANY, "Large map screen");
	m_mc2LargeMapScreen->SetValue(g.m_Mc2LargeMapScreen);
	m_mc2LargeMapScreen->SetToolTip("The map over the whole height of the screen, the view of the world in the rest of the width (not at 320x200 and 640x480).");
	m_mc2MapDiscs = new wxCheckBox(mc2Parent, wxID_ANY, "Round map dots");
	m_mc2MapDiscs->SetValue(g.m_Mc2MapDiscs);
	m_mc2MapDiscs->SetToolTip("The dots of the map as discs growing with the UI scale (else squares).");
	m_mc2MapEdgeFlags = new wxCheckBox(mc2Parent, wxID_ANY, "Castle flags at the map edge");
	m_mc2MapEdgeFlags->SetValue(g.m_Mc2MapEdgeFlags);
	m_mc2MapEdgeFlags->SetToolTip("The castles out of the map shown by their flags at its edge, towards them.");
	for (wxCheckBox* option : { m_mc2LargeMapScreen, m_mc2MapDiscs, m_mc2MapEdgeFlags })
		mc2Box->Add(option, wxSizerFlags(0).Expand().Border(wxALL, 6));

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
	m_mc1ContinuousManaBars = new wxCheckBox(mc1Parent, wxID_ANY, "Continuous mana bars");
	m_mc1ContinuousManaBars->SetValue(g.m_Mc1ContinuousManaBars);
	m_mc1ContinuousManaBars->SetToolTip("Shows spell mana bars using solid bars the same as Magic Carpet 2");

	const wxSizerFlags innerFlags = wxSizerFlags(0).Expand().Border(wxALL, 6);
	mc1Box->Add(modeRow, innerFlags);
	mc1Box->Add(entityRow, innerFlags);
	mc1Box->Add(m_mc1SpellMenu, innerFlags);
	mc1Box->Add(m_mc1FollowFix, innerFlags);
	mc1Box->Add(m_mc1FarActive, innerFlags);
	mc1Box->Add(m_mc1FarReflections, innerFlags);
	mc1Box->Add(m_mc1MapEdgeFlags, innerFlags);
	mc1Box->Add(m_mc1MapDiscs, innerFlags);
	mc1Box->Add(m_mc1ContinuousManaBars, innerFlags);

	// ── OK / Cancel ──────────────────────────────────────────────────────────
	wxStdDialogButtonSizer* btnSizer = new wxStdDialogButtonSizer();
	btnSizer->AddButton(new wxButton(panel, wxID_OK));
	btnSizer->AddButton(new wxButton(panel, wxID_CANCEL));
	btnSizer->Realize();

	// ── Main sizer ───────────────────────────────────────────────────────────
	const wxSizerFlags rowFlags = wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12);
	wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
	mainSizer->Add(presetRow, rowFlags);
	mainSizer->Add(languageRow, rowFlags);
	mainSizer->Add(maxRow, rowFlags);
	mainSizer->Add(menuFpsRow, rowFlags);
	mainSizer->Add(m_skipIntro, wxSizerFlags(0).Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(mc2Box, rowFlags);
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

// Enhanced: 1920 x 1080 at UI scale 2x, the hardware renderer, the graphics folders the installer enables (those set
// and with files), 4x view distance and the Magic Carpet 1 options on. Classic: 640 x 480 at UI scale 1x, the software
// renderer, those graphics folders off, the original view distance and the options off. Both turn off the castle
// flags at the map edge and reset the UI alignment. Saved with the game settings
void GameDialog::ApplyPreset(bool enhanced)
{
	m_mc1Mode->SetSelection(enhanced ? 0 : 1);
	m_mc1EntityLimit->SetValue(enhanced ? 32767 : 1000);
	m_mc1MapEdgeFlags->SetValue(false); // off in both
	for (wxCheckBox* option : { m_mc1SpellMenu, m_mc1FollowFix, m_mc1FarActive, m_mc1FarReflections,
		m_mc1MapDiscs, m_mc1ContinuousManaBars })
		option->SetValue(enhanced);
	if (!enhanced)
	{
		for (wxCheckBox* option : { m_mc2LargeMapScreen, m_mc2MapDiscs, m_mc2MapEdgeFlags })
			option->SetValue(false);
	}

	const int width = enhanced ? 1920 : 640;
	const int height = enhanced ? 1080 : 480;
	m_graphics.m_WindowResWidth = width;
	m_graphics.m_WindowResHeight = height;
	m_graphics.m_GameDetail.m_GameResWidth = width;
	m_graphics.m_GameDetail.m_GameResHeight = height;
	m_graphics.m_GameDetail.m_GameUiScale = enhanced ? 2 : 1;
	m_graphics.m_Render = enhanced ? "HW" : "NG";
	m_graphics.m_GameDetail.m_ViewDistanceScale = enhanced ? 4 : 1;
	m_graphics.m_InGameUi = Config::Settings::InGameUi();
	// the enhanced graphics folders the installer enables (HIGHTEX, FIXEDMENUGRAPHICS, FIXEDTMAPS, EXTENDEDFONTS,
	// MC1HIGHTEX, MC1FIXEDMENUGRAPHICS): on in Enhanced where the folder is set and has files, off in Classic (only
	// those that are on); no entry added
	using GameName = Config::Settings::GameName;
	using PathKey = Config::Settings::PathKey;
	Config::Settings::Paths& paths = m_graphics.m_GameDetail.m_Paths;
	auto setFolder = [&paths, enhanced](const char* game, const char* key) {
		if (enhanced ? GameFilesCheck::HasFiles(paths.Get(game, key)) : paths.IsEnabled(game, key))
			paths.SetEnabled(game, key, enhanced);
	};
	for (const char* game : { GameName::MagicCarpet, GameName::HiddenWorlds })
	{
		setFolder(game, PathKey::HighResGraphicsFolder);
		setFolder(game, PathKey::FixedMenuGraphicsFolder);
	}
	for (const char* key : { PathKey::HighResGraphicsFolder, PathKey::FixedMenuGraphicsFolder, PathKey::FixedTmapsFolder,
		PathKey::ExtendedFontsFolder })
		setFolder(GameName::MagicCarpet2, key);
	m_graphicsChanged = true;
	MarkChanged(); // the graphics are not in the controls
}

Config::Settings::Game GameDialog::GetSettings() const
{
	Config::Settings::Game g;
	const int language = m_language->GetSelection();
	g.m_Language = language > 0 ? GameLanguages[language - 1].m_Code : m_previousLanguage.empty() ? "" : AskGameLanguage;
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
	g.m_Mc1ContinuousManaBars = m_mc1ContinuousManaBars->GetValue();
	g.m_Mc2LargeMapScreen = m_mc2LargeMapScreen->GetValue();
	g.m_Mc2MapDiscs = m_mc2MapDiscs->GetValue();
	g.m_Mc2MapEdgeFlags = m_mc2MapEdgeFlags->GetValue();
	return g;
}