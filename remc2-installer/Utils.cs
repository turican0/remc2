using Newtonsoft.Json;
using remc2_installer;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

public static class Utils
{
    public static void CopyDirectory(string sourceDir, string destinationDir, bool recursive)
    {
        // Get information about the source directory
        var dir = new DirectoryInfo(sourceDir);

        // Check if the source directory exists
        if (!dir.Exists)
            throw new DirectoryNotFoundException($"Source directory not found: {dir.FullName}");

        // Cache directories before we start copying
        DirectoryInfo[] dirs = dir.GetDirectories();

        // Create the destination directory
		if (!Directory.Exists(destinationDir))
			Directory.CreateDirectory(destinationDir);

        // Get the files in the source directory and copy to the destination directory
        foreach (FileInfo file in dir.GetFiles())
        {
            string targetFilePath = Path.Combine(destinationDir, file.Name);
            file.CopyTo(targetFilePath, true);
        }

        // If recursive and copying subdirectories, recursively call this method
        if (recursive)
        {
            foreach (DirectoryInfo subDir in dirs)
            {
                string newDestinationDir = Path.Combine(destinationDir, subDir.Name);
                CopyDirectory(subDir.FullName, newDestinationDir, true);
            }
        }
    }

	public static bool DeleteFiles(DirectoryInfo baseDir, string[] excludedFiles, string[] excludedDirs)
	{
		bool keepBaseDir = false;

		// Check if the source directory exists
		if (baseDir.Exists)
		{
			if (excludedDirs?.Length > 0 && excludedDirs.Select(x => x.ToLower()).Contains(baseDir.Name.ToLower()))
			{
				keepBaseDir = true;
			}
			else
			{
				foreach (DirectoryInfo subDir in baseDir.GetDirectories())
				{
					if(DeleteFiles(subDir, excludedFiles, excludedDirs))
					{
						keepBaseDir = true;
					}
					else
					{
						subDir.Delete(true);
					}
				}

				foreach (FileInfo file in baseDir.GetFiles())
				{
					if (excludedFiles?.Length > 0 && excludedFiles.Select(x => x.ToLower()).Contains(file.Name.ToLower()))
					{
						//Skip File
					}
					else
					{
						file.Delete();
					}
				}
			}
		}
		return keepBaseDir;
	}

	// the uses of a game ("name" of graphics.gameDetail.uses), added when the config has none
	private static GameUses GameUsesOf(GameDetail gameDetail, string name)
	{
		if (gameDetail.uses == null)
			gameDetail.uses = new List<GameUses>();
		var uses = gameDetail.uses.Find(u => u.name == name);
		if (uses == null)
		{
			uses = new GameUses { name = name };
			gameDetail.uses.Add(uses);
		}
		return uses;
	}

	// the uses of Magic Carpet 2, whose graphics the MC2 options install
	private static GameUses MagicCarpet2Uses(GameDetail gameDetail)
	{
		return GameUsesOf(gameDetail, "MagicCarpet2");
	}

	// changes the uses of Magic Carpet 1 and Hidden Worlds (they share the MC1 graphics) in the active settings
	private static bool SetMc1Uses(string inputFile, string outputFilePath, Action<GameUses> set)
	{
		var json = File.ReadAllText(inputFile);
		if (json == null)
			return false;
		var config = JsonConvert.DeserializeObject<Config>(json);
		var setting = config.settings.FirstOrDefault(s => s.isActive);
		if (setting == null)
			return false;
		set(GameUsesOf(setting.graphics.gameDetail, "MagicCarpet"));
		set(GameUsesOf(setting.graphics.gameDetail, "HiddenWorlds"));
		File.WriteAllText(outputFilePath, SerializeObject<Config>(config));
		return true;
	}

	public static bool SetMc1HighResGraphics(string inputFile, string outputFilePath, bool useHighResGraphics)
	{
		return SetMc1Uses(inputFile, outputFilePath, uses => uses.highResGraphics = useHighResGraphics);
	}

	public static bool SetMc1FixedMenuGraphics(string inputFile, string outputFilePath, bool useFixedMenuGraphics)
	{
		return SetMc1Uses(inputFile, outputFilePath, uses => uses.fixedMenuGraphics = useFixedMenuGraphics);
	}

	public static bool SetHighResGraphics(string inputFile, string outputFilePath, bool useHighResGraphics)
	{
		var json = File.ReadAllText(inputFile);
		if (json != null)
		{
			bool updated = false;

			var config = JsonConvert.DeserializeObject<Config>(json);

			foreach (var setting in config.settings)
			{
				if (setting.isActive)
				{
					MagicCarpet2Uses(setting.graphics.gameDetail).highResGraphics = useHighResGraphics;
					updated = true;
					break;
				}
			}

			if (updated)
			{
				json = SerializeObject<Config>(config);
				File.WriteAllText(outputFilePath, json);
				return true;
			}
		}
		return false;
	}

	public static bool SetFixedMenuGraphics(string inputFile, string outputFilePath, bool useFixedMenuGraphics)
	{
		var json = File.ReadAllText(inputFile);
		if (json != null)
		{
			bool updated = false;

			var config = JsonConvert.DeserializeObject<Config>(json);

			foreach (var setting in config.settings)
			{
				if (setting.isActive)
				{
					MagicCarpet2Uses(setting.graphics.gameDetail).fixedMenuGraphics = useFixedMenuGraphics;
					updated = true;
					break;
				}
			}

			if (updated)
			{
				json = SerializeObject<Config>(config);
				File.WriteAllText(outputFilePath, json);
				return true;
			}
		}
		return false;
	}

	public static bool SetFixedTmaps(string inputFile, string outputFilePath, bool useFixedTmaps)
	{
		var json = File.ReadAllText(inputFile);
		if (json != null)
		{
			bool updated = false;

			var config = JsonConvert.DeserializeObject<Config>(json);

			foreach (var setting in config.settings)
			{
				if (setting.isActive)
				{
					MagicCarpet2Uses(setting.graphics.gameDetail).fixedTmaps = useFixedTmaps;
					updated = true;
					break;
				}
			}

			if (updated)
			{
				json = SerializeObject<Config>(config);
				File.WriteAllText(outputFilePath, json);
				return true;
			}
		}
		return false;
	}

	public static bool SetExtendedFonts(string inputFile, string outputFilePath, bool useExtendedFonts)
	{
		var json = File.ReadAllText(inputFile);
		if (json != null)
		{
			bool updated = false;

			var config = JsonConvert.DeserializeObject<Config>(json);

			foreach (var setting in config.settings)
			{
				if (setting.isActive)
				{
					MagicCarpet2Uses(setting.graphics.gameDetail).extendedFonts = useExtendedFonts;
					updated = true;
					break;
				}
			}

			if (updated)
			{
				json = SerializeObject<Config>(config);
				File.WriteAllText(outputFilePath, json);
				return true;
			}
		}
		return false;
	}

	public static string SerializeObject<t>(t arg)
	{
		var sw = new StringWriter();

		using (var jsonWriter = new JsonTextWriter(sw))
		{
			jsonWriter.Formatting = Formatting.Indented;
			jsonWriter.IndentChar = '\t';
			jsonWriter.Indentation = 1;

			var jsonSerializer = new JsonSerializer();
			jsonSerializer.Serialize(jsonWriter, arg);
		}
		return sw.ToString();
	}
}

