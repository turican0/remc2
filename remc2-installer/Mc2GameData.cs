using System;
using System.IO;

namespace remc2_installer
{
	/// <summary>
	/// The Magic Carpet 2 game data, in the folders of the config ("paths" MagicCarpet2):
	/// MC2\NETHERW the installed game (gameFolder), MC2\CD_Files the files of the CD (cdFolder).
	/// </summary>
	public static class Mc2GameData
	{
		public static readonly string GameFolder = Path.Combine("MC2", "NETHERW");
		public static readonly string CdFolder = Path.Combine("MC2", "CD_Files");

		// the CD image of the GOG Magic Carpet 2 (game.ins is its cue sheet: the data track, then the audio tracks)
		public const string GogImageName = "game.gog";
		// the installed game of the GOG Magic Carpet 2
		public static readonly string GogGameFolder = Path.Combine("GAME", "NETHERW");

		private static readonly string[] GameSubFolders = { "SAVE", "CDATA", "CLEVELS", "SOUND", "LANGUAGE", "SHOTS" };
		private static readonly (string, string, string)[] GameFiles =
		{
			("DATA", "CDATA", "TMAPS0-0"), ("DATA", "CDATA", "TMAPS1-0"), ("DATA", "CDATA", "TMAPS2-0"),
			("LEVELS", "CLEVELS", "LEVELS"),
		};
		private static readonly byte[] SetupVersion = { 60, 0, 0, 0 };

		/// <summary>
		/// The CD image of a GOG Magic Carpet 2 install, null if the folder has none.
		/// </summary>
		public static string FindGogImage(string gogPath)
		{
			if (string.IsNullOrEmpty(gogPath))
				return null;
			string image = Path.Combine(gogPath, GogImageName);
			return File.Exists(image) ? image : null;
		}

		/// <summary>
		/// Copies the installed game (GAME\NETHERW) to MC2\NETHERW and extracts the data track of the CD image to MC2\CD_Files of the
		/// install directory. Files already in MC2\CD_Files that are not on the CD stay (e.g. the SPEECH the installer puts there).
		/// </summary>
		/// <param name="gogPath">The GOG Magic Carpet 2 folder.</param>
		/// <returns>The number of files extracted from the CD image.</returns>
		public static int InstallFromGog(string gogPath, string installDir)
		{
			string image = FindGogImage(gogPath)
				?? throw new FileNotFoundException($"No Magic Carpet 2 CD image ({GogImageName}) found in '{gogPath}'");
			string gogGame = Path.Combine(gogPath, GogGameFolder);
			if (!Directory.Exists(gogGame))
				throw new DirectoryNotFoundException($"No Magic Carpet 2 game folder ({GogGameFolder}) found in '{gogPath}'");

			Utils.CopyDirectory(gogGame, Path.Combine(installDir, GameFolder), true);
			return ExtractGogImage(gogPath, installDir);
		}

		/// <summary>
		/// Extracts the data track of the CD image of a GOG Magic Carpet 2 install to MC2\CD_Files of the install directory.
		/// </summary>
		/// <returns>The number of files extracted.</returns>
		public static int ExtractGogImage(string gogPath, string installDir)
		{
			string image = FindGogImage(gogPath)
				?? throw new FileNotFoundException($"No Magic Carpet 2 CD image ({GogImageName}) found in '{gogPath}'");
			return IsoExtractor.Extract(image, Path.Combine(installDir, CdFolder));
		}

		public static bool IsCd(string cdPath)
		{
			return !string.IsNullOrEmpty(cdPath) && Directory.Exists(cdPath) && Mc1GameData.FindSubdirectory(cdPath, "DATA") != null;
		}

		public static int InstallFromCd(string cdPath, string installDir)
		{
			if (!IsCd(cdPath))
				throw new DirectoryNotFoundException($"No Magic Carpet 2 game files (DATA folder) found in '{cdPath}'");

			string cdFiles = Path.Combine(installDir, CdFolder);
			string gameFolder = Path.Combine(installDir, GameFolder);
			int files = Mc1GameData.CopyDirectory(cdPath, cdFiles);

			string cdSound = Mc1GameData.FindSubdirectory(cdPath, "SOUND");
			if (cdSound != null)
				Mc1GameData.CopyDirectory(cdSound, Path.Combine(gameFolder, "SOUND"));

			SetupGameFolder(cdFiles, gameFolder);
			return files;
		}

		private static void SetupGameFolder(string cdFiles, string gameFolder)
		{
			foreach (string folder in GameSubFolders)
				Directory.CreateDirectory(Path.Combine(gameFolder, folder));

			foreach (var (cdFolder, gameSubFolder, name) in GameFiles)
			{
				string source = Mc1GameData.FindSubdirectory(cdFiles, cdFolder)
					?? throw new DirectoryNotFoundException($"No {cdFolder} folder found in '{cdFiles}'");
				foreach (string extension in new[] { ".DAT", ".TAB" })
				{
					string file = Path.Combine(source, name + extension);
					if (!File.Exists(file))
						throw new FileNotFoundException($"{name + extension} not found in '{source}'");
					Mc1GameData.CopyFile(file, Path.Combine(gameFolder, gameSubFolder, name + extension));
				}
			}

			string version = Path.Combine(gameFolder, "CDATA", "VERSION.DAT");
			if (File.Exists(version))
				File.SetAttributes(version, FileAttributes.Normal);
			File.WriteAllBytes(version, SetupVersion);
		}
	}
}
