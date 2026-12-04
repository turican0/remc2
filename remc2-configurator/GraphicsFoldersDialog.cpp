#include "GraphicsFoldersDialog.h"
#include "PathHelpers.h"

const char* const GraphicsFoldersDialog::kGameNames[kGameCount] = {
	Config::Settings::GameName::MagicCarpet,
	Config::Settings::GameName::HiddenWorlds,
	Config::Settings::GameName::MagicCarpet2
};
const char* const GraphicsFoldersDialog::kGameLabels[kGameCount] = { "Magic Carpet 1", "Hidden Worlds", "Magic Carpet 2" };

GraphicsFoldersDialog::GraphicsFoldersDialog(wxWindow* parent, const Config::Settings::GameDetail& d)
	: SaveCancelDialog(parent, wxID_ANY, "Select Graphics Files Folders", wxDefaultPosition, wxSize(600, 300),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX), m_paths(d.m_Paths), m_uses(d.m_Uses), m_initialDetail(d)
{
	wxPanel* panel = new wxPanel(this, wxID_ANY);
	m_panel = panel;

	// ── Game selection ────────────────────────────────────────────────────────
	wxArrayString gameLabels;
	for (const char* label : kGameLabels)
		gameLabels.Add(label);
	m_gameChoice = new wxChoice(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, gameLabels);
	m_gameChoice->SetSelection(m_currentGame);
	wxBoxSizer* gameRow = new wxBoxSizer(wxHORIZONTAL);
	gameRow->Add(new wxStaticText(panel, wxID_ANY, "Game:"), wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	gameRow->Add(m_gameChoice, wxSizerFlags(0).CentreVertical());

	wxBoxSizer* row1 = MakeFolderRow(panel,
		"High Resolution Graphics Folder:",
		m_chkHighRes, ID_CHK_GRAPHICS,
		m_graphicsFolderCtrl,
		m_btnGraphicsBrowse, ID_BTN_GRAPHICS_BROWSE);

	wxBoxSizer* row2 = MakeFolderRow(panel,
		"Fixed Menu Graphics Folder:",
		m_chkFixedMenu, ID_CHK_FIX_MENU,
		m_menuFolderCtrl,
		m_btnMenuBrowse, ID_BTN_FIX_MENU_BROWSE);

	m_rowTmaps = MakeFolderRow(panel,
		"Fixed Tmaps Folder:",
		m_chkFixedTmaps, ID_CHK_FIX_TMAPS,
		m_tmapsFolderCtrl,
		m_btnTmapsBrowse, ID_BTN_FIX_TMAPS_BROWSE);

	m_rowFonts = MakeFolderRow(panel,
		"Extended Fonts Folder:",
		m_chkFonts, ID_CHK_FONTS,
		m_fontFolderCtrl,
		m_btnFontsBrowse, ID_BTN_FONTS_BROWSE);

	// ── Populate m_rows for unified handlers ─────────────────────────────────
	m_rows[0] = { m_chkHighRes,    m_graphicsFolderCtrl, m_btnGraphicsBrowse, "Select folder with the High Resolution graphics files" };
	m_rows[1] = { m_chkFixedMenu,  m_menuFolderCtrl,     m_btnMenuBrowse,     "Select folder for fixed menu files" };
	m_rows[2] = { m_chkFixedTmaps, m_tmapsFolderCtrl,    m_btnTmapsBrowse,    "Select folder with the fixed tmap files" };
	m_rows[3] = { m_chkFonts,      m_fontFolderCtrl,     m_btnFontsBrowse,    "Select folder with the extended font files" };

	// ── Initial values ────────────────────────────────────────────────────────
	// the check boxes and the folders are per game (LoadGame)
	m_graphicsFolderCtrl->SetToolTip("Path to High Resolution Graphics");

	m_menuFolderCtrl->SetToolTip("Path to the fixed menu Graphics");

	m_tmapsFolderCtrl->SetToolTip("Path to the fixed tmaps");

	m_fontFolderCtrl->SetToolTip("Path to the extended Fonts");

	// ── Sync enabled state with checkbox values ───────────────────────────────
	for (auto& row : m_rows)
	{
		row.ctrl->Enable(row.chk->GetValue());
		row.btn->Enable(row.chk->GetValue());
	}

	// ── OK / Cancel ───────────────────────────────────────────────────────────
	wxStdDialogButtonSizer* btnSizer = new wxStdDialogButtonSizer();
	btnSizer->AddButton(new wxButton(panel, wxID_OK));
	btnSizer->AddButton(new wxButton(panel, wxID_CANCEL));
	btnSizer->Realize();

	// ── Main sizer ────────────────────────────────────────────────────────────
	wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
	m_mainSizer = mainSizer;
	mainSizer->Add(gameRow, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(row1, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(row2, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(m_rowTmaps, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->Add(m_rowFonts, wxSizerFlags(0).Expand().Border(wxLEFT | wxRIGHT | wxTOP, 12));
	mainSizer->AddStretchSpacer(1);
	mainSizer->Add(btnSizer, wxSizerFlags(0).Expand().Border(wxALL, 8));

	panel->SetSizer(mainSizer);
	LoadGame(m_currentGame);

	wxBoxSizer* dialogSizer = new wxBoxSizer(wxVERTICAL);
	dialogSizer->Add(panel, wxSizerFlags(1).Expand());
	SetSizer(dialogSizer);

	// ── Event bindings ────────────────────────────────────────────────────────
	Bind(wxEVT_BUTTON, &GraphicsFoldersDialog::OnBrowse, this, ID_BTN_GRAPHICS_BROWSE, ID_BTN_FONTS_BROWSE);
	Bind(wxEVT_CHECKBOX, &GraphicsFoldersDialog::OnCheckChanged, this, ID_CHK_GRAPHICS, ID_CHK_FONTS);
	m_gameChoice->Bind(wxEVT_CHOICE, &GraphicsFoldersDialog::OnGameChanged, this);
	IgnoreChanges(m_gameChoice); // only picks the game shown

	Centre();
}

wxBoxSizer* GraphicsFoldersDialog::MakeFolderRow(wxPanel* panel, const wxString& labelText,
	wxCheckBox*& outChk, int chkId,
	wxTextCtrl*& outCtrl,
	wxButton*& outBtn, int browseId)
{
	outChk = new wxCheckBox(panel, chkId, wxEmptyString);
	auto* label = new wxStaticText(panel, wxID_ANY, labelText);
	outCtrl = new wxTextCtrl(panel, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize);
	outBtn = new wxButton(panel, browseId, "Browse...");

	wxBoxSizer* row = new wxBoxSizer(wxHORIZONTAL);
	row->Add(outChk, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	row->Add(label, wxSizerFlags(0).CentreVertical().Border(wxRIGHT, 6));
	row->Add(outCtrl, wxSizerFlags(1).Expand().Border(wxRIGHT, 6));
	row->Add(outBtn, wxSizerFlags(0).CentreVertical());
	return row;
}

void GraphicsFoldersDialog::OnBrowse(wxCommandEvent& evt)
{
	FolderRow& row = m_rows[evt.GetId() - ID_BTN_GRAPHICS_BROWSE];
	wxDirDialog dlg(this, row.prompt, row.ctrl->GetValue(),
		wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
	if (dlg.ShowModal() == wxID_OK)
		row.ctrl->SetValue(ToRelative(dlg.GetPath()));
}

void GraphicsFoldersDialog::OnCheckChanged(wxCommandEvent& evt)
{
	FolderRow& row = m_rows[evt.GetId() - ID_CHK_GRAPHICS];
	const bool ena = evt.IsChecked();
	row.ctrl->Enable(ena);
	row.btn->Enable(ena);
}

Config::Settings::GameDetail GraphicsFoldersDialog::GetFolders() const
{
	Config::Settings::GameDetail d = m_initialDetail;
	d.m_Paths = m_paths;
	d.m_Uses = m_uses;
	StoreGame(d.m_Paths, d.m_Uses, m_currentGame); // the game shown: its fields may not be stored yet
	return d;
}

void GraphicsFoldersDialog::OnGameChanged(wxCommandEvent& evt)
{
	const int game = evt.GetSelection();
	if (game < 0 || game >= kGameCount || game == m_currentGame)
		return;
	NoteShownChanges(); // the controls are about to show the other game
	StoreGame(m_paths, m_uses, m_currentGame);
	m_currentGame = game;
	LoadGame(game);
	SnapshotShown();
}

void GraphicsFoldersDialog::LoadGame(int game)
{
	const char* name = kGameNames[game];
	const Config::Settings::Uses uses = m_uses.Get(name);
	m_chkHighRes->SetValue(uses.m_HighResGraphics);
	m_chkFixedMenu->SetValue(uses.m_FixedMenuGraphics);
	m_chkFixedTmaps->SetValue(uses.m_FixedTmaps);
	m_chkFonts->SetValue(uses.m_ExtendedFonts);
	for (auto& row : m_rows)
	{
		row.ctrl->Enable(row.chk->GetValue());
		row.btn->Enable(row.chk->GetValue());
	}

	m_graphicsFolderCtrl->SetValue(m_paths.Get(name, Config::Settings::PathKey::HighResGraphicsFolder));
	m_menuFolderCtrl->SetValue(m_paths.Get(name, Config::Settings::PathKey::FixedMenuGraphicsFolder));
	m_tmapsFolderCtrl->SetValue(m_paths.Get(name, Config::Settings::PathKey::FixedTmapsFolder));
	m_fontFolderCtrl->SetValue(m_paths.Get(name, Config::Settings::PathKey::ExtendedFontsFolder));

	// Magic Carpet 1 / Hidden Worlds have no fixed tmaps or extended fonts
	const bool allFolders = game == kMagicCarpet2;
	m_mainSizer->Show(m_rowTmaps, allFolders, true);
	m_mainSizer->Show(m_rowFonts, allFolders, true);
	m_panel->Layout();
}

void GraphicsFoldersDialog::StoreGame(Config::Settings::Paths& paths, Config::Settings::UsesList& usesList, int game) const
{
	// MC1 / HW keep the fixed tmaps and extended fonts they had (their rows are hidden)
	Config::Settings::Uses uses = usesList.Get(kGameNames[game]);
	uses.m_HighResGraphics = m_chkHighRes->GetValue();
	uses.m_FixedMenuGraphics = m_chkFixedMenu->GetValue();
	if (game == kMagicCarpet2)
	{
		uses.m_FixedTmaps = m_chkFixedTmaps->GetValue();
		uses.m_ExtendedFonts = m_chkFonts->GetValue();
	}
	usesList.Set(kGameNames[game], uses);

	SetPath(paths, game, Config::Settings::PathKey::HighResGraphicsFolder, m_graphicsFolderCtrl->GetValue());
	SetPath(paths, game, Config::Settings::PathKey::FixedMenuGraphicsFolder, m_menuFolderCtrl->GetValue());
	if (game == kMagicCarpet2)
	{
		SetPath(paths, game, Config::Settings::PathKey::FixedTmapsFolder, m_tmapsFolderCtrl->GetValue());
		SetPath(paths, game, Config::Settings::PathKey::ExtendedFontsFolder, m_fontFolderCtrl->GetValue());
	}
}

// an empty folder is only written when the game already has the key, so a config gets no empty entries it did not have
void GraphicsFoldersDialog::SetPath(Config::Settings::Paths& paths, int game, const char* key, const wxString& value)
{
	const std::string folder = value.ToStdString();
	if (!folder.empty() || paths.Has(kGameNames[game], key))
		paths.Set(kGameNames[game], key, folder);
}