using System;
using System.IO;
using System.Windows.Forms;
using remc2_installer;
using WixSharp;
using WixSharp.UI.Forms;

namespace WixSharpSetup
{
	public partial class GameDataMc2Dialog : ManagedForm
	{
		private const int GogEdition = 0;
		private const int DosEdition = 1;

		private bool _runClicked;

		public GameDataMc2Dialog()
		{
			//NOTE: If this assembly is compiled for v4.0.30319 runtime, it may not be compatible with the MSI hosted CLR.
			//The incompatibility is particularly possible for the Embedded UI scenarios.
			//The safest way to avoid the problem is to compile the assembly for v3.5 Target Framework.remc2_installer
			InitializeComponent();

			this.Shown += GameDataMc2Dialog_Shown;
			this.FormClosing += GameDataMc2Dialog_FormClosing;
		}

		private string InstallDir
		{
			get
			{
				try
				{
					if (Runtime != null)
						return Runtime.InstallDir;
				}
				catch { }
				return "INSTALL DIR";
			}
		}

		private string GetInstructions()
		{
			string gameFolder = Path.Combine(InstallDir, Mc2GameData.GameFolder);
			string cdFolder = Path.Combine(InstallDir, Mc2GameData.CdFolder);
			if (this.cboInstallLocation.SelectedIndex == GogEdition)
			{
				return $"The installer will now copy the NETHERW directory from: '{Path.Combine(this.txtPath.Text, Mc2GameData.GogGameFolder)}' to: '{gameFolder}'.\n" +
					$"It will then extract the CD Files from the CD image: '{Path.Combine(this.txtPath.Text, Mc2GameData.GogImageName)}' to: '{cdFolder}'.\n\n" +
					"Click [Extract Game Data] to continue";
			}
			return $"The installer will now copy the game files of the CD: '{this.txtPath.Text}' to: '{cdFolder}'.\n" +
				$"It will then set up the install folder: '{gameFolder}' as the game does on its first start (the tmaps, the levels and the sound).\n\n" +
				"Click [Extract Game Data] to continue";
		}

		private bool InstallFromGog(string path)
		{
			if (!Directory.Exists(path))
			{
				MessageBox.Show($"This {path} directory does not exist", "Invalid Directory", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			if (!System.IO.File.Exists(Path.Combine(path, "game.ins")))
			{
				MessageBox.Show($"game.ins not found", "No game.ins", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			if (Mc2GameData.FindGogImage(path) == null)
			{
				MessageBox.Show($"No Magic Carpet 2 CD image ({Mc2GameData.GogImageName}) found in '{path}'", "Invalid Directory",
					MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			if (!Directory.Exists(Path.Combine(path, "GAME")))
			{
				MessageBox.Show($"GAME data directory not found", "Invalid Directory", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			string netherw = Path.Combine(path, Mc2GameData.GogGameFolder);
			if (!Directory.Exists(netherw))
			{
				MessageBox.Show($"NETHERW directory not found", "No NETHERW", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			string[] netherwDirectories = Directory.GetDirectories(netherw);
			foreach (string folder in new[] { "CDATA", "CLEVELS", "SOUND" })
			{
				if (!HasDirectory(netherwDirectories, folder))
				{
					MessageBox.Show($"{folder} directory not found", $"No {folder}", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
					return false;
				}
			}
			return Run(() => Mc2GameData.InstallFromGog(path, InstallDir));
		}

		private bool InstallFromCd(string path)
		{
			if (!Directory.Exists(path))
			{
				MessageBox.Show($"This {path} directory does not exist", "Invalid Directory", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				return false;
			}
			string[] cdDirectories = Directory.GetDirectories(path);
			foreach (string folder in new[] { "DATA", "INTRO", "LANGUAGE", "LEVELS", "SOUND" })
			{
				if (!HasDirectory(cdDirectories, folder))
				{
					MessageBox.Show($"{folder} directory not found", $"No {folder}", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
					return false;
				}
			}
			return Run(() => Mc2GameData.InstallFromCd(path, InstallDir));
		}

		private bool Run(Func<int> install)
		{
			Cursor previous = Cursor.Current;
			try
			{
				Cursor.Current = Cursors.WaitCursor;
				int files = install();
				if (files == 0)
					throw new InvalidDataException("No game files were found to install");
				treeViewInstallProgress.Nodes["InstallPath"].Nodes["NETHERW"].Checked = true;
				treeViewInstallProgress.Nodes["InstallPath"].Nodes["CDFiles"].Checked = true;
				return true;
			}
			catch (Exception ex)
			{
				return MessageBox.Show($"Error installing the Magic Carpet 2 game data: {ex.Message}\nWould you like to continue the Installation?",
					"Game Data Error", MessageBoxButtons.YesNo, MessageBoxIcon.Error) == DialogResult.Yes;
			}
			finally
			{
				Cursor.Current = previous;
			}
		}

		private static bool HasDirectory(string[] directories, string name)
		{
			foreach (string directory in directories)
			{
				if (new DirectoryInfo(directory).Name.Equals(name, StringComparison.InvariantCultureIgnoreCase))
					return true;
			}
			return false;
		}

		private void SetGoGInstall()
		{
			this.txtPath.Text = @"C:\Program Files (x86)\GOG Galaxy\Games\Magic Carpet 2";
			this.lblGameData.Text = @"Magic Carpet 2 GOG directory:";
		}

		private void SetDosInstall()
		{
			this.txtPath.Text = @"D:\";
			this.lblGameData.Text = "Magic Carpet 2 CD:";
		}

		private void UpdateTree()
		{
			this.treeViewInstallProgress.Nodes["InstallPath"].Text = InstallDir;
		}

		private void GameDataMc2Dialog_Shown(object sender, EventArgs e)
		{
			// an uninstall goes from the progress to the end: no game data to install
			if (Runtime.Session.IsUninstalling())
			{
				Shell.GoNext();
				return;
			}
			this.cboInstallLocation.SelectedIndexChanged += CboInstallLocation_SelectedIndexChanged;
			this.cboInstallLocation.SelectedIndex = GogEdition;
			UpdateTree();
			treeViewInstallProgress.ExpandAll();
		}

		private void GameDataMc2Dialog_FormClosing(object sender, FormClosingEventArgs e)
		{
			this.Shown -= GameDataMc2Dialog_Shown;
		}

		private void dialog_Load(object sender, EventArgs e)
		{
			Text = "[ProductName] Setup";
			base.Localize();
		}

		private void CboInstallLocation_SelectedIndexChanged(object sender, EventArgs e)
		{
			if (this.cboInstallLocation.SelectedIndex == GogEdition)
				SetGoGInstall();
			else if (this.cboInstallLocation.SelectedIndex == DosEdition)
				SetDosInstall();
		}

		private void btnRun_Click(object sender, EventArgs e)
		{
			_runClicked = true;
			SetControlsEnabled(false);

			bool success = false;
			if (this.cboInstallLocation.SelectedIndex == GogEdition)
				success = InstallFromGog(this.txtPath.Text);
			else if (this.cboInstallLocation.SelectedIndex == DosEdition)
				success = InstallFromCd(this.txtPath.Text);

			SetControlsEnabled(true);
			if (success)
				MessageBox.Show("Extraction was successful. Click [Next] to finish", "Success", MessageBoxButtons.OK);
		}

		private void SetControlsEnabled(bool enabled)
		{
			btnInfo.Enabled = enabled;
			btnBrowse.Enabled = enabled;
			btnRun.Enabled = enabled;
			btnNext.Enabled = enabled;
			txtPath.Enabled = enabled;
			cboInstallLocation.Enabled = enabled;
		}

		private void btnBrowse_Click(object sender, EventArgs e)
		{
			using (var fbd = new System.Windows.Forms.FolderBrowserDialog())
			{
				fbd.SelectedPath = this.txtPath.Text;
				if (fbd.ShowDialog() == DialogResult.OK && !string.IsNullOrWhiteSpace(fbd.SelectedPath))
					this.txtPath.Text = fbd.SelectedPath;
			}
		}

		private void btnNext_Click(object sender, EventArgs e)
		{
			if (_runClicked ||
				MessageBox.Show("Are you sure you want to skip Extracting the Game Data? You cannot run Magic Carpet 2 HD without it!",
					"Warning", MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.Yes)
			{
				Shell.GoNext();
			}
		}

		private void Path_TextChanged(object sender, EventArgs e)
		{
			UpdateTree();
		}

		private void btnInfo_Click(object sender, EventArgs e)
		{
			MessageBox.Show(GetInstructions(), "Infomation", MessageBoxButtons.OK, MessageBoxIcon.Information);
		}
	}
}
