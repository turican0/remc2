#pragma once
#ifndef MCS_SCRIPT_H
#define MCS_SCRIPT_H

// Script language of the DLC (docs/dlc-format.md, chapter 6): compiler of the .mcs text to code in memory and the
// machine that runs it. It knows nothing of the engine, the game is behind Mcs::Host.

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Mcs
{
	constexpr int TicksPerSecond = 20;
	constexpr int TileSize = 256;
	constexpr int MaxListItems = 256;
	constexpr int MaxTextLength = 1024;
	constexpr int MaxSteps = 100000; // loop turns and calls of one run of a handler
	constexpr int MaxCallDepth = 64;
	constexpr int MaxStateChanges = 100; // in one tick
	constexpr int MaxTasks = 256; // sleeping handlers of one script
	constexpr int MaxEvents = 1024; // waiting events of one script

	// ---- values ----

	struct EntityRef
	{
		uint32_t index = 0;
		uint32_t serial = 0; // the index is used again, the serial is not
		bool operator==(const EntityRef& other) const { return index == other.index && serial == other.serial; }
	};

	enum class Type : uint8_t { Null, Int, Bool, Text, Pos, Entity, List };

	struct Value
	{
		Type type = Type::Null;
		int32_t x = 0, y = 0, z = 0; // Int and Bool in x
		EntityRef entity;
		std::shared_ptr<const std::string> text;
		std::shared_ptr<const std::vector<Value>> list;

		static Value Int(int32_t value) { Value v; v.type = Type::Int; v.x = value; return v; }
		static Value Bool(bool value) { Value v; v.type = Type::Bool; v.x = value; return v; }
		static Value Text(const std::string& value) { Value v; v.type = Type::Text; v.text = std::make_shared<const std::string>(value); return v; }
		static Value Pos(int32_t x, int32_t y, int32_t z) { Value v; v.type = Type::Pos; v.x = x; v.y = y; v.z = z; return v; }
		static Value Entity(EntityRef value) { Value v; v.type = Type::Entity; v.entity = value; return v; }
		static Value List(std::vector<Value> items) { Value v; v.type = Type::List; v.list = std::make_shared<const std::vector<Value>>(std::move(items)); return v; }
	};

	const char* TypeName(Type type);

	// ---- what the game offers to the scripts ----

	enum class Kind : uint8_t { Level = 1, Creature = 2, Spell = 4, Projectile = 8, Effect = 16 };
	constexpr uint8_t AllKinds = 31;
	constexpr uint8_t ThingKinds = 30;

	enum class Place : uint8_t { Anywhere, Outside, State }; // of a handler: outside the states, in a state

	struct ApiEvent { std::string name; int arguments; uint8_t kinds; Place place; bool mayWait; };
	struct ApiFunction { std::string name; int minArguments, maxArguments; uint8_t kinds; bool waits; };
	struct ApiValue { std::string name; uint8_t kinds; };
	struct ApiProperty { std::string name; bool writable; };
	struct ApiMethod { std::string name; int minArguments, maxArguments; };

	// The number of an item in its vector is its number in the calls of Host.
	struct Api
	{
		std::vector<ApiEvent> events;
		std::vector<ApiFunction> functions; // "spawn", "terrain.raise"
		std::vector<ApiValue> values; // "self", "player", "level.time"
		std::vector<ApiProperty> properties; // of the entities
		std::vector<ApiMethod> methods; // of the entities

		int FindEvent(const std::string& name) const;
		int FindFunction(const std::string& name) const;
		int FindValue(const std::string& name) const;
		int FindProperty(const std::string& name) const;
		int FindMethod(const std::string& name) const;
		bool IsNamespace(const std::string& name) const; // "terrain" of "terrain.raise"
	};

	// ---- compiled script ----

	struct Error
	{
		std::string file;
		int line = 0;
		int column = 0; // 0 in the errors of a running script
		std::string message;
		std::string Text() const;
	};

	enum class Op : uint8_t
	{
		Const, LoadLocal, StoreLocal, LoadGlobal, StoreGlobal, LoadValue, GetProperty, SetProperty,
		GetIndex, PeekIndexVar, StoreIndexVar, MakeList, Dup, Pop,
		Neg, Not, Mul, Div, Mod, Add, Sub, Shl, Shr, BitAnd, BitXor, BitOr, Eq, Ne, Lt, Le, Gt, Ge,
		CheckBool, Jump, JumpIfFalse, JumpIfFalseKeep, JumpIfTrueKeep,
		RangeNext, ListNext, Call, CallApi, CallMethod, CallBuiltin, Native, Return, Goto, Wait, WaitPoll
	};

	enum class Builtin : uint8_t { Rand, Min, Max, Abs, Len, Append };

	struct Instruction { Op op; int32_t a, b, line; };

	struct Function
	{
		std::string name;
		int file = 0;
		int arguments = 0;
		int locals = 0; // with the arguments
		std::vector<Instruction> code;
	};

	struct Handler { int event, state, function; }; // state -1: outside the states
	struct When { int state, condition, body; bool every; };

	struct Program
	{
		Kind kind = Kind::Level;
		uint64_t checksum = 0; // of the texts of all the files
		std::vector<std::string> files;
		std::vector<Value> constants;
		std::vector<std::string> globals;
		std::vector<std::string> states; // the first is the starting one
		std::vector<Function> functions;
		std::vector<Handler> handlers;
		std::vector<When> whens; // in the order of the file
		int init = -1; // function with the values of the globals
	};

	// Text of a file of the DLC, false when it is not there.
	using Loader = std::function<bool(const std::string& path, std::string& text)>;

	// nullptr and all the errors found, or the program.
	std::shared_ptr<const Program> Compile(const std::string& path, const Loader& loader, const Api& api, Kind kind,
		std::vector<Error>& errors);

	// ---- running ----

	// Thrown by the functions of the game for a wrong argument; stops the script with the file and the line.
	struct ScriptError { std::string message; };

	class Instance;

	struct CallResult
	{
		Value value;
		int32_t wait = 0; // ticks the handler sleeps after the call, only for functions with ApiFunction::waits
	};

	class Host
	{
	public:
		virtual ~Host() = default;
		virtual bool Alive(EntityRef entity) = 0;
		virtual Value GetValue(Instance& script, int value) = 0;
		virtual Value GetProperty(Instance& script, EntityRef entity, int property) = 0;
		virtual void SetProperty(Instance& script, EntityRef entity, int property, const Value& value) = 0;
		virtual CallResult Call(Instance& script, int function, const std::vector<Value>& arguments) = 0;
		virtual Value CallMethod(Instance& script, EntityRef entity, int method, const std::vector<Value>& arguments) = 0;
		virtual void Native(Instance& script, int event, const std::vector<Value>& arguments) = 0;
	};

	// Common to all the scripts of a level.
	struct Machine
	{
		Host& host;
		const Api& api;
		uint16_t random = 0;
	};

	// Running script of one thing, or of the level. An instance must not be deleted while it runs (a host function
	// removing `self`): Stop() it and delete it after Tick().
	class Instance
	{
	public:
		Instance(Machine& machine, std::shared_ptr<const Program> program, EntityRef self = EntityRef());

		// The variables, the event `firstEvent` ("start", "spawn"; -1 none) and the first state.
		void Start(int firstEvent);
		void Send(int event, std::vector<Value> arguments); // comes at the next Tick()
		void Tick();
		void Stop() { m_stopped = true; }

		// Runs the handler of the event at once; false when the script has none and the game does its own.
		bool Dispatch(int event, const std::vector<Value>& arguments);
		bool Handles(int event) const;

		bool Stopped() const { return m_stopped; }
		bool Failed() const { return m_failed; }
		const Error& LastError() const { return m_error; }
		EntityRef Self() const { return m_self; }
		const Program& Script() const { return *m_program; }
		std::string StateName() const;
		const Value* Global(const std::string& name) const;

		std::vector<uint8_t> Save() const;
		// Not from a running handler. Load: false when the data are damaged or of another script, then nothing changes.
		// The data are expected from the save of this game, their order of values on the stack is not checked.
		bool Load(const std::vector<uint8_t>& data);

	private:
		struct Frame { int32_t function, pc, base; };
		struct Task
		{
			std::vector<Frame> frames;
			std::vector<Value> stack;
			std::vector<Value> arguments; // of the event, for native()
			int32_t event = -1;
			int32_t state = -1; // ends with this state, -1 never
			int32_t next = -1; // state of goto
			int64_t wake = 0;
			bool dead = false;
		};
		enum class End { Done, Sleep, Goto, Stopped };

		template <class Work> void Guard(Work work);
		int FindHandler(int event, int state) const;
		void DispatchInner(int handler, const std::vector<Value>& arguments);
		void Run(int function, const std::vector<Value>& arguments, int event, int state);
		void Finish(std::unique_ptr<Task> task, End end);
		void ChangeState(int state);
		void Fail(const std::string& message);
		End Execute(Task& task);
		End Steps(Task& task);
		Value Evaluate(int function);
		bool Equal(const Value& a, const Value& b) const;
		bool IsNull(const Value& value) const;
		Value Binary(Op op, const Value& a, const Value& b) const;
		Value CallBuiltin(Builtin builtin, const std::vector<Value>& arguments);

		Machine& m_machine;
		std::shared_ptr<const Program> m_program;
		EntityRef m_self;
		std::vector<Value> m_globals;
		std::vector<uint8_t> m_whens; // 1: done (when), was true (whenever)
		std::vector<std::unique_ptr<Task>> m_tasks; // sleeping, the oldest first
		std::vector<std::pair<int32_t, std::vector<Value>>> m_events;
		int64_t m_now = 0;
		int32_t m_state = -1;
		int m_tick, m_enter, m_exit; // numbers of the events
		uint32_t m_epoch = 0; // of the state changes
		int m_changes = 0;
		int m_running = 0; // handlers inside each other, a game function can start another one
		bool m_stopped = false;
		bool m_failed = false;
		Error m_error;
	};
}

#endif //MCS_SCRIPT_H
