// Unit-tests.cpp : This file contains the main function. This is where the program execution starts and ends.
//
#include <chrono>
#include <thread>
#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <vector>
#include <tuple>
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <cstdio>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#define REGTEST_POPEN _popen
#define REGTEST_PCLOSE _pclose
#else
#include <unistd.h>
#define REGTEST_POPEN popen
#define REGTEST_PCLOSE pclose
#endif
#include "regression-tests.h"
#include "../remc2/engine/sequence_codec.h"
#include "../remc2/engine/TextureMaps.h"
#include "../remc1/engine/Mc1Regression.h"
#include "../remc1/engine/Mc1TextureMaps.h"
#include "../remc1/engine/Mc1Hmi.h"
#include "../remc2/portability/port_sdl_sound.h"


enum TestType {
	BeginLevelNoActions = 0,
	AfterloadNoActions = 1,
	BeginLevelWithActions = 2,
	AfterloadWithActions = 3
};

struct type_regtest
{
	std::string name;
	int level = 0;
	int type = BeginLevelNoActions;
	int index = 0;
	int save = 0;
	std::string record;//in memimages/regressions, or in folder
	int steps = 20;
	bool intervalSave = false;
	std::string folder;//record<NNN>: <folder>/level<LLL>/sequence-*
	std::string game;//mc1 / mc1hw: memimages/regressions-<game>/level<NNN> or record<NNN>/level<NNN> (folder), empty MC2
};

// N of <prefix>N, -1 for other names
int FolderNumber(const std::string& name, const std::string& prefix)
{
	if (name.rfind(prefix, 0) != 0 || name.size() == prefix.size() || name.find_first_not_of("0123456789", prefix.size()) != std::string::npos)
		return -1;
	return std::stoi(name.substr(prefix.size()));
}

// frames of sequence-002285FF-00356038 (.bin or .binz)
int SequenceFrames(const std::string& folder)
{
	const std::string name = folder + "/sequence-002285FF-00356038";
	if (std::filesystem::exists(name + ".bin"))
		return (int)(std::filesystem::file_size(name + ".bin") / 224790);
	std::ifstream file(name + ".binz", std::ios::binary);
	if (seqz::Magic(name + ".binz") == 4)//"MC2SEQZ4", u32 frame size, u32 frames
	{
		uint32_t frames = 0;
		file.seekg(12);
		file.read((char*)&frames, 4);
		return (int)frames;
	}
	file.seekg(12);
	int frames = 0;
	uint32_t length = 0;
	while (file.read((char*)&length, 4) && file.seekg(length, std::ios::cur))
		frames++;
	return frames;
}

// "--games mc2" / "--games mc1" / "--games mc1hw": only the tests of MC2, MC1 or HW (each CI separately)
static std::string onlyGames;

// every test of memimages/regressions: level<NNN>, afterloadtest<NNN> (its regtest.txt), record<NNN>/level<LLL>
std::vector<type_regtest> FindRegressionTests(int onlyLevel, int onlyAfterload, int onlyRecord, const std::string& onlyGame = "", int onlyGameLevel = -1)
{
	const bool all = (onlyLevel < 0 && onlyAfterload < 0 && onlyRecord < 0 && onlyGame.empty());
	std::vector<std::pair<std::tuple<int, int, int>, type_regtest>> tests;
	// MC1 and HW: regressions-mc1 / regressions-mc1hw, each level<NNN> with input.rec and reference.binz; the
	// recordings of a player in record<NNN>/level<NNN> ("--mc1 L --record R")
	for (const std::string game : { "mc1", "mc1hw" })
	{
		if (!all && onlyGame != game)
			continue;
		if (!std::filesystem::exists(Mc1RegressionsPath(game)))
			continue;
		for (const auto& entry : std::filesystem::directory_iterator(Mc1RegressionsPath(game)))
		{
			type_regtest test;
			test.name = entry.path().filename().string();
			test.game = game;
			if (const int record = FolderNumber(test.name, "record"); record > 0)
			{
				if (!all && onlyRecord != record)
					continue;
				test.folder = test.name;
				for (const auto& levelFolder : std::filesystem::directory_iterator(entry.path()))
				{
					test.level = FolderNumber(levelFolder.path().filename().string(), "level");
					if (test.level <= 0 || (onlyGameLevel > 0 && onlyGameLevel != test.level))
						continue;
					test.steps = Mc1RegressionFrames(levelFolder.path().string());
					if (test.steps > 0)
						tests.push_back({ { game == "mc1" ? 5 : 6, record, test.level }, test });
				}
				continue;
			}
			if (!all && onlyRecord > 0)
				continue;
			test.level = FolderNumber(test.name, "level");
			if (test.level <= 0 || (onlyGameLevel > 0 && onlyGameLevel != test.level))
				continue;
			test.steps = Mc1RegressionFrames(entry.path().string());
			if (test.steps > 0)
				tests.push_back({ { game == "mc1" ? 3 : 4, test.level, 0 }, test });
		}
	}
	if (all || onlyGame.empty())//MC2
	for (const auto& entry : std::filesystem::directory_iterator(RegressionsPath()))
	{
		const std::string name = entry.path().filename().string();
		type_regtest test;
		test.name = name;
		if ((test.level = FolderNumber(name, "level")) > 0 && (all || (onlyRecord < 0 && onlyLevel == test.level)))
		{
			test.steps = SequenceFrames(entry.path().string());
			tests.push_back({ { 0, test.level, 0 }, test });
		}
		else if ((test.index = FolderNumber(name, "afterloadtest")) > 0 && (all || onlyAfterload == test.index))
		{
			std::ifstream file(entry.path() / "regtest.txt");
			for (std::string token; file >> token;)
			{
				const std::string key = token.substr(0, token.find('='));
				const std::string value = token.substr(token.find('=') + 1);
				if (key == "level") test.level = std::stoi(value);
				if (key == "type") test.type = std::stoi(value);
				if (key == "save") test.save = std::stoi(value);
				if (key == "record") test.record = value;
				if (key == "steps") test.steps = std::stoi(value);
				if (key == "intervalsave") test.intervalSave = value == "1";
			}
			tests.push_back({ { 1, test.index, 0 }, test });
		}
		else if (const int record = FolderNumber(name, "record"); record > 0 && (all || onlyRecord == record))
		{
			test.type = BeginLevelWithActions;
			test.folder = name;
			for (const auto& file : std::filesystem::directory_iterator(entry.path()))
				if (file.is_regular_file())
					test.record = file.path().filename().string();
			for (const auto& levelFolder : std::filesystem::directory_iterator(entry.path()))
			{
				test.level = FolderNumber(levelFolder.path().filename().string(), "level");
				if (test.level <= 0 || (onlyLevel > 0 && onlyRecord > 0 && onlyLevel != test.level))
					continue;
				test.steps = SequenceFrames(levelFolder.path().string());
				tests.push_back({ { 2, record, test.level }, test });
			}
		}
	}
	std::sort(tests.begin(), tests.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	std::vector<type_regtest> result;
	for (const auto& test : tests)
		if (onlyGames.empty() || onlyGames == (test.second.game.empty() ? "mc2" : test.second.game))
			result.push_back(test.second);
	return result;
}

extern bool resaveRecordings;

// onlyLevel / onlyAfterload / onlyRecord select tests (-1 = no selection).  Running one test per
// process keeps the engine's globals from carrying over between tests - run_regtest resets only
// a handful of them.  resave: 1 step of the tests with a recording, which gets the level start saves.
int CountFailedRegressionTests(int onlyLevel = -1, int onlyAfterload = -1, int onlyRecord = -1, bool resave = false, const std::string& onlyGame = "") {
	int numFailedTests = 0;
	for (const auto& test : FindRegressionTests(onlyGame.empty() ? onlyLevel : -1, onlyAfterload, onlyRecord, onlyGame, onlyLevel))
	{
		if (!test.game.empty())
		{
			if (!resave && run_mc1test(test.game, test.level, test.folder) != 0)
				numFailedTests++;
			continue;
		}
		if (resave && test.record.empty())
			continue;
		resaveRecordings = resave;
		if (!unitTestsProgress && !resave)//a test of its own: a bar instead of the lines for the runner
		{
			unitTestsProgress = true;
			unitTestsProgressFrames = test.steps;
		}
		if (run_regtest(test.level, test.type, test.index, test.save, test.record.c_str(), resave ? 1 : test.steps, test.intervalSave, test.folder.c_str()) != 0)
			numFailedTests++;
		if (unitTestsProgressFrames > 0)
		{
			printf("\n");
			unitTestsProgress = false;
			unitTestsProgressFrames = 0;
		}
		resaveRecordings = false;
	}

	// diff in level 22:
	//   the first frame with a diff has it at 0x7dba and the following bytes:
	//      buffer[32186] = 53   adress[32186] = 150
	//      buffer[32187] = 120   adress[32187] = 189
	//      buffer[32194] = 18   adress[32194] = 0
	//      buffer[32195] = 4   adress[32195] = 0
	//   in type_entity_0x6E8E struct_0x6E8E[1000];
	//   size of struct_0x6E8E[1000] is 0x29040 = 168000
	//   168 byte per element
	//   -> diff in the 23rd element struct_0x6E8E[22] at position 140
	//       -> maxMana_0x8C_140 and playerEntityIndex_0x94_148

	// diff in level 25
	// byte_counter_current_objective_box_0x36E04 = 0 instead of 200

	return numFailedTests;
}


// A test keeps its state in the engine globals, so every test needs its own process: the runner
// starts itself with the arguments of one test ("--level 5", "--record 1 --level 2", ...), reads
// what the child prints and draws the progress of the running ones.
struct type_running_test
{
	std::string arguments;
	std::string name;//as the test prints it
	int total = 0;//frames
	std::atomic<int> done{ 0 };
	std::atomic<bool> started{ false };
	std::atomic<bool> printed{ false };
	std::atomic<bool> finished{ false };
	std::atomic<bool> failed{ false };
	std::chrono::steady_clock::time_point start;
	std::atomic<double> startup{ 0 };//seconds until the first frame: loading of the level
	std::atomic<double> duration{ 0 };
	std::string output;
};

std::string TestArguments(const type_regtest& test)
{
	const std::string packed = forcePackedData ? " --packed_data" : "";
	if (!test.game.empty())
		return "--" + test.game + " " + std::to_string(test.level) + (test.folder.empty() ? "" : " --record " + test.folder.substr(6));
	if (!test.folder.empty())
		return "--record " + test.folder.substr(6) + " --level " + std::to_string(test.level) + packed;
	if (test.index > 0)
		return "--afterload " + std::to_string(test.index) + packed;
	return "--level " + std::to_string(test.level) + packed;
}

std::string TestName(const type_regtest& test)
{
	if (!test.game.empty())
		return test.game + (test.folder.empty() ? "" : " " + test.folder) + " level " + std::to_string(test.level);
	if (!test.folder.empty())
		return test.folder + " level " + std::to_string(test.level);
	if (test.index > 0)
		return "afterload " + std::to_string(test.index) + " level " + std::to_string(test.level);
	return "level " + std::to_string(test.level);
}

std::string TimeText(double seconds)
{
	if (seconds < 0 || seconds > 359999)
		seconds = 0;
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", (int)seconds / 3600, ((int)seconds / 60) % 60, (int)seconds % 60);
	return buffer;
}

double SecondsSince(std::chrono::steady_clock::time_point since)
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now() - since).count();
}

// the child of one test: its output is kept, "@PROGRESS <step>" only moves its progress
void RunTestProcess(const std::string& exePath, type_running_test& test)
{
	test.start = std::chrono::steady_clock::now();
	test.started = true;
	// _popen runs cmd /c, which drops the outer quotes; sh keeps them (the whole line one word, "not found")
#ifdef _WIN32
	const std::string command = "\"\"" + exePath + "\" " + test.arguments + " --progress 2>&1\"";
#else
	const std::string command = "\"" + exePath + "\" " + test.arguments + " --progress 2>&1";
#endif
	FILE* pipe = REGTEST_POPEN(command.c_str(), "r");
	if (pipe == nullptr)
	{
		test.failed = true;
		test.finished = true;
		return;
	}
	char line[4096];
	while (fgets(line, sizeof(line), pipe) != nullptr)
	{
		if (strncmp(line, "@PROGRESS ", 10) == 0)
		{
			if (test.done == 0)
				test.startup = SecondsSince(test.start);
			test.done = atoi(line + 10);
		}
		else
			test.output += line;
	}
	const int exitCode = REGTEST_PCLOSE(pipe);
	test.failed = exitCode != 0 || test.output.find("- OK") == std::string::npos;
	test.duration = SecondsSince(test.start);
	test.done = test.total;
	test.finished = true;
}

void EnableAnsiColours()
{
#ifdef _WIN32
	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	if (GetConsoleMode(console, &mode))
		SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}

// a log instead of a console (GitHub Actions, redirected output): every redraw of the bars would stay
// in it as new lines, so the runner prints a line per finished test and the progress by 5 %
bool PlainProgress()
{
	if (getenv("GITHUB_ACTIONS") || getenv("CI"))
		return true;
#ifdef _WIN32
	DWORD mode = 0;
	return !GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
#else
	return !isatty(fileno(stdout));
#endif
}

int ConsoleWidth()
{
#ifdef _WIN32
	CONSOLE_SCREEN_BUFFER_INFO info;
	if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
		return info.srWindow.Right - info.srWindow.Left + 1;
#endif
	return 80;
}

std::string ProgressBar(double part, int width)
{
	const int full = (int)(part * width + 0.5);
	return "[" + std::string(full, '=') + std::string(width - full > 0 ? width - full : 0, '.') + "]";
}

// time left of the whole run: the frames per second of one job and the start of a level, spread over the jobs
double SecondsLeft(const std::vector<std::unique_ptr<type_running_test>>& tests, int jobs)
{
	double jobSeconds = 0, startupSeconds = 0;
	int frames = 0, startups = 0;
	for (const auto& test : tests)
		if (test->started)
		{
			const double elapsed = test->finished ? test->duration.load() : SecondsSince(test->start);
			const double startup = test->startup.load();
			jobSeconds += elapsed - startup;
			frames += test->done;
			if (startup > 0)
			{
				startupSeconds += startup;
				startups++;
			}
		}
	if (frames <= 0 || jobSeconds <= 0)
		return 0;
	const double rate = frames / jobSeconds;//frames per second of one job
	const double startupTime = startups > 0 ? startupSeconds / startups : 0;

	std::vector<double> freeAt;
	for (const auto& test : tests)
		if (test->started && !test->finished)
		{
			const double elapsed = SecondsSince(test->start);
			const double left = (test->total - test->done) / rate + (test->done > 0 ? 0 : std::max(0.0, startupTime - elapsed));
			freeAt.push_back(left);
		}
	while ((int)freeAt.size() < jobs)
		freeAt.push_back(0);
	std::vector<int> pending;
	for (const auto& test : tests)
		if (!test->started)
			pending.push_back(test->total);
	std::sort(pending.begin(), pending.end(), std::greater<int>());
	for (const int total : pending)
	{
		auto first = std::min_element(freeAt.begin(), freeAt.end());
		*first += startupTime + total / rate;
	}
	return *std::max_element(freeAt.begin(), freeAt.end());
}

// the lines under the finished tests: one for every running test and one for all of them
std::vector<std::string> StatusLines(const std::vector<std::unique_ptr<type_running_test>>& tests,
	std::chrono::steady_clock::time_point start, int spin, int jobs)
{
	static const char spinner[] = "|/-\\";
	std::vector<std::string> lines;
	int framesDone = 0, finished = 0;
	std::string marks;
	for (const auto& test : tests)
	{
		framesDone += test->done;
		if (test->finished)
		{
			finished++;
			marks += test->failed ? 'X' : '#';
		}
		else
			marks += test->started ? spinner[spin % 4] : '.';
		if (test->started && !test->finished)
		{
			const double elapsed = SecondsSince(test->start);
			const int done = test->done;
			const double startup = test->startup.load();
			const double left = done > 0 ? (elapsed - startup) * (test->total - done) / done : 0;
			char buffer[256];
			snprintf(buffer, sizeof(buffer), "  %-22s %s %5d/%-5d frames, %5d left, %s elapsed, %s left",
				test->name.c_str(), ProgressBar(test->total > 0 ? (double)done / test->total : 0, 20).c_str(),
				done, test->total, test->total - done, TimeText(elapsed).c_str(), TimeText(left).c_str());
			lines.push_back(buffer);
		}
	}
	const double elapsed = SecondsSince(start);
	const double left = SecondsLeft(tests, jobs);
	char buffer[256];
	snprintf(buffer, sizeof(buffer), " %d/%d tests, %s elapsed, %s left",
		finished, (int)tests.size(), TimeText(elapsed).c_str(), TimeText(left).c_str());
	// a line longer than the console wraps and the redraw would count one line less
	const size_t width = ConsoleWidth() - 1;
	for (std::string& line : lines)
		if (line.size() > width)
			line.resize(width);
	for (size_t from = 0; from < marks.size(); from += width)
		lines.push_back(marks.substr(from, width));
	if (lines.back().size() + strlen(buffer) <= width)
		lines.back() += buffer;
	else
		lines.push_back(std::string(buffer).substr(1, width));
	return lines;
}

// "level 2" before "level 10": the numbers in the names by their value
bool NaturalLess(const std::string& a, const std::string& b)
{
	size_t i = 0, j = 0;
	while (i < a.size() && j < b.size())
	{
		if (isdigit((unsigned char)a[i]) && isdigit((unsigned char)b[j]))
		{
			size_t ei = i, ej = j;
			while (ei < a.size() && isdigit((unsigned char)a[ei])) ei++;
			while (ej < b.size() && isdigit((unsigned char)b[ej])) ej++;
			const long long na = std::stoll(a.substr(i, ei - i)), nb = std::stoll(b.substr(j, ej - j));
			if (na != nb)
				return na < nb;
			i = ei;
			j = ej;
		}
		else
		{
			if (a[i] != b[j])
				return a[i] < b[j];
			i++;
			j++;
		}
	}
	return a.size() - i < b.size() - j;
}

// tests in parallel; their outputs are printed in the order of the tests, as a single run prints them
int RunTestsInParallel(const std::vector<type_regtest>& list, int jobs, const std::string& exePath)
{
	EnableAnsiColours();
	std::vector<std::unique_ptr<type_running_test>> tests;
	for (const auto& test : list)
	{
		auto running = std::make_unique<type_running_test>();
		running->arguments = TestArguments(test);
		running->name = TestName(test);
		running->total = test.steps;
		tests.push_back(std::move(running));
	}

	std::vector<size_t> order(tests.size());//the longest tests first, they decide the whole time
	for (size_t i = 0; i < order.size(); i++)
		order[i] = i;
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return tests[a]->total > tests[b]->total; });

	const auto start = std::chrono::steady_clock::now();
	std::atomic<size_t> next{ 0 };
	std::vector<std::thread> workers;
	for (int i = 0; i < jobs; i++)
		workers.emplace_back([&]()
			{
				for (size_t index = next++; index < order.size(); index = next++)
					RunTestProcess(exePath, *tests[order[index]]);
			});

	size_t printed = 0;
	int spin = 0, statusLines = 0;
	if (PlainProgress())
	{
		long long framesAll = 0;
		for (const auto& test : tests)
			framesAll += test->total;
		int percentPrinted = 0;
		while (printed < tests.size())
		{
			for (const auto& test : tests)
				if (test->finished && !test->printed.exchange(true))
				{
					printed++;
					if (test->failed)
						printf("%s", test->output.c_str());
					printf("  %-22s %-6s %6d frames in %s  (%d/%d tests)\n", test->name.c_str(), test->failed ? "FAILED" : "OK",
						test->total, TimeText(test->duration.load()).c_str(), (int)printed, (int)tests.size());
				}
			long long framesDone = 0;
			for (const auto& test : tests)
				framesDone += test->done;
			const int percent = framesAll > 0 ? (int)(framesDone * 100 / framesAll) : 100;
			if (percent >= percentPrinted + 5)
			{
				percentPrinted = percent - percent % 5;
				printf(" progress %d %%, %s elapsed, %s left\n", percentPrinted, TimeText(SecondsSince(start)).c_str(),
					TimeText(SecondsLeft(tests, jobs)).c_str());
			}
			fflush(stdout);
			std::this_thread::sleep_for(std::chrono::milliseconds(1000));
		}
	}
	while (printed < tests.size())
	{
		for (int i = 0; i < statusLines; i++)
			printf("\r\033[1A\033[2K");
		statusLines = 0;
		for (const auto& test : tests)//above the bars only the failed tests, as they finish
			if (test->finished && !test->printed.exchange(true))
			{
				if (test->failed)
				{
					printf("%s", test->output.c_str());
					printf("  %-22s FAILED %d frames in %s\n\n", test->name.c_str(), test->total, TimeText(test->duration.load()).c_str());
				}
				printed++;
			}
		const std::vector<std::string> lines = StatusLines(tests, start, spin++, jobs);
		for (const std::string& line : lines)
			printf("%s\n", line.c_str());
		statusLines = (int)lines.size();
		fflush(stdout);
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
	}
	for (std::thread& worker : workers)
		worker.join();

	std::vector<const type_running_test*> sorted;//every test at the end, by name
	for (const auto& test : tests)
		sorted.push_back(test.get());
	std::sort(sorted.begin(), sorted.end(), [](const type_running_test* a, const type_running_test* b) { return NaturalLess(a->name, b->name); });
	printf("\n");
	FILE* summary = fopen((get_exe_path() + "/regression-summary.txt").c_str(), "wt");//the same list for reading afterwards
	for (const type_running_test* test : sorted)
	{
		char line[256];
		snprintf(line, sizeof(line), "  %-22s %-6s %6d frames in %s\n", test->name.c_str(), test->failed ? "FAILED" : "OK",
			test->total, TimeText(test->duration.load()).c_str());
		printf("%s", line);
		if (summary) fputs(line, summary);
	}
	if (summary) fclose(summary);

	int failed = 0;
	for (const auto& test : tests)
		if (test->failed)
			failed++;
	return failed;
}

// the old "MC2SEQZ1" sequences of memimages/regressions become "MC2SEQZ4" (sequence_codec.h), each
// only after it gives the same frames; the tests of a run then start on the new ones
void UpgradeSequences(int jobs)
{
	std::vector<std::string> old;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(RegressionsPath()))
		if (entry.is_regular_file() && entry.path().extension() == ".binz" && seqz::Magic(entry.path().string()) == 1)
			old.push_back(entry.path().string());
	if (old.empty())
		return;
	printf("Converting %d sequences to MC2SEQZ4...\n", (int)old.size());
	std::atomic<size_t> next{ 0 };
	std::atomic<int> done{ 0 };
	std::atomic<long long> before{ 0 }, after{ 0 };
	std::mutex print;
	std::vector<std::thread> workers;
	for (int i = 0; i < jobs; i++)
		workers.emplace_back([&]()
			{
				for (size_t index = next++; index < old.size(); index = next++)
				{
					const long long size = (long long)std::filesystem::file_size(old[index]);
					const bool ok = seqz::UpgradeToZ4(old[index]);
					before += size;
					after += (long long)std::filesystem::file_size(old[index]);
					std::lock_guard<std::mutex> lock(print);
					done++;
					if (!ok)
						printf("\r  NOT converted (kept as it was): %s\n", old[index].c_str());
					printf("\r  %d/%d", done.load(), (int)old.size());
					fflush(stdout);
				}
			});
	for (std::thread& worker : workers)
		worker.join();
	printf("\r  %d sequences: %.1f MB -> %.1f MB\n", (int)old.size(), before / 1048576.0, after / 1048576.0);
	fflush(stdout);
}

int main(int argc, char** argv)
{
	//if (CommandLineParams.DoShowDebugMessages1()) -- for suppress messages
	int numFailedTests = 0;

	InitializeLogging(spdlog::level::info);
	// "--level N" or "--afterload N" runs just that test, "--record N [--level L]" the levels of recording N,
	// "--resave" with them rewrites the level start saves of their recordings,
	// "--packed_data" uses only data/data.binz as GitHub Actions (automatic when CD_Files is missing),
	// "--games mc2|mc1|mc1hw" only MC2, MC1 or HW
	int onlyLevel = -1;
	int onlyAfterload = -1;
	int onlyRecord = -1;
	bool resave = false;
	int jobs = (int)std::thread::hardware_concurrency() / 2;
	// "--make_tmaps_meta <CD_Files/DATA> <out>": TMAPSMETA.DAT of data/data.binz from the TMAPS?-0.DAT/TAB of the game
	if (argc == 4 && std::string(argv[1]) == "--make_tmaps_meta")
		return WriteTmapsMeta(argv[2], argv[3]) ? 0 : 1;
	// "--make_mc1_tmaps_meta <MC1/DATA> <out>": data/tmapsmeta.dat of data/mc1data.binz from the tmaps of MC1 and HW
	if (argc == 4 && std::string(argv[1]) == "--make_mc1_tmaps_meta")
		return WriteMc1TmapsMeta(argv[2], argv[3]) ? 0 : 1;
	// "--record_mc1_music <MC1/DATA> <folder of the AWE32 ROM> <out> [song]": the ogg music of MC1 / HW recorded as wav
	// (song: only the files starting by it, e.g. 001)
	if ((argc == 5 || argc == 6) && std::string(argv[1]) == "--record_mc1_music")
	{
		awe32RomFolder = argv[3];
		std::string error;
		if (!LocateAwe32Rom(error))
		{
			Logger->error("{}", error);
			return 1;
		}
		return Mc1RecordMusic(argv[2], argv[4], argc == 6 ? argv[5] : "") ? 0 : 1;
	}
	// "--pack_mc1 <dumps of DOSBox> <reference.binz> <frames between the dumps>": the reference of an MC1 / HW test
	if (argc == 5 && std::string(argv[1]) == "--pack_mc1")
		return PackMc1Reference(argv[2], argv[3], (uint32_t)atoi(argv[4])) ? 0 : 1;
	std::string onlyGame;//--mc1 N / --mc1hw N: the MC1 / HW test of level N
	for (int a = 1; a < argc; a++)
	{
		if (std::string(argv[a]) == "--resave") resave = true;
		if (std::string(argv[a]) == "--progress") unitTestsProgress = true;
		if (std::string(argv[a]) == "--packed_data") forcePackedData = true;//as without the game data (GitHub Actions)
		if (std::string(argv[a]) == "--compare_from" && a + 1 < argc) unitTestsCompareFrom = atoi(argv[a + 1]);
		if (a + 1 >= argc) continue;
		if (std::string(argv[a]) == "--level") onlyLevel = atoi(argv[a + 1]);
		if (std::string(argv[a]) == "--afterload") onlyAfterload = atoi(argv[a + 1]);
		if (std::string(argv[a]) == "--record") onlyRecord = atoi(argv[a + 1]);
		if (std::string(argv[a]) == "--jobs") jobs = atoi(argv[a + 1]);
		if (std::string(argv[a]) == "--games") onlyGames = argv[a + 1];
		if (std::string(argv[a]) == "--mc1" || std::string(argv[a]) == "--mc1hw")
		{
			onlyGame = std::string(argv[a]).substr(2);
			onlyLevel = atoi(argv[a + 1]);
		}
	}
	if (jobs < 1)
		jobs = 1;
	if (!unitTestsProgress)//not in a process of the parallel run, its runner has done it
		UpgradeSequences(jobs);
	// without a selection: every test in its own process, "--jobs 1" one after another
	if (onlyLevel < 0 && onlyAfterload < 0 && onlyRecord < 0 && onlyGame.empty() && !resave && jobs > 1)
		numFailedTests += RunTestsInParallel(FindRegressionTests(-1, -1, -1), jobs, argv[0]);
	else
		numFailedTests += CountFailedRegressionTests(onlyLevel, onlyAfterload, onlyRecord, resave, onlyGame);

	if (numFailedTests == 0)
	{
		Logger->info("All tests passed");
	}
	else
	{
		Logger->error("{} tests failed!", numFailedTests);
	}	

	Logger->flush();
	return numFailedTests;
}