using NUnit.Framework;
using remc2_installer;
using System;
using System.IO;

namespace remc2_installer_unit_tests
{
	public class Mc2GameDataTests
	{
		// the default GOG Galaxy location of Magic Carpet 2; the tests are skipped without it
		private const string GogPath = @"C:\Program Files (x86)\GOG Galaxy\Games\Magic Carpet 2";

		private string m_TempDir;

		[SetUp]
		public void Setup()
		{
			m_TempDir = Path.Combine(Path.GetTempPath(), "remc2-mc2-test-" + Guid.NewGuid().ToString("N"));
		}

		[TearDown]
		public void TearDown()
		{
			if (Directory.Exists(m_TempDir))
				Directory.Delete(m_TempDir, true);
		}

		[Test]
		public void InstallFromGogTest()
		{
			if (Mc2GameData.FindGogImage(GogPath) == null)
				Assert.Ignore($"Magic Carpet 2 not installed in {GogPath}");

			// the speech the installer puts in CD_Files before the extraction stays
			string speech = Path.Combine(m_TempDir, Mc2GameData.CdFolder, "SPEECH", "TRACK01.wav");
			Directory.CreateDirectory(Path.GetDirectoryName(speech));
			File.WriteAllText(speech, "speech");

			int files = Mc2GameData.InstallFromGog(GogPath, m_TempDir);

			Assert.That(files, Is.GreaterThan(0));
			// the CD folders the game reads (remc2-configurator GameFilesCheck)
			string cdFiles = Path.Combine(m_TempDir, Mc2GameData.CdFolder);
			foreach (string folder in new[] { "DATA", "INTRO", "LANGUAGE", "LEVELS", "SOUND" })
				Assert.That(Directory.Exists(Path.Combine(cdFiles, folder)), Is.True, folder);
			Assert.That(File.Exists(Path.Combine(cdFiles, "LEVELS", "LEVELS.DAT")), Is.True);
			Assert.That(File.ReadAllText(speech), Is.EqualTo("speech"));
			// the installed game
			string gameFiles = Path.Combine(m_TempDir, Mc2GameData.GameFolder);
			Assert.That(Directory.Exists(Path.Combine(gameFiles, "CDATA")), Is.True);
		}

		private string MakeCd()
		{
			string cd = Path.Combine(m_TempDir, "cd");
			foreach (string file in new[] { @"DATA\FONTS0-0.DAT", @"DATA\TMAPS0-0.DAT", @"DATA\TMAPS0-0.TAB", @"DATA\TMAPS1-0.DAT", @"DATA\TMAPS1-0.TAB",
				@"DATA\TMAPS2-0.DAT", @"DATA\TMAPS2-0.TAB", @"LEVELS\LEVELS.DAT", @"LEVELS\LEVELS.TAB", @"SOUND\SOUND.DAT", @"INTRO\INTRO.DAT",
				@"LANGUAGE\L1.TXT" })
			{
				string path = Path.Combine(cd, file);
				Directory.CreateDirectory(Path.GetDirectoryName(path));
				File.WriteAllText(path, file);
				File.SetAttributes(path, FileAttributes.ReadOnly);
			}
			return cd;
		}

		private static void MakeWritable(string folder)
		{
			foreach (string file in Directory.GetFiles(folder, "*", SearchOption.AllDirectories))
				File.SetAttributes(file, FileAttributes.Normal);
		}

		[Test]
		public void InstallFromCdTest()
		{
			string cd = MakeCd();
			string install = Path.Combine(m_TempDir, "install");
			string speech = Path.Combine(install, Mc2GameData.CdFolder, "SPEECH", "TRACK01.wav");
			Directory.CreateDirectory(Path.GetDirectoryName(speech));
			File.WriteAllText(speech, "speech");

			Assert.That(Mc2GameData.IsCd(cd), Is.True);
			int files = Mc2GameData.InstallFromCd(cd, install);

			Assert.That(files, Is.EqualTo(12));
			string cdFiles = Path.Combine(install, Mc2GameData.CdFolder);
			Assert.That(File.Exists(Path.Combine(cdFiles, "DATA", "FONTS0-0.DAT")), Is.True);
			Assert.That(File.GetAttributes(Path.Combine(cdFiles, "DATA", "FONTS0-0.DAT")).HasFlag(FileAttributes.ReadOnly), Is.False);
			Assert.That(File.ReadAllText(speech), Is.EqualTo("speech"));

			string gameFolder = Path.Combine(install, Mc2GameData.GameFolder);
			foreach (string folder in new[] { "SAVE", "CDATA", "CLEVELS", "SOUND", "LANGUAGE", "SHOTS" })
				Assert.That(Directory.Exists(Path.Combine(gameFolder, folder)), Is.True, folder);
			foreach (string file in new[] { @"CDATA\TMAPS0-0.DAT", @"CDATA\TMAPS0-0.TAB", @"CDATA\TMAPS1-0.DAT", @"CDATA\TMAPS1-0.TAB",
				@"CDATA\TMAPS2-0.DAT", @"CDATA\TMAPS2-0.TAB", @"CLEVELS\LEVELS.DAT", @"CLEVELS\LEVELS.TAB", @"SOUND\SOUND.DAT" })
			{
				Assert.That(File.Exists(Path.Combine(gameFolder, file)), Is.True, file);
				Assert.That(File.GetAttributes(Path.Combine(gameFolder, file)).HasFlag(FileAttributes.ReadOnly), Is.False, file);
			}
			Assert.That(File.ReadAllText(Path.Combine(gameFolder, "CDATA", "TMAPS2-0.TAB")), Is.EqualTo(@"DATA\TMAPS2-0.TAB"));
			Assert.That(File.ReadAllBytes(Path.Combine(gameFolder, "CDATA", "VERSION.DAT")), Is.EqualTo(new byte[] { 60, 0, 0, 0 }));

			Assert.That(Mc2GameData.InstallFromCd(cd, install), Is.EqualTo(12));

			MakeWritable(cd);
		}

		[Test]
		public void InstallFromCdRejectsFolderWithoutGameTest()
		{
			Directory.CreateDirectory(Path.Combine(m_TempDir, "empty"));
			Assert.That(Mc2GameData.IsCd(Path.Combine(m_TempDir, "empty")), Is.False);
			Assert.Throws<DirectoryNotFoundException>(() => Mc2GameData.InstallFromCd(Path.Combine(m_TempDir, "empty"), Path.Combine(m_TempDir, "install")));
		}

		[Test]
		public void InstallFromGogRejectsFolderWithoutImageTest()
		{
			Directory.CreateDirectory(m_TempDir);
			Assert.That(Mc2GameData.FindGogImage(m_TempDir), Is.Null);
			Assert.Throws<FileNotFoundException>(() => Mc2GameData.InstallFromGog(m_TempDir, Path.Combine(m_TempDir, "install")));
		}
	}
}
