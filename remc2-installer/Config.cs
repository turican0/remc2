using System.Collections.Generic;

namespace remc2_installer
{
	public class Setting
	{
		public string name { get; set; }
		public string version { get; set; }
		public bool isActive { get; set; }
		public string launchArguments { get; set; }
		public string[] description { get; set; }
		public List<GamePaths> paths { get; set; }
		public Multiplayer multiplayer { get; set; }
		public Sound sound { get; set; }
		public Graphics graphics { get; set; }
		public Game game { get; set; }
		public Controls controls { get; set; }
	}

	public class Multiplayer
	{
		public int serverPort { get; set; }
		public int clientPort { get; set; }
		public int clientServerPort { get; set; }
		public string clientServerIp { get; set; }
	}

	// a "paths" section: per game ("game") its path entries
	public class GamePaths
	{
		public string game { get; set; }
		public List<PathEntry> path { get; set; }
	}

	// a folder of a game; enabled: the game uses it (the enhanced graphics of graphics.gameDetail; the other folders
	// are always used)
	public class PathEntry
	{
		public string name { get; set; }
		public string value { get; set; }
		public bool enabled { get; set; } = true;
	}

	public class Sound
	{
		public string[] description { get; set; }
		public List<GamePaths> paths { get; set; }
		public bool hqSound { get; set; }
		public bool fixSpeedSound { get; set; }
		public int maxSimultaniousSounds { get; set; }
		public bool autoShowObjectivesForForeignLanguages { get; set; }
		public string musicType { get; set; }
		public bool useMagicCarpet1Music { get; set; }
		public bool awe32GmIntroMusic { get; set; } = true;
		public int awe32BufferMs { get; set; } = 200;
		public bool oggMusicAlternative { get; set; }
	}

	public class Graphics
	{
		public string[] description { get; set; }
		public int displayIndex { get; set; }
		public int windowResWidth { get; set; }
		public int windowResHeight { get; set; }
		public bool maintainAspectRatio { get; set; }
		public bool startWindowed { get; set; }
		public string render { get; set; } = "HW";
		public GameDetail gameDetail { get; set; }
		public Threading threading { get; set; }
		public Hardware hardware { get; set; }
		public InGameUi inGameUi { get; set; }
	}

	public class GameDetail
	{
		public string[] description { get; set; }
		public List<GamePaths> paths { get; set; }
		public int gameResWidth { get; set; }
		public int gameResHeight { get; set; }
		public int gameUiScale { get; set; }
		public int mapEntityScale { get; set; }
		public bool sky { get; set; }
		public bool reflections { get; set; }
		public bool dynamicLighting { get; set; }
		public int viewDistanceScale { get; set; }
		public float fogScale { get; set; }
		public int interpolationFps { get; set; } = -1;
	}

	public class Threading
	{
		public string[] description { get; set; }
		public bool isActive { get; set; }
		public float sizePercentToThreadRender { get; set; }
		public float sizePercentToThreadRenderSprites { get; set; }
		public int numberOfRenderThreads { get; set; }
		public bool assignToSpecificCores { get; set; }
	}

	public class Hardware
	{
		public string[] description { get; set; }
		public bool bilinearFiltering { get; set; } = true;
		public int antiAliasing { get; set; } = 2;   // MSAA samples: 0 = off (1x), 2, 4 or 8
		public LookingGlass lookingGlass { get; set; }
		public Anaglyph anaglyph { get; set; }
		public OpenXR openXR { get; set; }
	}

	public class Anaglyph
	{
		public string[] description { get; set; }
		public string leftColour { get; set; } = "#FF0000";
		public string rightColour { get; set; } = "#00A8A8";
		public float ghostReduction { get; set; } = 0.1f;
	}

	public class OpenXR
	{
		public string[] description { get; set; }
		public bool enabled { get; set; } = false;
		public int eyeWidth { get; set; } = 1680;
		public int eyeHeight { get; set; } = 1760;
	}

	public class LookingGlass
	{
		public string[] description { get; set; }
		public bool enabled { get; set; } = false;
		public int rows { get; set; } = 6;
		public int columns { get; set; } = 8;
		public int cellWidth { get; set; } = 420;
		public int cellHeight { get; set; } = 560;
		public int viewSpacing { get; set; } = 8;
		public int convergence { get; set; } = 2048;
		public bool display { get; set; } = true;
		public string bridgePath { get; set; } = "";
	}

	public class InGameUi
	{
		public string[] description { get; set; }
		public UiElement topBar { get; set; } = new UiElement { alignment = "left" };
		public UiElement spellIcons { get; set; } = new UiElement { alignment = "right" };
		public UiElement spellMenu { get; set; } = new UiElement { alignment = "center" };
	}

	public class UiElement
	{
		public string alignment { get; set; } = "left";   // left, center or right
		public int marginX { get; set; }   // from the aligned edge (left/right), or from the middle (center)
		public int marginY { get; set; }   // down from the top, or up from the bottom for the spell menu
	}

	public class Game
	{
		public string[] description { get; set; }
		public int maxGameFps { get; set; }
		public int mc1EntityLimit { get; set; } = 32767;   // MC1 / HW entities, 1000 as the original
		public bool mc1SpellMenu { get; set; } = true;     // MC1 / HW: Ctrl in flight shows the spell menu
	}

	public class Controls
	{
		public List<Mouse> mouse { get; set; }
		public List<Keyboard> keyboard { get; set; }
		public List<GamePad> gamePad { get; set; }
	}

	public class Mouse
	{
		public string[] description { get; set; }
		public string name { get; set; }
		public bool isActive { get; set; }
		public bool invertYAxis { get; set; }
		public bool invertXAxis { get; set; }
		public float mouseScaleX { get; set; }
		public float mouseScaleY { get; set; }
		public bool disableLRButtonsMenuOpen {  get; set; }
		public int spellLeft { get; set; }
		public int spellRight { get; set; }
		public int map { get; set; }
		public int spellMenu { get; set; }
		public int spellMenuMark { get; set; }
	}

	public class Keyboard
	{
		public string[] description { get; set; }
		public string name { get; set; }
		public bool isActive { get; set; }
		public string forward { get; set; }
		public string backwards { get; set; }
		public string left { get; set; }
		public string right { get; set; }
		public string map { get; set; }
		public string spellMenu { get; set; }
		public string spellMenuMark { get; set; }
		public bool disableLRKeyRoll { get; set; }
	}

	public class GamePad
	{
		public string name { get; set; }
		public bool isActive { get; set; }
		public int controllerId { get; set; }
		public int buttonMiniMap { get; set; }
		public int buttonSpell { get; set; }
		public int buttonPauseMenu { get; set; }
		public int buttonEsc { get; set; }
		public int buttonFireL { get; set; }
		public int buttonFireR { get; set; }
		public int buttonMenuSelect { get; set; }
		public int triggerDeadZone { get; set; }
		public bool hapticEnabled { get; set; }
		public int hapticMaxGain { get; set; }
		public int hatNav { get; set; }
		public int hatMov { get; set; }
		public bool hatNavInv { get; set; }
		public bool hatMovInv { get; set; }
		public int axisLong { get; set; }
		public int axisLongDeadZone { get; set; }
		public int axisLongNavDeadZone { get; set; }
		public bool axisLongInv { get; set; }
		public int axisTrans { get; set; }
		public bool axisTransInv { get; set; }
		public int axisTransDeadZone { get; set; }
		public int axisTransNavDeadZone { get; set; }
		public int axisNavNs { get; set; }
		public bool axisNavNsInv { get; set; }
		public int axisNavEw { get; set; }
		public bool axisNavEwInv { get; set; }
		public int axisFireR { get; set; }
		public int axisFireL { get; set; }
		public int axisYaw { get; set; }
		public bool axisYawInv { get; set; }
		public int axisYawDeadZone { get; set; }
		public AxisSensitivity axisYawSensitivity { get; set; }
		public int axisPitch { get; set; }
		public bool axisPitchInv { get; set; }
		public int axisPitchDeadZone { get; set; }
		public AxisSensitivity axisPitchSensitivity { get; set; }
	}

	public class AxisSensitivity
	{
		public List<Zone> zones { get; set; }
	}

	public class Zone
	{
		public int start { get; set; }
		public int end { get; set; }
		public double factor { get; set; }
	}

	public class Config
	{
		public List<Setting> settings { get; set; }
	}
};
