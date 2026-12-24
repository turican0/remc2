#pragma once
#include <wx/wx.h>
#include <wx/spinctrl.h>
#include <wx/clrpicker.h>
#include <wx/grid.h>
#include <wx/weakref.h>
#include <algorithm>
#include <utility>
#include <vector>

// A settings dialog with Save and Cancel: its OK button (wxID_OK) is labelled "Save", and Cancel, Escape and the
// close box [x] (which wxDialog turns into a Cancel click) ask before they throw away changes.
// A change is a control whose value differs from when the dialog was shown (ShowModal), so values set while it
// is built do not count, and an edit put back as it was is no change. What the controls do not show (a nested
// dialog accepted with Save, a value kept in a member) the dialog marks with MarkChanged().
class SaveCancelDialog : public wxDialog
{
public:
	SaveCancelDialog(wxWindow* parent, wxWindowID id, const wxString& title,
		const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize,
		long style = wxDEFAULT_DIALOG_STYLE)
		: wxDialog(parent, id, title, pos, size, style)
	{
		Bind(wxEVT_BUTTON, &SaveCancelDialog::OnCancelButton, this, wxID_CANCEL);
	}

	int ShowModal() override
	{
		if (auto* ok = wxDynamicCast(FindWindow(wxID_OK), wxButton))
			ok->SetLabel("&Save");
		m_changed = false;
		TakeSnapshot();
		return wxDialog::ShowModal();
	}

	void MarkChanged() { m_changed = true; }

	bool HasChanges() const { return m_changed || ControlsChanged(); }

protected:
	// a control that only picks what is shown (e.g. the game of a per-game dialog), not a setting
	void IgnoreChanges(wxWindow* window) { m_ignored.push_back(window); }

	// for a dialog that shows one of several sets of values in the same controls (e.g. one game at a time):
	// call before the controls are loaded with another set (keeps whether the shown one was changed) and
	// SnapshotShown() after it
	void NoteShownChanges()
	{
		if (ControlsChanged())
			m_changed = true;
	}
	void SnapshotShown() { TakeSnapshot(); }

private:
	struct ControlValue
	{
		wxWeakRef<wxWindow> window;
		wxString value;
	};
	std::vector<ControlValue> m_snapshot;
	std::vector<wxWindow*> m_ignored;
	bool m_changed = false;

	void OnCancelButton(wxCommandEvent& evt)
	{
		if (!HasChanges() || wxMessageBox("You have changes that have not been saved.\n\nDiscard them?",
			"Discard Changes", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING, this) == wxYES)
			evt.Skip(); // on to the dialog's own Cancel: closes it
	}

	// the value of a control that holds a setting; false for any other window
	static bool ValueOf(wxWindow* w, wxString& value)
	{
		if (auto* c = wxDynamicCast(w, wxCheckBox)) { value << static_cast<int>(c->Get3StateValue()); return true; }
		if (auto* c = wxDynamicCast(w, wxRadioButton)) { value << (c->GetValue() ? 1 : 0); return true; }
		if (auto* c = wxDynamicCast(w, wxComboBox)) { value = c->GetValue(); return true; }
		if (auto* c = wxDynamicCast(w, wxChoice)) { value << c->GetSelection(); return true; }
		if (auto* c = wxDynamicCast(w, wxRadioBox)) { value << c->GetSelection(); return true; }
		if (auto* c = wxDynamicCast(w, wxTextCtrl)) { value = c->GetValue(); return true; }
		if (auto* c = wxDynamicCast(w, wxSpinCtrl)) { value << c->GetValue(); return true; }
		if (auto* c = wxDynamicCast(w, wxSpinCtrlDouble)) { value << c->GetValue(); return true; }
		if (auto* c = wxDynamicCast(w, wxSlider)) { value << c->GetValue(); return true; }
		if (auto* c = wxDynamicCast(w, wxColourPickerCtrl)) { value = c->GetColour().GetAsString(wxC2S_HTML_SYNTAX); return true; }
		return false;
	}

	bool IsIgnored(wxWindow* w) const
	{
		return std::find(m_ignored.begin(), m_ignored.end(), w) != m_ignored.end();
	}

	void Collect(wxWindow* parent, std::vector<ControlValue>& values) const
	{
		for (wxWindow* child : parent->GetChildren())
		{
			// nested dialogs keep their own changes; a grid's cell editors come and go (its owner marks changes)
			if (child->IsTopLevel() || IsIgnored(child) || wxDynamicCast(child, wxGrid))
				continue;
			wxString value;
			if (ValueOf(child, value))
				values.push_back({ child, value });
			else
				Collect(child, values); // panels, notebooks, scrolled windows
		}
	}

	void TakeSnapshot()
	{
		m_snapshot.clear();
		Collect(this, m_snapshot);
	}

	bool ControlsChanged() const
	{
		for (const ControlValue& shot : m_snapshot)
		{
			wxString value;
			if (shot.window && ValueOf(shot.window.get(), value) && value != shot.value)
				return true;
		}
		return false;
	}
};
