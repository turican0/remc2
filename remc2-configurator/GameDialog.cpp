#include "GameDialog.h"
#include "GameFilesCheck.h"
#include "PathHelpers.h"
#include <wx/checkbox.h>
#include <wx/dirdlg.h>
#include <wx/statbox.h>

GameDialog::GameDialog(wxWindow* parent, const Config::Settings::Game& g, const Config::Settings::Graphics& graphics)
	: SaveCancelDialog(parent, wxID_ANY, "Game Settings",
		wxDefaultPosition, wxSize(300, 585), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX),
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

	m_mc1VolcanoFix = new wxCheckBox(mc1Parent, wxID_ANY, "Fixed volcano crash");
	m_mc1VolcanoFix->SetValue(g.m_Mc1VolcanoFix);
	m_mc1VolcanoFix->SetToolTip("An eruption leaves the balloons and the spells of the wizards alone (the original can remove one of them by mistake, then crash or hang).");
	m_mc1CastleFix = new wxCheckBox(mc1Parent, wxID_ANY, "Fixed duplicate castles");
	m_mc1CastleFix->SetValue(g.m_Mc1CastleFix);
	m_mc1CastleFix->SetToolTip("Of several castle spells in flight only the first to land makes a castle (the original can make more castles for one wizard).");
	m_mc1DeadWizardManaFix = new wxCheckBox(mc1Parent, wxID_ANY, "Fixed mana of dead wizards");
	m_mc1DeadWizardManaFix->SetValue(g.m_Mc1DeadWizardManaFix);
	m_mc1DeadWizardManaFix->SetToolTip("The mana balls do not stay with the removed mana of a dead wizard (in the original a new spell can get their mana as its cost).");

	m_mc1FarActive = new wxCheckBox(mc1Parent, wxID_ANY, "Far mana balls and creatures move");
	m_mc1FarActive->SetValue(g.m_Mc1FarActive);
	m_mc1FarActive->SetToolTip("The mana balls fall and roll everywhere and the creatures move as far as the view reaches (the original freezes them 24 tiles away). Not while recording for DOSBox.");
	m_mc1FarReflections = new wxCheckBox(mc1Parent, wxID_ANY, "Reflections from high up");
	m_mc1FarReflections->SetValue(g.m_Mc1FarReflections);
	m_mc1FarReflections->SetToolTip("The water reflects also from high up (the original switches the reflection off over the height 4096).");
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
	mc1Box->Add(entityRow, innerFlags);
	mc1Box->Add(m_mc1SpellMenu, innerFlags);
	mc1Box->Add(m_mc1FollowFix, innerFlags);
	mc1Box->Add(m_mc1VolcanoFix, innerFlags);
	mc1Box->Add(m_mc1CastleFix, innerFlags);
	mc1Box->Add(m_mc1DeadWizardManaFix, innerFlags);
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

// Enhanced: 1920 x 1080 at UI scale 2x, the hardware renderer, the graphics folders the installer enables (those set
// and with files), 4x view distance and the Magic Carpet 1 options on. Classic: 640 x 480 at UI scale 1x, the software
// renderer, those graphics folders off, the original view distance and the options off. Both turn off the castle
// flags at the map edge and reset the UI alignment. Saved with the game settings
void GameDialog::ApplyPreset(bool enhanced)
{
	m_mc1EntityLimit->SetValue(enhanced ? 32767 : 1000);
	m_mc1MapEdgeFlags->SetValue(false); // off in both
	for (wxCheckBox* option : { m_mc1SpellMenu, m_mc1FollowFix, m_mc1VolcanoFix, m_mc1CastleFix,
		m_mc1DeadWizardManaFix, m_mc1FarActive, m_mc1FarReflections,
		m_mc1MapDiscs, m_mc1ContinuousManaBars })
		option->SetValue(enhanced);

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
	g.m_MaxGameFps = m_maxGameFps->GetValue();
	g.m_MenuFps = m_menuFps->GetValue();
	g.m_SkipIntro = m_skipIntro->GetValue();
	g.m_Mc1EntityLimit = m_mc1EntityLimit->GetValue();
	g.m_Mc1SpellMenu = m_mc1SpellMenu->GetValue();
	g.m_Mc1FollowFix = m_mc1FollowFix->GetValue();
	g.m_Mc1VolcanoFix = m_mc1VolcanoFix->GetValue();
	g.m_Mc1CastleFix = m_mc1CastleFix->GetValue();
	g.m_Mc1DeadWizardManaFix = m_mc1DeadWizardManaFix->GetValue();
	g.m_Mc1FarActive = m_mc1FarActive->GetValue();
	g.m_Mc1FarReflections = m_mc1FarReflections->GetValue();
	g.m_Mc1MapEdgeFlags = m_mc1MapEdgeFlags->GetValue();
	g.m_Mc1MapDiscs = m_mc1MapDiscs->GetValue();
	g.m_Mc1ContinuousManaBars = m_mc1ContinuousManaBars->GetValue();
	return g;
}