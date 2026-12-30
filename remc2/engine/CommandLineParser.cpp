#include "CommandLineParser.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>

CommandLineParser CommandLineParams;

// a .binz file or the folder of a DLC, also dropped on the program
static bool IsDlcPath(const std::string& param)
{
	if (param.empty() || param[0] == '-')
		return false;
	std::string end = param.size() > 5 ? param.substr(param.size() - 5) : "";
	std::transform(end.begin(), end.end(), end.begin(), [](unsigned char c) { return (char)std::tolower(c); });
	std::error_code error;
	return end == ".binz" || std::filesystem::exists(std::filesystem::path(param) / "dlc.json", error);
}

CommandLineParser::CommandLineParser (int argc, char **argv) {
    this->Init(argc, argv);
}

void CommandLineParser::Init(int argc, char **argv) {

    m_mode_release_game = false;
    m_mode_playing_game = false;
    m_test_save_index = -1;
	m_mode_regression_type = -1;
    m_mode_debug_onstart = false;
    m_mode_network = false;

	m_network_debug = false;
	m_auto_test = false;
	m_net_delay_ms = 0;
	m_net_jitter_ms = 0;
	m_net_stall_ms = 0;
	m_net_stall_every = 0;
	m_net_kill_after_s = 0;
	m_quit_after_s = 0;
	m_auto_test_matches = 1;
	m_auto_test_match_s = 0;
	m_auto_test_players = 2;
	m_auto_test_mp_level = -1;
    m_analyze_entity = true;
    m_alternative_gamespeed_control = true;
    m_auto_change_res = false;
    m_copy_skip_config = false;
    m_debug_sequences = false;
    m_debug_sequences2 = false;
    m_detect_dword_a = false;
    m_disable_graphics_enhance = false;
    m_fix_flyasistant = false;
    m_fix_mouse = false;
    m_interval_save = false;
    m_all_spells = false;
    m_load_edited_level = false;
    m_mouse_off2 = false;
    m_move_player = false;
    m_no_show_new_procedures = true;
    m_off_pause_5 = false;
    m_right_button = false;
    m_test_regression = false;
    m_test_renderers = false;
    m_debugafterload = false;
    m_graphics_debug = false;
    m_hide_graphics = false;
    m_rotate_player = false;
    m_set_objective = false;
    m_set_level = -1;
    m_custom_level_path = "";
	m_dlc_path = "";
	m_dlc_level = "";
	m_dlc_tool = "";
    m_record_file = "";
    m_record_folder = "";
    m_play_file = "";
    m_test_network_chng1 = false;
    m_show_debug_messages1 = false;
    m_show_debug_perifery = false;
    m_text_output_to_console = false;
    m_state_monitor = false;
    m_enable_in_game_debug = false;
    m_log_level_str = "Info";
    m_kill_move_and_rotation = false;
    m_use_old_map_drawing = false;
    m_vulkan_validation = false;
    m_mc1_follow_fix = -1;
    m_game_type = GameType::MC2;
    m_memimages_path = "../remc2/memimages/";
    m_config_file_path = "";

    this->m_params.clear();
    this->m_unknown_params.clear();
    for (int i=1; i < argc; ++i) {
        this->m_params.emplace_back(argv[i]);
    }
    this->InterpretParams();
}

void CommandLineParser::InterpretParams() {
    const auto &params = this->m_params;

    // FIXME: check if multiple modes are selected and warn/fix

    // if none of the modes is set then set --release_game as default
    std::vector<std::string> all_modes { 
        "--mode_release_game",
        "--mode_playing_game",
        "--mode_debug_onstart",
        "--network",
		"--mode_test_regressions",
    };
    auto is_in_all_params = [&all_modes](const std::string &s) {
        return end(all_modes) != std::find(begin(all_modes), end(all_modes), s);
    };
    if (!std::any_of(begin(params), end(params), is_in_all_params)) {
        this->m_params.emplace_back("--mode_release_game");
    }

    // check for modes (that define a set of params) and single params
    for (auto p = params.cbegin(); p != params.cend(); ++p) {
        const auto param = *p;
        if (param == "--mode_release_game") { //this is standard setting
            m_mode_release_game = true;
            m_no_show_new_procedures = true;
            m_auto_change_res = true;
            m_fix_flyasistant = true;
            m_load_edited_level = true;
            m_debugafterload = false;
            //m_disable_graphics_enhance = true;
            m_hide_graphics = false;
            m_text_output_to_console = true;
        }
        else if (param == "--mode_playing_game") { //this is setting for autosavegame
            m_mode_playing_game = true;
            m_detect_dword_a = true;
            m_auto_change_res = true;
            m_interval_save = true;
            m_fix_flyasistant = true;
            m_load_edited_level = true;
            m_debugafterload = true;
            m_hide_graphics = false;
            m_text_output_to_console = true;
            m_show_debug_messages1 = true;
        }
		else if (param == "--mode_test_save_index") {
			std::string saveIndexStr = *(++p);
			uint16_t saveIndex = std::stoi(saveIndexStr);
			if (saveIndex > -1)
			{
				m_test_save_index = saveIndex;
			}
		}
		else if (param == "--mode_test_regressions") {
			std::string regressionTestTypeStr = *(++p);
			uint16_t regressionTestType = std::stoi(regressionTestTypeStr);
			std::string saveIndexStr;
			uint16_t saveIndex;
			switch (regressionTestType) {
			case 0:
				m_mode_regression_type = 0;
				m_no_show_new_procedures = true;
				m_detect_dword_a = true;
				m_copy_skip_config = true;
				m_fix_mouse = true;
				m_mouse_off2 = true;
				m_off_pause_5 = true;
				m_test_regression = true;
				m_hide_graphics = true;
				//m_debug_sequences = true;
				//m_debug_sequences2 = true;
				//m_debugafterload = true;
				//m_disable_graphics_enhance = true;
				break;
			case 1:
				m_mode_regression_type = 1;
				m_detect_dword_a = true;
				m_copy_skip_config = true;
				m_debug_sequences2 = true;
				m_fix_mouse = true;
				m_mouse_off2 = true;
				m_off_pause_5 = true;
				m_debugafterload = true;
				m_disable_graphics_enhance = true;
				m_hide_graphics = false;
				m_kill_move_and_rotation = true;
				break;
			case 2:
				m_mode_regression_type = 2;
				m_detect_dword_a = true;
				m_copy_skip_config = true;
				m_debug_sequences2 = true;
				m_fix_mouse = true;
				m_mouse_off2 = true;
				m_off_pause_5 = true;
				m_disable_graphics_enhance = true;
				m_hide_graphics = false;
				m_kill_move_and_rotation = true;
				break;
			case 3:
				m_mode_regression_type = 3;
				m_detect_dword_a = true;
				m_copy_skip_config = true;
				m_debug_sequences2 = true;
				m_fix_mouse = true;
				m_mouse_off2 = true;
				m_off_pause_5 = true;
				m_debugafterload = true;
				m_disable_graphics_enhance = true;
				m_hide_graphics = false;
				m_kill_move_and_rotation = true;
				break;
			}
		}
        else if (param == "--mode_debug_onstart") { //this is setting is for compare data with dosbox(can fix mouse move, and etc.)
            m_mode_debug_onstart = true;
            m_detect_dword_a = true;
            m_copy_skip_config = true;
            //m_debug_sequences = true;
            m_test_regression = true;
            m_fix_mouse = true;
            m_mouse_off2 = true;
            m_off_pause_5 = true;
            //m_load_edited_level = true;
            //m_right_button = true;
            m_debugafterload = true;
            //m_disable_graphics_enhance = true;
            //m_move_player = true;
            m_hide_graphics = false;
        }
        else if (param == "--network") {
            m_mode_network = true;
            //m_copy_skip_config = true;
            //m_hide_graphics = false;
            //m_debugafterload = true;
            m_auto_change_res = true;
            //m_load_edited_level = true;
            //m_disable_graphics_enhance = true;
            //m_text_output_to_console = true;
            //m_show_debug_messages1 = true;
        }
		else if (param == "--network_debug")				    m_network_debug = true;
		else if (param == "--auto_test")                        m_auto_test = true;
		else if (param == "--net_delay")                        m_net_delay_ms = atoi((++p)->c_str());
		else if (param == "--net_jitter")                       m_net_jitter_ms = atoi((++p)->c_str());
		else if (param == "--net_stall")                        m_net_stall_ms = atoi((++p)->c_str());
		else if (param == "--net_stall_every")                  m_net_stall_every = atoi((++p)->c_str());
		else if (param == "--net_kill_after")                   m_net_kill_after_s = atoi((++p)->c_str());
		else if (param == "--quit_after")                       m_quit_after_s = atoi((++p)->c_str());
		else if (param == "--auto_test_matches")                m_auto_test_matches = atoi((++p)->c_str());
		else if (param == "--auto_test_match_seconds")          m_auto_test_match_s = atoi((++p)->c_str());
		else if (param == "--auto_test_players")                m_auto_test_players = atoi((++p)->c_str());
		else if (param == "--auto_test_mp_level")               m_auto_test_mp_level = atoi((++p)->c_str());
        else if (param == "--no_alternative_gamespeed_control") m_alternative_gamespeed_control = false;
        else if (param == "--no_analyze_entity")                m_analyze_entity = false;
        else if (param == "--auto_change_res")                  m_auto_change_res = true;
        else if (param == "--copy_skip_config")                 m_copy_skip_config = true;
        else if (param == "--debug_sequences")                  m_debug_sequences = true;
        else if (param == "--debug_sequences2")                 m_debug_sequences2 = true;
        else if (param == "--detect_dword_a")                   m_detect_dword_a = true;
        else if (param == "--disable_graphics_enhance")         m_disable_graphics_enhance = true;
        else if (param == "--fix_flyasistant")                  m_fix_flyasistant = true;
        else if (param == "--fix_mouse")                        m_fix_mouse = true;
        else if (param == "--interval_save")                    m_interval_save = true;
        else if (param == "--all_spells")                       m_all_spells = true;
        else if (param == "--load_edited_level")                m_load_edited_level = true;
        else if (param == "--mouse_off")                        m_mouse_off = true;
        else if (param == "--mouse_off2")                       m_mouse_off2 = true;
        else if (param == "--move_player")                      m_move_player = true;
        else if (param == "--no_show_new_procedures")           m_no_show_new_procedures = true;
        else if (param == "--off_pause_5")                      m_off_pause_5 = true;
        else if (param == "--right_button")                     m_right_button = true;
        else if (param == "--test_regression")                  m_test_regression = true;
        else if (param == "--test_renderers")                   m_test_renderers = true;
        else if (param == "--debugafterload")                   m_debugafterload = true;
        else if (param == "--graphics_debug")                   m_graphics_debug = true;
        else if (param == "--hide_graphics")                    m_hide_graphics = true;
        else if (param == "--rotate_player")                    m_rotate_player = true;
        else if (param == "--set_objective")                    m_set_objective = true;
        else if (param == "--test_network_chng1")               m_test_network_chng1 = true;
        else if (param == "--show_debug_messages1")             m_show_debug_messages1 = true;
        else if (param == "--show_debug_show_perifery")         m_show_debug_perifery = true;
        else if (param == "--text_output_to_console")           m_text_output_to_console = true;
        else if (param == "--state_monitor")                    m_state_monitor = true;
        else if (param == "--enable_in_game_debug")             m_enable_in_game_debug = true;
        else if (param == "--kill_move_and_rotation")           m_kill_move_and_rotation = true;
        else if (param == "--use_old_map_drawing")              m_use_old_map_drawing = true;
        else if (param == "--vulkan_validation")                m_vulkan_validation = true;
        else if (param == "--mc1_follow_fix")                   m_mc1_follow_fix = 1; // MC1 / HW: the fixed creature chain
        else if (param == "--no_mc1_follow_fix")                m_mc1_follow_fix = 0; // over mc1FollowFix of config.json
        else if (param == "-game" || param == "--game") {
            std::string game = (p + 1 != params.cend()) ? *(++p) : "";
            std::transform(game.begin(), game.end(), game.begin(), [](unsigned char c) { return (char)std::tolower(c); });
            if (game == "mc1")
                m_game_type = GameType::MC1;
            else if (game == "mc1hw")
                m_game_type = GameType::MC1HW;
            else if (game == "select")
                m_game_type = GameType::SELECT;
            else if (game == "mc2")
                m_game_type = GameType::MC2;
            else
                std::cout << "Unknown -game value: " << game << ", using mc2\n";
        }
        else if (param == "--memimages_path") {
            m_memimages_path = *(++p);
        }
        else if (param == "--config_file_path") {
            m_config_file_path = *(++p);
        }
		else if (param == "--set_level") {
			std::string levelStr = *(++p);
			uint16_t level = std::stoi(levelStr);
			if (level > -1)
			{
				m_set_level = level;
			}
		}
		else if (param == "--set_max_regressions_steps") {
			std::string maxStepsStr = *(++p);
			int maxSteps = std::stoi(maxStepsStr);
			if (maxSteps > -1)
			{
				m_max_regressions_steps = maxSteps;
			}
		}
		else if (param == "--custom_level") {
			m_custom_level_path = *(++p);
		}
		else if ((param == "--dlc" || param == "--check-dlc" || param == "--pack-dlc" || param == "--unpack-dlc") && p + 1 != params.cend()) {
			m_dlc_path = *(++p);
			m_dlc_tool = param == "--dlc" ? "" : param;
		}
		else if (param == "--dlc-level" && p + 1 != params.cend()) {
			m_dlc_level = *(++p);
		}
		else if (param == "-l" || param == "--log_level") {
			m_log_level_str = *(++p);
		}
		else if (param == "--record_file") {
			m_record_file = *(++p);
		}
		else if (param == "--record_folder" && p + 1 != params.cend()) { // a file for each start or load of a level
			m_record_folder = *(++p);
		}
		else if (param == "--play_file") {
			m_play_file = *(++p);
		}
		else if (m_dlc_path.empty() && IsDlcPath(param))
			m_dlc_path = param;
		else
			m_unknown_params.push_back(param); // passed to MC1 (-game mc1/mc1hw/select)
    }
#ifdef _DEBUG
	m_enable_in_game_debug = true;
#endif
}
