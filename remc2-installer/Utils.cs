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

	// the folders the installer puts the enhanced graphics in (relative to the exe), per game and path name
	private static readonly Dictionary<string, string> Mc1GraphicsFolders = new Dictionary<string, string>
	{
		{ "highResGraphicsFolder", "MC1/graphics/high-res" },
		{ "fixedMenuGraphicsFolder", "MC1/graphics/fixed/menu" },
	};
	private static readonly Dictionary<string, string> Mc2GraphicsFolders = new Dictionary<string, string>
	{
		{ "highResGraphicsFolder", "MC2/graphics/high-res" },
		{ "fixedMenuGraphicsFolder", "MC2/graphics/fixed/menu" },
		{ "fixedTmapsFolder", "MC2/graphics/fixed/tmaps" },
		{ "extendedFontsFolder", "MC2/graphics/fixed/fonts" },
	};

	private static readonly string[] GameOrder = { "MagicCarpet", "HiddenWorlds", "MagicCarpet2" };

	// the path of a game in graphics.gameDetail.paths, added (with the installer's folder) when the config has none
	private static PathEntry GraphicsPathOf(GameDetail gameDetail, string game, string name)
	{
		if (gameDetail.paths == null)
			gameDetail.paths = new List<GamePaths>();
		var gamePaths = gameDetail.paths.Find(p => p.game == game);
		if (gamePaths == null)
		{
			// in the order of the games (Magic Carpet 1, Hidden Worlds, Magic Carpet 2): before the first game that comes later
			gamePaths = new GamePaths { game = game, path = new List<PathEntry>() };
			int order = Array.IndexOf(GameOrder, game);
			int at = gameDetail.paths.FindIndex(p => Array.IndexOf(GameOrder, p.game) > order);
			gameDetail.paths.Insert(at < 0 ? gameDetail.paths.Count : at, gamePaths);
		}
		if (gamePaths.path == null)
			gamePaths.path = new List<PathEntry>();
		var path = gamePaths.path.Find(p => p.name == name);
		if (path == null)
		{
			var folders = game == "MagicCarpet2" ? Mc2GraphicsFolders : Mc1GraphicsFolders;
			path = new PathEntry { name = name, value = folders.TryGetValue(name, out var folder) ? folder : "" };
			gamePaths.path.Add(path);
		}
		return path;
	}

	// whether the games use the graphics folder (the "enabled" of its path) in the active settings
	private static bool SetGraphicsEnabled(string inputFile, string outputFilePath, string[] games, string name, bool enabled)
	{
		var json = File.ReadAllText(inputFile);
		if (json == null)
			return false;
		var config = JsonConvert.DeserializeObject<Config>(json);
		var setting = config.settings.FirstOrDefault(s => s.isActive);
		if (setting?.graphics?.gameDetail == null)
			return false;
		foreach (var game in games)
			GraphicsPathOf(setting.graphics.gameDetail, game, name).enabled = enabled;
		File.WriteAllText(outputFilePath, SerializeObject<Config>(config));
		return true;
	}

	// Magic Carpet 1 and Hidden Worlds share the MC1 graphics
	private static readonly string[] Mc1Games = { "MagicCarpet", "HiddenWorlds" };
	private static readonly string[] Mc2Games = { "MagicCarpet2" };

	public static bool SetMc1HighResGraphics(string inputFile, string outputFilePath, bool useHighResGraphics)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc1Games, "highResGraphicsFolder", useHighResGraphics);
	}

	public static bool SetMc1FixedMenuGraphics(string inputFile, string outputFilePath, bool useFixedMenuGraphics)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc1Games, "fixedMenuGraphicsFolder", useFixedMenuGraphics);
	}

	public static bool SetHighResGraphics(string inputFile, string outputFilePath, bool useHighResGraphics)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc2Games, "highResGraphicsFolder", useHighResGraphics);
	}

	public static bool SetFixedMenuGraphics(string inputFile, string outputFilePath, bool useFixedMenuGraphics)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc2Games, "fixedMenuGraphicsFolder", useFixedMenuGraphics);
	}

	public static bool SetFixedTmaps(string inputFile, string outputFilePath, bool useFixedTmaps)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc2Games, "fixedTmapsFolder", useFixedTmaps);
	}

	public static bool SetExtendedFonts(string inputFile, string outputFilePath, bool useExtendedFonts)
	{
		return SetGraphicsEnabled(inputFile, outputFilePath, Mc2Games, "extendedFontsFolder", useExtendedFonts);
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

