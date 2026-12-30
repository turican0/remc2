#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "../../remc2/dlc/DlcApi.h"

using namespace Mcs;

namespace
{
	using Strings = std::vector<std::string>;

	std::string Show(const Value& value)
	{
		switch (value.type)
		{
		case Type::Null: return "null";
		case Type::Int: return std::to_string(value.x);
		case Type::Bool: return value.x ? "true" : "false";
		case Type::Text: return *value.text;
		case Type::Pos: return std::to_string(value.x) + "/" + std::to_string(value.y) + "/" + std::to_string(value.z);
		case Type::Entity: return "#" + std::to_string(value.entity.index);
		case Type::List:
		{
			std::string text = "[";
			for (const Value& item : *value.list)
				text += (text.size() > 1 ? " " : "") + Show(item);
			return text + "]";
		}
		}
		return "?";
	}

	// A game made of a log, numbers and sets.
	class FakeHost : public Host
	{
	public:
		Strings log;
		std::set<uint32_t> living = { 1, 2 }; // 1 is self, 2 the player
		std::map<std::string, Value> properties; // "1.life"
		std::map<std::string, Value> results; // of the functions
		std::map<std::string, int> waits;
		std::function<void(const std::string&, Instance&)> onCall;
		int time = 0;

		static Value Thing(uint32_t index) { EntityRef entity; entity.index = index; return Value::Entity(entity); }
		bool Alive(EntityRef entity) override { return living.count(entity.index) != 0; }

		Value GetValue(Instance&, int value) override
		{
			const std::string& name = DlcApi().values[value].name;
			return name == "self" ? Thing(1) : name == "player" ? Thing(2) : name == "players" ? Value::List({ Thing(2) }) : Value::Int(time);
		}

		static std::string Key(EntityRef entity, int property) { return std::to_string(entity.index) + "." + DlcApi().properties[property].name; }
		Value GetProperty(Instance&, EntityRef entity, int property) override { return properties[Key(entity, property)]; }
		void SetProperty(Instance&, EntityRef entity, int property, const Value& value) override { properties[Key(entity, property)] = value; }

		CallResult Call(Instance& script, int function, const std::vector<Value>& arguments) override
		{
			const std::string& name = DlcApi().functions[function].name;
			Note(name, arguments);
			if (onCall)
				onCall(name, script);
			CallResult result;
			result.value = results[name];
			result.wait = waits[name];
			return result;
		}

		Value CallMethod(Instance&, EntityRef, int method, const std::vector<Value>& arguments) override
		{
			Note("." + DlcApi().methods[method].name, arguments);
			return results["." + DlcApi().methods[method].name];
		}

		void Native(Instance&, int event, const std::vector<Value>& arguments) override { Note("native " + DlcApi().events[event].name, arguments); }

	private:
		void Note(const std::string& name, const std::vector<Value>& arguments)
		{
			std::string text = name == "log" ? "" : name;
			for (const Value& value : arguments)
				text += (text.empty() ? "" : " ") + Show(value);
			log.push_back(text);
		}
	};

	std::shared_ptr<const Program> CompileText(const std::string& text, std::vector<Error>& errors, Kind kind = Kind::Creature,
		const std::map<std::string, std::string>& files = {})
	{
		return Compile("main.mcs", [&](const std::string& path, std::string& out)
			{
				if (path == "main.mcs")
				{
					out = text;
					return true;
				}
				const auto file = files.find(path);
				if (file != files.end())
					out = file->second;
				return file != files.end();
			}, DlcApi(), kind, errors);
	}

	// Script with its game; the time goes by Ticks().
	struct Play
	{
		FakeHost host;
		Machine machine{ host, DlcApi(), 1 };
		std::shared_ptr<const Program> program;
		std::unique_ptr<Instance> script;

		explicit Play(const std::string& text, Kind kind = Kind::Creature, const std::map<std::string, std::string>& files = {})
		{
			std::vector<Error> errors;
			program = CompileText(text, errors, kind, files);
			for (const Error& error : errors)
				ADD_FAILURE() << error.Text();
			if (program)
				script = std::make_unique<Instance>(machine, program);
		}

		Play& Start() { script->Start(DlcApi().FindEvent(program->kind == Kind::Level ? "start" : "spawn")); return *this; }
		Play& Ticks(int count) { for (int i = 0; i < count; i++) { host.time++; script->Tick(); } return *this; }
		void Send(const std::string& event, std::vector<Value> arguments = {}) { script->Send(DlcApi().FindEvent(event), std::move(arguments)); }
		std::string Failure() const { return script->Failed() ? script->LastError().Text() : ""; }
	};

	Strings Logged(const std::string& body)
	{
		std::string text = "on spawn:\n";
		std::istringstream lines(body);
		for (std::string line; std::getline(lines, line);)
			text += "    " + line + "\n";
		Play play(text);
		if (!play.program)
			return { "not compiled" };
		play.Start();
		if (play.script->Failed())
			play.host.log.push_back(play.Failure());
		return play.host.log;
	}

	std::string FirstError(const std::string& text, Kind kind = Kind::Creature)
	{
		std::vector<Error> errors;
		const auto program = CompileText(text, errors, kind);
		EXPECT_EQ(program == nullptr, !errors.empty());
		return errors.empty() ? "" : errors[0].Text().substr(9); // without "main.mcs:"
	}

	std::string Documentation()
	{
		std::ifstream file(std::filesystem::path(__FILE__).parent_path() / ".." / ".." / "docs" / "dlc-format.md", std::ios::binary);
		std::stringstream text;
		text << file.rdbuf();
		std::string result = text.str();
		result.erase(std::remove(result.begin(), result.end(), '\r'), result.end());
		return result;
	}
}

// ---- values and statements ----

TEST(McsScript, Arithmetic)
{
	EXPECT_EQ(Logged("log(2 + 3 * 4)\nlog((2 + 3) * 4)\nlog(-7 / 2)\nlog(-7 % 2)\nlog(7 % -2)\nlog(1 << 4 | 3)\nlog(6 & 3 ^ 1)\nlog(-16 >> 2)\nlog(0xFF)\nlog(- - 5)"),
		(Strings{ "14", "20", "-3", "-1", "1", "19", "3", "-4", "255", "5" }));
}

TEST(McsScript, OrderOfOperators)
{
	EXPECT_EQ(Logged("log(20 - 5 - 3)\nlog(100 / 5 / 2 * 3)\nlog(1 | 2 ^ 3 & 6)\nlog(1 + 2 << 3 - 1)\nlog(-2 * -3 + 4 % 3)\nlog(5 - 2 * 3 - 1)\nlog(1 << 2 << 3)\nlog(7 & 3 | 8)\nlog(1 + 1 == 2 and 3 > 2 or false)"),
		(Strings{ "12", "30", "1", "12", "7", "-2", "32", "11", "true" }));
}

TEST(McsScript, ArithmeticWraps)
{
	EXPECT_EQ(Logged("var big = 2147483647\nlog(big + 1)\nvar low = big + 1\nlog(-low)\nlog(low / -1)\nlog(low % -1)\nlog(abs(low))\nlog(big * 2)\nlog(0xFFFFFFFF)"),
		(Strings{ "-2147483648", "-2147483648", "-2147483648", "0", "-2147483648", "-2", "-1" }));
}

TEST(McsScript, Times)
{
	EXPECT_EQ(Logged("log(10s)\nlog(500ms)\nlog(1ms)\nlog(51ms)\nlog(0s)"), (Strings{ "200", "10", "1", "2", "0" }));
}

TEST(McsScript, LogicDoesNotRunTheRightSide)
{
	Play play("func yes():\n    log(\"yes\")\n    return true\non spawn:\n    if false and yes():\n        log(1)\n    if true or yes():\n        log(2)\n    if not false and yes():\n        log(3)\n");
	play.Start();
	EXPECT_EQ(play.host.log, (Strings{ "2", "yes", "3" }));
}

TEST(McsScript, IfElifElse)
{
	Play play("func name(n):\n    if n < 0:\n        return \"minus\"\n    elif n == 0:\n        return \"zero\"\n    elif n == 1:\n        return \"one\"\n    else:\n        return \"more\"\non spawn:\n    for n in -1..2:\n        log(name(n))\n");
	play.Start();
	EXPECT_EQ(play.host.log, (Strings{ "minus", "zero", "one", "more" }));
}

TEST(McsScript, Loops)
{
	EXPECT_EQ(Logged("for i in 1..5:\n    if i == 2:\n        continue\n    if i == 4:\n        break\n    log(i)\nfor i in 3..2:\n    log(\"never\")\nvar n = 3\nwhile n > 0:\n    n -= 1\n    if n == 1:\n        continue\n    log(n)"),
		(Strings{ "1", "3", "2", "0" }));
	EXPECT_EQ(Logged("var n = 0\nfor i in 2147483645..2147483647:\n    n += 1\nlog(n)"), (Strings{ "3" }));
	EXPECT_EQ(Logged("for a in 1..2:\n    for b in [\"x\", \"y\"]:\n        log(b + a)"), (Strings{ "x1", "y1", "x2", "y2" }));
}

TEST(McsScript, Lists)
{
	EXPECT_EQ(Logged("var a = [1, 2, 3]\nvar b = a\nb[1] = 20\nb[2] += 5\nlog(a)\nlog(b)\na = append(a, 4)\nlog(len(a))\nlog(a[3])\nlog(a == [1, 2, 3, 4])\nlog([])"),
		(Strings{ "[1 2 3]", "[1 20 8]", "4", "4", "true", "[]" }));
}

TEST(McsScript, Texts)
{
	EXPECT_EQ(Logged("log(\"a\\\"b\\\\\")\nlog(\"gate_\" + 7)\nlog(\"a\" == \"a\")\nlog(\"a\" != \"b\")\nlog(\"1\" == 1)\nlog(\"\xC5\xBE\") # comment \"x\""),
		(Strings{ "a\"b\\", "gate_7", "true", "true", "false", "\xC5\xBE" }));
}

TEST(McsScript, VariablesOfABlockEndWithIt)
{
	EXPECT_EQ(Logged("if true:\n    var a = 1\n    log(a)\nvar a = 2\nlog(a)"), (Strings{ "1", "2" }));
}

TEST(McsScript, PropertiesAndPlaces)
{
	Play play("on spawn:\n    self.life = 10\n    self.life -= 3\n    log(self.life)\n    self.pos = marker(\"a\")\n    log(self.pos.x + self.pos.y)\n");
	play.host.results["marker"] = Value::Pos(100, 20, 3);
	play.Start();
	EXPECT_EQ(play.host.log, (Strings{ "7", "marker a", "120" }));
}

TEST(McsScript, DeadThingIsNull)
{
	Play play("var other = null\non spawn:\n    other = create(\"mc2:goat\", self.pos)\n    log(other == null)\non tick:\n    log(other == null)\n");
	play.host.living.insert(5);
	play.host.results["create"] = FakeHost::Thing(5);
	play.Start();
	play.host.living.erase(5);
	play.Ticks(1);
	EXPECT_EQ(play.host.log, (Strings{ "create mc2:goat null", "false", "true" }));
}

TEST(McsScript, RandomIsDescribedInTheDocumentation)
{
	Play play("on spawn:\n    for i in 1..3:\n        log(rand(1000))\n");
	play.Start();
	uint32_t r = 1;
	Strings expected;
	for (int i = 0; i < 3; i++)
	{
		r = (9377 * r + 9439) % 65536;
		expected.push_back(std::to_string(r % 1000));
	}
	EXPECT_EQ(play.host.log, expected);
}

TEST(McsScript, ConstantsAndFilesOfUse)
{
	const std::map<std::string, std::string> files = { { "lib/a.mcs", "use \"lib/b.mcs\"\nconst A = B * 2\nfunc twice(n):\n    return n * 2\n" }, { "lib/b.mcs", "use \"lib/a.mcs\"\nconst B = TILE / 2\n" } };
	Play play("use \"lib/a.mcs\"\nconst C = A + 1\nvar v = twice(C)\non spawn:\n    log(v)\n", Kind::Creature, files);
	play.Start();
	EXPECT_EQ(play.host.log, (Strings{ "514" }));
}

// ---- time and states ----

TEST(McsScript, WaitSleeps)
{
	Play play("on spawn:\n    log(level.time)\n    wait 3\n    log(level.time)\n    wait 0\n    log(level.time)\n    for i in 1..2:\n        wait 1\n        log(level.time)\n");
	play.Start().Ticks(10);
	EXPECT_EQ(play.host.log, (Strings{ "0", "3", "3", "4", "5" }));
}

TEST(McsScript, WaitUntil)
{
	Play play("var go = false\non spawn:\n    wait until go\n    log(level.time)\n    wait until false, 4\n    log(level.time)\n    wait until true, 4\n    log(level.time)\non message(name, value):\n    go = value\n");
	play.Start().Ticks(4);
	play.Send("message", { Value::Text("go"), Value::Bool(true) });
	play.Ticks(10);
	EXPECT_EQ(play.host.log, (Strings{ "5", "9", "9" }));
}

TEST(McsScript, WaitInsideAFunction)
{
	Play play("func pause(n):\n    wait n\n    return level.time\non spawn:\n    log(pause(2) + pause(3))\n");
	play.Start().Ticks(10);
	EXPECT_EQ(play.host.log, (Strings{ "7" }));
}

TEST(McsScript, SayWaitsForTheLine)
{
	Play play("on start:\n    say(\"intro\")\n    log(level.time)\n", Kind::Level);
	play.host.waits["say"] = 6;
	play.Start().Ticks(10);
	EXPECT_EQ(play.host.log, (Strings{ "say intro", "6" }));
}

TEST(McsScript, OrderInATick)
{
	Play play("on spawn:\n    wait 1\n    log(\"first\")\non touch(other):\n    log(\"touch\")\n    wait 0\nwhen level.time == 1:\n    log(\"when\")\non tick:\n    log(\"tick\")\n");
	play.Start();
	play.Send("touch", { Value() });
	play.Ticks(1);
	EXPECT_EQ(play.host.log, (Strings{ "touch", "when", "tick", "first" }));
}

TEST(McsScript, WhenAndWhenever)
{
	Play play("var on_now = false\nwhen on_now:\n    log(\"when\")\nwhenever on_now:\n    log(\"whenever\")\non message(name, value):\n    on_now = value\n");
	play.Start();
	for (const bool value : { true, true, false, true })
	{
		play.Send("message", { Value::Text("x"), Value::Bool(value) });
		play.Ticks(2);
	}
	EXPECT_EQ(play.host.log, (Strings{ "when", "whenever", "whenever" }));
}

TEST(McsScript, States)
{
	Play play("state one:\n    on enter:\n        log(\"enter one\")\n        wait 2\n        goto two\n        log(\"never\")\n    on exit:\n        log(\"exit one\")\n    on touch(other):\n        wait 5\n        log(\"ended with the state\")\nstate two:\n    on enter:\n        log(\"enter two\")\n    when level.time >= 4:\n        goto one\non touch(other):\n    log(\"outside\")\n");
	play.Start();
	EXPECT_EQ(play.script->StateName(), "one");
	play.Send("touch", { Value() });
	play.Ticks(3);
	EXPECT_EQ(play.script->StateName(), "two");
	play.Send("touch", { Value() });
	play.Ticks(1);
	EXPECT_EQ(play.host.log, (Strings{ "enter one", "exit one", "enter two", "outside", "enter one" }));
	play.Ticks(10);
	EXPECT_EQ(play.Failure(), "");
}

TEST(McsScript, WhenIsArmedAgainWithTheState)
{
	Play play("var n = 0\nstate a:\n    when true:\n        n += 1\n        goto b\nstate b:\n    on enter:\n        wait 1\n        goto a\n");
	play.Start().Ticks(20);
	EXPECT_EQ(Show(*play.script->Global("n")), "10");
}

TEST(McsScript, GotoFromAFunctionEndsTheHandler)
{
	Play play("func leave():\n    goto b\nstate a:\n    on tick:\n        leave()\n        log(\"never\")\nstate b:\n    on enter:\n        log(\"b\")\n");
	play.Start().Ticks(3);
	EXPECT_EQ(play.host.log, (Strings{ "b" }));
}

TEST(McsScript, NativeHasTheArgumentsOfTheEvent)
{
	Play play("on hit(amount, source):\n    amount = 0\n    native()\non death:\n    native()\n");
	play.Start();
	EXPECT_TRUE(play.script->Dispatch(DlcApi().FindEvent("hit"), { Value::Int(50), FakeHost::Thing(2) }));
	EXPECT_TRUE(play.script->Dispatch(DlcApi().FindEvent("death"), { FakeHost::Thing(2) }));
	EXPECT_FALSE(play.script->Dispatch(DlcApi().FindEvent("touch"), { FakeHost::Thing(2) }));
	EXPECT_EQ(play.host.log, (Strings{ "native hit 50 #2", "native death #2" }));
}

TEST(McsScript, StopFromAFunctionOfTheGame)
{
	Play play("on tick:\n    remove(self)\n    log(\"never\")\n");
	play.host.onCall = [](const std::string& name, Instance& script) { if (name == "remove") script.Stop(); };
	play.Start().Ticks(3);
	EXPECT_EQ(play.host.log, (Strings{ "remove #1" }));
	EXPECT_EQ(play.Failure(), "");
}

TEST(McsScript, HandlerStartedInsideAHandler)
{
	// damage() hits the thing itself and its hit handler leaves the state of the running tick
	Play play("state a:\n    on tick:\n        damage(self, 1)\n        log(\"rest of the tick\")\n        goto a\n    on hit(amount, source):\n        goto b\nstate b:\n    on enter:\n        log(\"b\")\n");
	play.host.onCall = [](const std::string& name, Instance& script)
	{
		if (name == "damage")
			script.Dispatch(DlcApi().FindEvent("hit"), { Value::Int(1), Value() });
	};
	play.Start().Ticks(1);
	EXPECT_EQ(play.script->StateName(), "b");
	EXPECT_EQ(play.host.log, (Strings{ "damage #1 1", "b", "rest of the tick" }));
}

// ---- errors ----

TEST(McsScript, ErrorsOfTheText)
{
	const std::vector<std::pair<std::string, std::string>> cases = {
		{ "on tick:\n    wait 1s\n", "2:5: wait is not allowed in on tick" },
		{ "on tick:\n    say(\"a\")\n", "2:5: say waits, it is not allowed in on tick" },
		{ "func a():\n    b()\nfunc b():\n    wait 1\non death:\n    a()\n", "6:5: a waits, it is not allowed in on death" },
		{ "func w():\n    wait 1\n    return true\nwhen w():\n    pass\n", "4:6: w waits, it is not allowed in a condition" },
		{ "state a:\n    on exit:\n        goto a\n", "3:14: goto is not allowed here" },
		{ "state a:\n    on enter:\n        goto b\n", "3:14: unknown state b" },
		{ "on tick:\n\tpass\n", "2:1: tab in the indentation, use four spaces" },
		{ "on tick:\n  pass\n", "2:1: the indentation must be four spaces deeper" },
		{ "on tick:\npass\n", "2:1: expected a block with four more spaces, found 'pass'" },
		{ "on tick\n    pass\n", "1:8: expected ':', found the end of the line" },
		{ "on tack:\n    pass\n", "1:4: unknown event tack" },
		{ "on start:\n    pass\n", "1:4: the event start does not come to this kind of script" },
		{ "on enter:\n    pass\n", "1:4: on enter belongs into a state" },
		{ "on hit(a):\n    pass\n", "1:4: on hit has 2 arguments" },
		{ "on tick:\n    pass\non tick:\n    pass\n", "3:4: on tick is here twice" },
		{ "on spawn:\n    lif = 3\n", "2:5: unknown variable lif, a new one starts with var" },
		{ "on spawn:\n    log(lif)\n", "2:9: unknown name lif" },
		{ "on spawn:\n    self.lif = 3\n", "2:10: unknown property lif" },
		{ "on spawn:\n    self.type = 3\n", "2:10: type can only be read" },
		{ "on spawn:\n    self.pos.x = 3\n", "2:14: a place cannot be changed in part, assign a whole one" },
		{ "on spawn:\n    fly()\n", "2:5: unknown function fly" },
		{ "on spawn:\n    terrain.fly()\n", "2:13: unknown function terrain.fly" },
		{ "on spawn:\n    log()\n", "2:5: log needs 1 arguments, here are 0" },
		{ "on spawn:\n    level.complete(1, 2)\n", "2:11: level.complete needs 0 to 1 arguments, here are 2" },
		{ "on spawn:\n    self.life == 3\n", "2:5: the line does nothing" },
		{ "on spawn:\n    var a = 1 < 2 < 3\n", "2:19: expected the end of the line, found '<'" },
		{ "on spawn:\n    var a = 99999999999\n", "2:13: the number is too big" },
		{ "on spawn:\n    var a = 12abc\n", "2:13: wrong number 12abc" },
		{ "on spawn:\n    log(\"abc)\n", "2:9: the text has no closing \"" },
		{ "on spawn:\n    log(1) $\n", "2:12: unknown character $" },
		{ "on spawn:\n    break\n", "2:5: break outside a loop" },
		{ "const A = rand(3)\n", "1:11: a constant can hold only numbers, texts and other constants above it" },
		{ "const A = 1\non spawn:\n    A = 2\n", "3:5: A cannot be changed" },
		{ "var a = 1\nvar a = 2\n", "2:5: a already exists" },
		{ "var player = 1\n", "1:5: player is a name of the game" },
		{ "func log(a):\n    pass\n", "1:6: the function log already exists" },
		{ "func a():\n    native()\n", "2:5: native() belongs into an on handler of a creature, spell, projectile or effect" },
		{ "use \"no.mcs\"\n", "1:1: the file no.mcs cannot be read" },
	};
	for (const auto& test : cases)
		EXPECT_EQ(FirstError(test.first), test.second) << test.first;
	EXPECT_EQ(FirstError("on start:\n    log(self)\n", Kind::Level), "2:9: self is not in this kind of script");
	EXPECT_EQ(FirstError("on start:\n    move()\n", Kind::Level), "2:5: move is not in this kind of script");
}

TEST(McsScript, AllErrorsAreFoundAtOnce)
{
	std::vector<Error> errors;
	EXPECT_EQ(CompileText("on spawn:\n    log(1\n    if true\n        log(2)\n    elif 3:\n        log(4)\n    fly()\nstate a:\n    on tick:\n        wait 1\n    nonsense\n    on enter:\n        goto c\n", errors), nullptr);
	std::vector<int> lines;
	for (const Error& error : errors)
		lines.push_back(error.line);
	EXPECT_EQ(lines, (std::vector<int>{ 2, 3, 7, 10, 11, 13 }));
}

TEST(McsScript, ErrorsOfTheRun)
{
	const std::vector<std::pair<std::string, std::string>> cases = {
		{ "var a = 0\nlog(1 / a)", "main.mcs:3: division by zero" },
		{ "var a = [1]\nlog(a[1])", "main.mcs:3: the index 1 is outside the list of 1" },
		{ "var a = 1\nlog(a[0])", "main.mcs:3: [ ] is for lists, this is integer" },
		{ "var a = null\na[0] = 1", "main.mcs:3: [ ] is for lists, this is null" },
		{ "if 1:\n    pass", "main.mcs:2: the condition must be bool, it is integer" },
		{ "log(1 + null)", "main.mcs:2: the right side must be integer, it is null" },
		{ "var a = null\nlog(a.life)", "main.mcs:3: null has no life" },
		{ "log(self.x)", "main.mcs:2: entity has no x, write .pos.x" },
		{ "while true:\n    pass", "main.mcs:2: the handler does not end" },
		{ "log(rand(0))", "main.mcs:2: rand() needs a number above zero" },
		{ "var a = [[1]]", "main.mcs:2: a list cannot be in a list" },
		{ "var a = \"x\"\nwhile true:\n    a = a + a", "main.mcs:4: the text is too long" },
		{ "var a = []\nwhile true:\n    a = append(a, 1)", "main.mcs:4: the list is full" },
		{ "wait null", "main.mcs:2: the time must be integer, it is null" },
	};
	for (const auto& test : cases)
	{
		const Strings log = Logged(test.first);
		ASSERT_FALSE(log.empty()) << test.first;
		EXPECT_EQ(log.back(), test.second) << test.first;
	}
}

TEST(McsScript, EndlessThingsStopTheScriptOnly)
{
	const std::vector<std::pair<std::string, std::string>> cases = {
		{ "func f():\n    f()\non spawn:\n    f()\n", "main.mcs:2: too many calls inside each other" },
		{ "state a:\n    on enter:\n        goto b\nstate b:\n    on enter:\n        goto a\n", "main.mcs:0: the states change in a circle" },
		{ "on tick:\n    pass\non touch(other):\n    wait 1000s\n", "main.mcs:0: too many sleeping handlers" },
	};
	for (const auto& test : cases)
	{
		Play play(test.first);
		play.Start();
		for (int i = 0; i < 300 && !play.script->Stopped(); i++)
		{
			play.Send("touch", { Value() });
			play.Ticks(1);
		}
		EXPECT_EQ(play.Failure(), test.second);
	}
	Play flood("on spawn:\n    pass\n");
	flood.Start();
	for (int i = 0; i < MaxEvents + 1; i++)
		flood.Send("touch", { Value() });
	EXPECT_EQ(flood.Failure(), "main.mcs:0: too many waiting events");
}

TEST(McsScript, NestingUpToTheLimit)
{
	const auto repeat = [](const std::string& text, int count) { std::string all; for (int i = 0; i < count; i++) all += text; return all; };
	EXPECT_EQ(FirstError("var a = " + repeat("(", 30) + "1" + repeat(")", 30) + "\n"), "");
	EXPECT_EQ(FirstError("var a = " + repeat("abs(-", 15) + "1" + repeat(")", 15) + "\n"), "");
	EXPECT_EQ(FirstError("var a = 1" + repeat(" + 1", 120) + "\n"), "");
	EXPECT_EQ(FirstError("var a = " + repeat("[", 30) + repeat("]", 30) + "\n"), "");
	std::string blocks = "on spawn:\n";
	for (int i = 1; i <= 25; i++)
		blocks += repeat("    ", i) + "if true:\n";
	EXPECT_EQ(FirstError(blocks + repeat("    ", 26) + "log(((1)))\n"), "");
}

TEST(McsScript, DeepNestingIsAnError)
{
	for (const std::string& deep : { std::string(100000, '('), std::string(100000, '-') + "1", std::string(100000, '[') })
		EXPECT_NE(FirstError("var a = " + deep + "\n"), "");
	std::string chain = "var a = 1", nots = "var a = ";
	for (int i = 0; i < 50000; i++)
	{
		chain += " + 1";
		nots += "not ";
	}
	EXPECT_NE(FirstError(chain + "\n"), "");
	EXPECT_NE(FirstError(nots + "true\n"), "");
	std::string blocks = "on spawn:\n";
	for (int i = 1; i < 2000; i++)
		blocks += std::string(4 * i, ' ') + "if true:\n";
	EXPECT_NE(FirstError(blocks), "");
}

// ---- saving ----

static const char* const savedScript =
	"var n = 0\nvar items = [1, \"two\", null, true]\nfunc slow(a):\n    for i in 1..3:\n        wait a\n        log(\"slow \" + a + \" \" + i)\n    return a\n"
	"state one:\n    on enter:\n        for name in [\"x\", \"y\"]:\n            log(name + slow(2))\n        goto two\n    whenever level.time % 5 == 0:\n        n += rand(100)\n"
	"state two:\n    on enter:\n        wait until n > 200, 30\n        log(n)\n        items[0] = self.pos\n        goto one\n"
	"on spawn:\n    log(slow(7) + slow(3))\non touch(other):\n    log(items)\n";

TEST(McsScript, SavedScriptGoesOnTheSame)
{
	const int length = 80;
	Play whole(savedScript);
	whole.host.properties["1.pos"] = Value::Pos(-1, 2, 3);
	whole.Start();
	for (int i = 0; i < length; i++)
	{
		if (i % 9 == 0)
			whole.Send("touch", { FakeHost::Thing(2) });
		whole.Ticks(1);
	}
	ASSERT_EQ(whole.Failure(), "");
	ASSERT_GT(whole.host.log.size(), 20u);

	for (int cut = 0; cut < length; cut++)
	{
		Play before(savedScript), after(savedScript);
		before.host.properties["1.pos"] = after.host.properties["1.pos"] = Value::Pos(-1, 2, 3);
		before.Start();
		for (int i = 0; i < length; i++)
		{
			Play& now = i < cut ? before : after;
			if (i % 9 == 0)
				(i <= cut ? before : after).Send("touch", { FakeHost::Thing(2) }); // also a waiting event is saved
			if (i == cut)
			{
				const std::vector<uint8_t> data = before.script->Save();
				ASSERT_TRUE(after.script->Load(data));
				EXPECT_EQ(after.script->Save(), data);
				after.machine.random = before.machine.random;
				after.host.log = before.host.log;
				after.host.time = before.host.time;
			}
			now.Ticks(1);
		}
		ASSERT_EQ(after.host.log, whole.host.log) << "saved in the tick " << cut;
		ASSERT_EQ(after.script->Save(), whole.script->Save());
	}
}

TEST(McsScript, DamagedSaveIsRefused)
{
	Play play(savedScript);
	play.Start().Ticks(3);
	const std::vector<uint8_t> data = play.script->Save();
	for (size_t size = 0; size < data.size(); size++)
		EXPECT_FALSE(play.script->Load(std::vector<uint8_t>(data.begin(), data.begin() + size)));
	std::vector<uint8_t> longer = data;
	longer.push_back(0);
	EXPECT_FALSE(play.script->Load(longer));
	EXPECT_EQ(play.script->Save(), data);
	Play other(std::string(savedScript) + "# changed\n");
	EXPECT_FALSE(other.script->Load(data));
}

// ---- documentation ----

TEST(McsScript, ExamplesOfTheDocumentation)
{
	const std::string text = Documentation();
	ASSERT_FALSE(text.empty());
	int count = 0;
	const std::string start = "```mcs\n";
	for (size_t at = text.find(start); at != std::string::npos; at = text.find(start, at + 1))
	{
		const size_t from = at + start.size();
		std::vector<Error> errors;
		CompileText(text.substr(from, text.find("```", from) - from), errors);
		for (const Error& error : errors)
			ADD_FAILURE() << error.Text();
		count++;
	}
	EXPECT_GE(count, 2);
}

TEST(McsScript, FunctionsOfTheDocumentation)
{
	const std::string text = Documentation();
	const size_t events = text.find("### 6.6"), afterEvents = text.find("### 6.7"), from = text.find("## 7. Functions"), to = text.find("## 8. ");
	ASSERT_TRUE(events != std::string::npos && afterEvents != std::string::npos && from != std::string::npos && to != std::string::npos);
	std::set<std::string> described;
	const auto collect = [&](size_t begin, size_t end, const std::string& prefix)
	{
		std::istringstream lines(text.substr(begin, end - begin));
		const std::regex item("`(\\.?[a-z_]+(?:\\.[a-z_]+)?)(\\([^`]*\\))?`");
		for (std::string line; std::getline(lines, line);)
		{
			if (line.compare(0, 3, "| `") != 0)
				continue;
			const std::string cell = line.substr(0, line.find(" |", 2));
			for (std::sregex_iterator i(cell.begin(), cell.end(), item), none; i != none; ++i)
			{
				std::string name = (*i)[1];
				std::string arguments = (*i)[2];
				if (arguments.empty())
				{
					described.insert(name.compare(0, 7, "player.") == 0 ? name.substr(6) : name);
					continue;
				}
				int number = 0;
				if (arguments != "()")
					number = 1 + (int)std::count(arguments.begin(), arguments.end(), ',');
				described.insert(prefix + (name.compare(0, 7, "player.") == 0 ? name.substr(6) : name) + "/" + std::to_string(number));
			}
		}
	};
	collect(events, afterEvents, "on ");
	collect(from, to, "");

	std::set<std::string> known = { "native/0", "rand/1", "min/2", "max/2", "abs/1", "len/1", "append/2", "level.time" };
	for (const ApiEvent& event : DlcApi().events)
		known.insert("on " + event.name + "/" + std::to_string(event.arguments));
	for (const ApiFunction& function : DlcApi().functions)
		for (int i = function.minArguments; i <= function.maxArguments; i++)
			known.insert(function.name + "/" + std::to_string(i));
	for (const ApiMethod& method : DlcApi().methods)
		for (int i = method.minArguments; i <= method.maxArguments; i++)
			known.insert("." + method.name + "/" + std::to_string(i));
	for (const ApiProperty& property : DlcApi().properties)
		known.insert("." + property.name);
	for (const std::string& name : described)
		EXPECT_TRUE(known.count(name)) << name << " is only in the documentation";
	for (const std::string& name : known)
		EXPECT_TRUE(described.count(name)) << name << " is not in the documentation";
}

TEST(McsScript, StoneFrogOfTheDocumentation)
{
	const std::string text = Documentation();
	const size_t from = text.find("# stone_frog.mcs");
	ASSERT_NE(from, std::string::npos);
	Play play(text.substr(from, text.find("```", from) - from));
	ASSERT_TRUE(play.program);
	play.host.properties["1.max_speed"] = Value::Int(160);
	play.host.properties["1.pos"] = play.host.properties["2.pos"] = Value::Pos(0, 0, 0);
	play.host.results["terrain.slope"] = Value::Int(5);
	play.host.results["terrain.downhill"] = Value::Int(300);
	play.host.results["distance"] = Value::Int(100);
	play.Start().Ticks(2);
	EXPECT_EQ(play.script->StateName(), "rolling");
	EXPECT_EQ(play.host.properties["1.yaw"].x, 300);
	play.host.results["terrain.slope"] = Value::Int(0);
	play.Ticks(1);
	EXPECT_EQ(play.script->StateName(), "standing");
	play.Ticks(20);
	EXPECT_EQ(play.script->StateName(), "hunting");
	play.host.results["nearest"] = FakeHost::Thing(2);
	play.host.log.clear();
	play.Ticks(41);
	EXPECT_EQ(std::count(play.host.log.begin(), play.host.log.end(), "shoot mc2:fireball #2"), 2);
	play.script->Dispatch(DlcApi().FindEvent("death"), { FakeHost::Thing(2) });
	EXPECT_EQ(play.host.log.back(), "drop_mana");
	EXPECT_EQ(play.Failure(), "");
}

// ---- damaged texts ----

static void RandomTexts(uint32_t random)
{
	const auto next = [&](uint32_t n) { random = random * 1103515245u + 12345u; return (random >> 8) % n; };
	const Strings pieces = { "    ", "\n", ":", "(", ")", "[", "]", "on ", "state ", "goto ", "wait ", "until ", "if ", "elif ", "else", "for ", " in ", "..", ".", ",", "\"", "1", "0x", "-", "=", "+=", "not ", "a", "self", "\t", "#", "\xC5", "return ", "native()" };
	int compiled = 0;
#ifdef _DEBUG
	const int count = 500; // the address checking is slow
#else
	const int count = 5000;
#endif
	for (int i = 0; i < count; i++)
	{
		std::string text = savedScript;
		for (uint32_t change = next(4) + 1; change > 0; change--)
		{
			const size_t at = next((uint32_t)text.size());
			if (next(2))
				text.erase(at, next(6));
			else
				text.insert(at, pieces[next((uint32_t)pieces.size())]);
			if (text.empty())
				text = "\n";
		}
		std::vector<Error> errors;
		const auto program = CompileText(text, errors);
		ASSERT_EQ(program == nullptr, !errors.empty());
		if (!program)
			continue;
		compiled++;
		FakeHost host;
		Machine machine{ host, DlcApi(), 7 };
		Instance script(machine, program);
		script.Start(DlcApi().FindEvent("spawn"));
		for (int tick = 0; tick < 30; tick++)
		{
			script.Send(DlcApi().FindEvent("touch"), { Value() });
			script.Tick();
		}
	}
	EXPECT_GT(compiled, count / 200);
}

// in parts, they can run at the same time
TEST(McsScript, RandomTexts1DoNotCrash) { RandomTexts(12345); }
TEST(McsScript, RandomTexts2DoNotCrash) { RandomTexts(777); }
TEST(McsScript, RandomTexts3DoNotCrash) { RandomTexts(31415926); }
TEST(McsScript, RandomTexts4DoNotCrash) { RandomTexts(4000000007u); }
