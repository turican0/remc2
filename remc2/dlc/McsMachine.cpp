#include "McsScript.h"

#include <algorithm>
#include <cstring>

namespace Mcs
{
	[[noreturn]] static void Throw(const std::string& message) { throw ScriptError{ message }; }

	static void Need(const Value& value, Type type, const char* what)
	{
		if (value.type != type)
			Throw(std::string(what) + " must be " + TypeName(type) + ", it is " + TypeName(value.type));
	}

	Instance::Instance(Machine& machine, std::shared_ptr<const Program> program, EntityRef self)
		: m_machine(machine), m_program(std::move(program)), m_self(self)
	{
		m_globals.resize(m_program->globals.size());
		m_whens.assign(m_program->whens.size(), 0);
		m_tick = machine.api.FindEvent("tick");
		m_enter = machine.api.FindEvent("enter");
		m_exit = machine.api.FindEvent("exit");
	}

	// All the running goes through here: an error stops the script, never the game.
	template <class Work> void Instance::Guard(Work work)
	{
		if (m_stopped)
			return;
		try
		{
			work();
		}
		catch (const ScriptError& error)
		{
			Fail(error.message);
		}
		m_tasks.erase(std::remove_if(m_tasks.begin(), m_tasks.end(), [](const auto& task) { return task->dead; }), m_tasks.end());
	}

	void Instance::Fail(const std::string& message)
	{
		if (!m_failed) // else the place was filled by Execute
			m_error.file = m_program->files[0];
		m_error.message = message;
		m_stopped = m_failed = true;
	}

	void Instance::Start(int firstEvent)
	{
		Guard([&]
			{
				m_changes = 0;
				Evaluate(m_program->init);
				if (firstEvent >= 0)
					Dispatch(firstEvent, {});
				if (m_state < 0 && !m_program->states.empty() && !m_stopped)
					ChangeState(0);
			});
	}

	void Instance::Send(int event, std::vector<Value> arguments)
	{
		if (m_stopped)
			return;
		if (m_events.size() >= (size_t)MaxEvents)
			Fail("too many waiting events");
		else
			m_events.push_back({ event, std::move(arguments) });
	}

	void Instance::Tick()
	{
		Guard([&]
			{
				m_now++;
				m_changes = 0;
				std::vector<std::pair<int32_t, std::vector<Value>>> events;
				events.swap(m_events); // what comes from now on is for the next tick
				for (const auto& event : events)
				{
					if (m_stopped)
						return;
					Dispatch(event.first, event.second);
				}

				const uint32_t epoch = m_epoch;
				const int state = m_state;
				for (size_t i = 0; i < m_program->whens.size() && !m_stopped; i++)
				{
					const When& when = m_program->whens[i];
					if (when.state >= 0 && (when.state != state || epoch != m_epoch))
						continue;
					if (!when.every && m_whens[i])
						continue;
					const bool now = Evaluate(when.condition).x != 0;
					if (m_stopped)
						return;
					if (now && !m_whens[i])
					{
						m_whens[i] = 1;
						Run(when.body, {}, -1, when.state);
					}
					else if (!now)
						m_whens[i] = 0;
				}

				if (m_stopped)
					return;
				if (m_tick >= 0)
					Dispatch(m_tick, {});

				const size_t count = m_tasks.size(); // the new ones sleep at least to the next tick
				for (size_t i = 0; i < count && !m_stopped; i++)
				{
					if (m_tasks[i]->dead || m_tasks[i]->wake > m_now)
						continue;
					// taken out for the run, its place in the order stays
					std::unique_ptr<Task> task = std::move(m_tasks[i]);
					m_tasks[i] = std::make_unique<Task>();
					m_tasks[i]->dead = true;
					const End end = Execute(*task);
					if (end == End::Sleep)
						m_tasks[i] = std::move(task);
					else if (end == End::Goto)
						ChangeState(task->next);
				}
			});
	}

	int Instance::FindHandler(int event, int state) const
	{
		for (size_t i = 0; i < m_program->handlers.size(); i++)
			if (m_program->handlers[i].event == event && m_program->handlers[i].state == state)
				return (int)i;
		return -1;
	}

	bool Instance::Handles(int event) const
	{
		return !m_stopped && ((m_state >= 0 && FindHandler(event, m_state) >= 0) || FindHandler(event, -1) >= 0);
	}

	bool Instance::Dispatch(int event, const std::vector<Value>& arguments)
	{
		if (m_stopped)
			return false;
		int handler = m_state >= 0 ? FindHandler(event, m_state) : -1;
		if (handler < 0)
			handler = FindHandler(event, -1);
		if (handler < 0)
			return false;
		if (m_running)
			DispatchInner(handler, arguments);
		else
			Guard([&] { m_changes = 0; DispatchInner(handler, arguments); });
		return true;
	}

	void Instance::DispatchInner(int handler, const std::vector<Value>& arguments)
	{
		const Handler& item = m_program->handlers[handler];
		std::vector<Value> values = arguments;
		values.resize(m_program->functions[item.function].arguments);
		Run(item.function, values, item.event, item.state);
	}

	void Instance::Run(int function, const std::vector<Value>& arguments, int event, int state)
	{
		auto task = std::make_unique<Task>();
		task->event = event;
		task->state = state;
		task->arguments = arguments;
		task->stack = arguments;
		task->stack.resize(m_program->functions[function].locals);
		task->frames.push_back({ function, 0, 0 });
		const End end = Execute(*task);
		Finish(std::move(task), end);
	}

	void Instance::Finish(std::unique_ptr<Task> task, End end)
	{
		if (end == End::Goto)
			ChangeState(task->next);
		else if (end == End::Sleep)
		{
			if (m_tasks.size() >= (size_t)MaxTasks)
				Throw("too many sleeping handlers");
			m_tasks.push_back(std::move(task));
		}
	}

	void Instance::ChangeState(int state)
	{
		for (;;)
		{
			if (++m_changes > MaxStateChanges)
				Throw("the states change in a circle");
			if (m_state >= 0)
			{
				const int handler = FindHandler(m_exit, m_state);
				if (handler >= 0)
					Run(m_program->handlers[handler].function, {}, m_exit, m_state);
				for (const auto& task : m_tasks)
					if (task->state >= 0)
						task->dead = true;
			}
			if (m_stopped)
				return;
			m_state = state;
			m_epoch++;
			for (size_t i = 0; i < m_program->whens.size(); i++)
				if (m_program->whens[i].state == state)
					m_whens[i] = 0;
			const int handler = FindHandler(m_enter, state);
			if (handler < 0)
				return;
			const int function = m_program->handlers[handler].function;
			auto task = std::make_unique<Task>();
			task->event = m_enter;
			task->state = state;
			task->stack.resize(m_program->functions[function].locals);
			task->frames.push_back({ function, 0, 0 });
			const End end = Execute(*task);
			if (end != End::Goto)
			{
				Finish(std::move(task), end);
				return;
			}
			state = task->next;
		}
	}

	Value Instance::Evaluate(int function)
	{
		Task task;
		task.stack.resize(m_program->functions[function].locals);
		task.frames.push_back({ function, 0, 0 });
		Execute(task);
		return task.stack.empty() ? Value() : task.stack.back();
	}

	bool Instance::IsNull(const Value& value) const
	{
		return value.type == Type::Null || (value.type == Type::Entity && !m_machine.host.Alive(value.entity));
	}

	bool Instance::Equal(const Value& a, const Value& b) const
	{
		const bool nullA = IsNull(a), nullB = IsNull(b);
		if (nullA || nullB)
			return nullA && nullB;
		if (a.type != b.type)
			return false;
		switch (a.type)
		{
		case Type::Text: return *a.text == *b.text;
		case Type::Entity: return a.entity == b.entity;
		case Type::List:
			if (a.list->size() != b.list->size())
				return false;
			for (size_t i = 0; i < a.list->size(); i++)
				if (!Equal((*a.list)[i], (*b.list)[i]))
					return false;
			return true;
		default: return a.x == b.x && a.y == b.y && a.z == b.z;
		}
	}

	Value Instance::Binary(Op op, const Value& a, const Value& b) const
	{
		if (op == Op::Eq || op == Op::Ne)
			return Value::Bool(Equal(a, b) == (op == Op::Eq));
		if (op == Op::Add && (a.type == Type::Text || b.type == Type::Text))
		{
			std::string text;
			for (const Value* value : { &a, &b })
			{
				if (value->type == Type::Int)
					text += std::to_string(value->x);
				else
				{
					Need(*value, Type::Text, "the joined value");
					text += *value->text;
				}
			}
			if (text.size() > (size_t)MaxTextLength)
				Throw("the text is too long");
			return Value::Text(text);
		}
		Need(a, Type::Int, "the left side");
		Need(b, Type::Int, "the right side");
		const uint32_t x = (uint32_t)a.x, y = (uint32_t)b.x;
		switch (op)
		{
		case Op::Add: return Value::Int((int32_t)(x + y));
		case Op::Sub: return Value::Int((int32_t)(x - y));
		case Op::Mul: return Value::Int((int32_t)(x * y));
		case Op::Div:
		case Op::Mod:
			if (b.x == 0)
				Throw("division by zero");
			if (b.x == -1) // the lowest number has no positive one
				return Value::Int(op == Op::Div ? (int32_t)(0u - x) : 0);
			return Value::Int(op == Op::Div ? a.x / b.x : a.x % b.x);
		case Op::Shl: return Value::Int((int32_t)(x << (y & 31)));
		case Op::Shr: return Value::Int(a.x >> (y & 31));
		case Op::BitAnd: return Value::Int(a.x & b.x);
		case Op::BitXor: return Value::Int(a.x ^ b.x);
		case Op::BitOr: return Value::Int(a.x | b.x);
		case Op::Lt: return Value::Bool(a.x < b.x);
		case Op::Le: return Value::Bool(a.x <= b.x);
		case Op::Gt: return Value::Bool(a.x > b.x);
		default: return Value::Bool(a.x >= b.x);
		}
	}

	static void CheckItem(const Value& item)
	{
		if (item.type == Type::List)
			Throw("a list cannot be in a list");
	}

	Value Instance::CallBuiltin(Builtin builtin, const std::vector<Value>& arguments)
	{
		const Value& a = arguments[0];
		switch (builtin)
		{
		case Builtin::Len:
			if (a.type == Type::Text)
				Throw("len() is for lists");
			Need(a, Type::List, "the argument");
			return Value::Int((int32_t)a.list->size());
		case Builtin::Append:
		{
			Need(a, Type::List, "the first argument");
			CheckItem(arguments[1]);
			if (a.list->size() >= (size_t)MaxListItems)
				Throw("the list is full");
			std::vector<Value> items = *a.list;
			items.push_back(arguments[1]);
			return Value::List(std::move(items));
		}
		case Builtin::Rand:
			Need(a, Type::Int, "the argument");
			if (a.x <= 0)
				Throw("rand() needs a number above zero");
			m_machine.random = (uint16_t)(9377 * m_machine.random + 9439);
			return Value::Int(m_machine.random % a.x);
		case Builtin::Abs:
			Need(a, Type::Int, "the argument");
			return Value::Int(a.x < 0 ? (int32_t)(0u - (uint32_t)a.x) : a.x);
		default:
			Need(a, Type::Int, "the first argument");
			Need(arguments[1], Type::Int, "the second argument");
			return (a.x < arguments[1].x) == (builtin == Builtin::Min) ? a : arguments[1];
		}
	}

	static size_t ItemIndex(const Value& list, const Value& index)
	{
		if (list.type != Type::List)
			Throw(std::string("[ ] is for lists, this is ") + TypeName(list.type));
		Need(index, Type::Int, "the index");
		if (index.x < 0 || (size_t)index.x >= list.list->size())
			Throw("the index " + std::to_string(index.x) + " is outside the list of " + std::to_string(list.list->size()));
		return (size_t)index.x;
	}

	// Runs the task until it ends, sleeps or leaves the state. The result of the function stays on its stack.
	Instance::End Instance::Execute(Task& task)
	{
		const uint32_t epoch = m_epoch;
		const End end = Steps(task);
		// a game function started a handler that left the state of this one
		return task.state >= 0 && epoch != m_epoch ? End::Done : end;
	}

	Instance::End Instance::Steps(Task& task)
	{
		struct Running
		{
			Running(int& depth) : m_depth(depth) { m_depth++; }
			~Running() { m_depth--; }
			int& m_depth;
		} running(m_running);
		if (m_running > MaxCallDepth)
			Throw("the handlers start each other in a circle");

		std::vector<Value>& stack = task.stack;
		int steps = 0;
		const Instruction* now = nullptr;
		const auto pop = [&stack]
		{
			Value value = std::move(stack.back());
			stack.pop_back();
			return value;
		};
		const auto step = [&steps]
		{
			if (++steps > MaxSteps)
				Throw("the handler does not end");
		};
		const auto arguments = [&stack](int count)
		{
			std::vector<Value> values(std::make_move_iterator(stack.end() - count), std::make_move_iterator(stack.end()));
			stack.resize(stack.size() - count);
			return values;
		};
		const auto entity = [this](const Value& value, const std::string& name)
		{
			if (IsNull(value))
				Throw("null has no " + name);
			Need(value, Type::Entity, ("the owner of " + name).c_str());
			return value.entity;
		};

		try
		{
			for (;;)
			{
				Frame& frame = task.frames.back();
				now = &m_program->functions[frame.function].code[frame.pc++];
				const int a = now->a, b = now->b;
				switch (now->op)
				{
				case Op::Const: stack.push_back(m_program->constants[a]); break;
				case Op::LoadLocal: { Value value = stack[frame.base + a]; stack.push_back(std::move(value)); break; }
				case Op::StoreLocal: { Value value = pop(); stack[frame.base + a] = std::move(value); break; }
				case Op::LoadGlobal: stack.push_back(m_globals[a]); break;
				case Op::StoreGlobal: m_globals[a] = pop(); break;
				case Op::LoadValue: stack.push_back(m_machine.host.GetValue(*this, a)); break;
				case Op::GetProperty:
				{
					const Value object = pop();
					if (a < 0)
					{
						const int axis = -1 - a;
						if (object.type != Type::Pos)
							Throw(std::string(TypeName(object.type)) + " has no " + (char)('x' + axis) + (object.type == Type::Entity ? ", write .pos." + std::string(1, (char)('x' + axis)) : ""));
						stack.push_back(Value::Int(axis == 0 ? object.x : axis == 1 ? object.y : object.z));
					}
					else
						stack.push_back(m_machine.host.GetProperty(*this, entity(object, m_machine.api.properties[a].name), a));
					break;
				}
				case Op::SetProperty:
				{
					const Value value = pop(), object = pop();
					m_machine.host.SetProperty(*this, entity(object, m_machine.api.properties[a].name), a, value);
					break;
				}
				case Op::GetIndex:
				{
					const Value index = pop(), list = pop();
					const size_t at = ItemIndex(list, index);
					stack.push_back((*list.list)[at]);
					break;
				}
				case Op::PeekIndexVar:
				{
					const Value& list = b ? m_globals[a] : stack[frame.base + a];
					const size_t at = ItemIndex(list, stack.back());
					Value value = (*list.list)[at];
					stack.push_back(std::move(value));
					break;
				}
				case Op::StoreIndexVar:
				{
					const Value value = pop(), index = pop();
					Value& list = b ? m_globals[a] : stack[frame.base + a];
					const size_t at = ItemIndex(list, index);
					CheckItem(value);
					std::vector<Value> items = *list.list;
					items[at] = value;
					list = Value::List(std::move(items));
					break;
				}
				case Op::MakeList:
				{
					std::vector<Value> items = arguments(a);
					for (const Value& item : items)
						CheckItem(item);
					stack.push_back(Value::List(std::move(items)));
					break;
				}
				case Op::Dup: { Value value = stack.back(); stack.push_back(std::move(value)); break; }
				case Op::Pop: stack.pop_back(); break;
				case Op::Neg:
					Need(stack.back(), Type::Int, "the value after -");
					stack.back().x = (int32_t)(0u - (uint32_t)stack.back().x);
					break;
				case Op::Not:
					Need(stack.back(), Type::Bool, "the condition");
					stack.back().x = !stack.back().x;
					break;
				case Op::CheckBool: Need(stack.back(), Type::Bool, "the condition"); break;
				case Op::Jump:
					if (b)
						step();
					frame.pc = a;
					break;
				case Op::JumpIfFalse:
				{
					const Value value = pop();
					Need(value, Type::Bool, "the condition");
					if (!value.x)
						frame.pc = a;
					break;
				}
				case Op::JumpIfFalseKeep:
				case Op::JumpIfTrueKeep:
					Need(stack.back(), Type::Bool, "the condition");
					if ((stack.back().x != 0) == (now->op == Op::JumpIfTrueKeep))
						frame.pc = a;
					else
						stack.pop_back();
					break;
				case Op::RangeNext:
				{
					Value& next = stack[frame.base + b];
					Value& last = stack[frame.base + b + 1];
					Need(next, Type::Int, "the start of the loop");
					if (last.type != Type::Null)
						Need(last, Type::Int, "the end of the loop");
					if (last.type == Type::Null || next.x > last.x)
					{
						frame.pc = a;
						break;
					}
					stack[frame.base + b + 2] = next;
					if (next.x == last.x)
						last = Value(); // no next number, it could be over the highest one
					else
						next.x++;
					break;
				}
				case Op::ListNext:
				{
					Value& next = stack[frame.base + b];
					const Value& list = stack[frame.base + b + 1];
					Need(list, Type::List, "the value after in");
					if ((size_t)next.x >= list.list->size())
						frame.pc = a;
					else
						stack[frame.base + b + 2] = (*list.list)[next.x++];
					break;
				}
				case Op::Call:
				{
					step();
					if (task.frames.size() >= (size_t)MaxCallDepth)
						Throw("too many calls inside each other");
					const int base = (int)stack.size() - b;
					stack.resize(base + m_program->functions[a].locals);
					task.frames.push_back({ a, 0, base });
					break;
				}
				case Op::CallBuiltin:
				{
					step();
					const std::vector<Value> values = arguments(b);
					stack.push_back(CallBuiltin((Builtin)a, values));
					break;
				}
				case Op::CallMethod:
				{
					step();
					const std::vector<Value> values = arguments(b);
					const Value object = pop();
					stack.push_back(m_machine.host.CallMethod(*this, entity(object, m_machine.api.methods[a].name + "()"), a, values));
					if (m_stopped)
						return End::Stopped;
					break;
				}
				case Op::CallApi:
				{
					step();
					const std::vector<Value> values = arguments(b);
					CallResult result = m_machine.host.Call(*this, a, values);
					stack.push_back(std::move(result.value));
					if (m_stopped)
						return End::Stopped;
					if (result.wait > 0 && m_machine.api.functions[a].waits)
					{
						task.wake = m_now + result.wait;
						return End::Sleep;
					}
					break;
				}
				case Op::Native:
					step();
					m_machine.host.Native(*this, task.event, task.arguments);
					stack.push_back(Value());
					if (m_stopped)
						return End::Stopped;
					break;
				case Op::Return:
				{
					Value value = pop();
					stack.resize(frame.base);
					stack.push_back(std::move(value));
					task.frames.pop_back();
					if (task.frames.empty())
						return End::Done;
					break;
				}
				case Op::Goto:
					task.next = a;
					return End::Goto;
				case Op::Wait:
				{
					const Value value = pop();
					Need(value, Type::Int, "the time");
					if (value.x <= 0)
						break;
					task.wake = m_now + value.x;
					return End::Sleep;
				}
				case Op::WaitPoll:
				{
					Value& left = stack[frame.base + b];
					if (left.type != Type::Null)
					{
						Need(left, Type::Int, "the time");
						if (left.x <= 0)
						{
							frame.pc = a;
							break;
						}
						left.x--;
					}
					task.wake = m_now + 1;
					return End::Sleep;
				}
				default:
				{
					const Value right = pop(), left = pop();
					stack.push_back(Binary(now->op, left, right));
					break;
				}
				}
			}
		}
		catch (const ScriptError&)
		{
			if (!m_failed) // the innermost place
			{
				const Function& function = m_program->functions[task.frames.back().function];
				m_error.file = m_program->files[function.file];
				m_error.line = now ? now->line : 0;
				m_failed = true;
			}
			throw;
		}
	}

	std::string Instance::StateName() const { return m_state < 0 ? "" : m_program->states[m_state]; }

	const Value* Instance::Global(const std::string& name) const
	{
		for (size_t i = 0; i < m_program->globals.size(); i++)
			if (m_program->globals[i] == name)
				return &m_globals[i];
		return nullptr;
	}

	// ---- saving ----

	namespace
	{
		const uint8_t saveMagic[4] = { 'M', 'C', 'S', '1' };

		struct Writer
		{
			std::vector<uint8_t> data;
			void Number(uint64_t value, int bytes = 4) { for (int i = 0; i < bytes; i++) data.push_back((uint8_t)(value >> 8 * i)); }
			void Item(const Value& value)
			{
				Number((uint8_t)value.type, 1);
				switch (value.type)
				{
				case Type::Null: break;
				case Type::Int:
				case Type::Bool: Number((uint32_t)value.x); break;
				case Type::Pos: Number((uint32_t)value.x); Number((uint32_t)value.y); Number((uint32_t)value.z); break;
				case Type::Entity: Number(value.entity.index); Number(value.entity.serial); break;
				case Type::Text: Number(value.text->size()); data.insert(data.end(), value.text->begin(), value.text->end()); break;
				case Type::List: Items(*value.list); break;
				}
			}
			void Items(const std::vector<Value>& values)
			{
				Number(values.size());
				for (const Value& value : values)
					Item(value);
			}
		};

		struct Damaged {};

		struct Reader
		{
			const std::vector<uint8_t>& data;
			size_t at = 0;
			uint64_t Number(int bytes = 4)
			{
				if (data.size() - at < (size_t)bytes)
					throw Damaged();
				uint64_t value = 0;
				for (int i = 0; i < bytes; i++)
					value |= (uint64_t)data[at++] << 8 * i;
				return value;
			}
			int32_t Int() { return (int32_t)(uint32_t)Number(); }
			int32_t Int(int32_t from, int32_t to) // from <= value < to
			{
				const int32_t value = Int();
				if (value < from || value >= to)
					throw Damaged();
				return value;
			}
			size_t Count() // each item has at least one byte
			{
				const size_t count = (size_t)Number();
				if (count > data.size() - at)
					throw Damaged();
				return count;
			}
			Value Item(bool inList = false)
			{
				const uint8_t type = (uint8_t)Number(1);
				switch ((Type)type)
				{
				case Type::Null: return Value();
				case Type::Int: return Value::Int(Int());
				case Type::Bool: return Value::Bool(Int(0, 2) != 0);
				case Type::Pos: { const int32_t x = Int(), y = Int(), z = Int(); return Value::Pos(x, y, z); }
				case Type::Entity: { EntityRef entity; entity.index = (uint32_t)Number(); entity.serial = (uint32_t)Number(); return Value::Entity(entity); }
				case Type::Text:
				{
					const size_t size = Count();
					at += size;
					return Value::Text(std::string(data.begin() + (at - size), data.begin() + at));
				}
				case Type::List:
					if (!inList)
						return Value::List(Items(true));
					break;
				}
				throw Damaged();
			}
			std::vector<Value> Items(bool inList = false)
			{
				std::vector<Value> values(Count());
				for (Value& value : values)
					value = Item(inList);
				return values;
			}
		};
	}

	std::vector<uint8_t> Instance::Save() const
	{
		Writer out;
		out.data.assign(saveMagic, saveMagic + 4);
		out.Number(m_program->checksum, 8);
		out.Number((uint64_t)m_now, 8);
		out.Number((uint32_t)m_state);
		out.Number(m_stopped, 1);
		out.Items(m_globals);
		for (const uint8_t when : m_whens)
			out.Number(when, 1);
		out.Number(m_events.size());
		for (const auto& event : m_events)
		{
			out.Number((uint32_t)event.first);
			out.Items(event.second);
		}
		out.Number(m_tasks.size());
		for (const auto& task : m_tasks)
		{
			out.Number((uint32_t)task->event);
			out.Number((uint32_t)task->state);
			out.Number((uint64_t)task->wake, 8);
			out.Items(task->arguments);
			out.Items(task->stack);
			out.Number(task->frames.size());
			for (const Frame& frame : task->frames)
			{
				out.Number((uint32_t)frame.function);
				out.Number((uint32_t)frame.pc);
				out.Number((uint32_t)frame.base);
			}
		}
		return out.data;
	}

	bool Instance::Load(const std::vector<uint8_t>& data)
	{
		if (data.size() < 12 || memcmp(data.data(), saveMagic, 4) != 0)
			return false;
		try
		{
			Reader in{ data, 4 };
			if (in.Number(8) != m_program->checksum)
				return false;
			const int states = (int)m_program->states.size(), events = (int)m_machine.api.events.size();
			const int64_t now = (int64_t)in.Number(8);
			const int32_t state = in.Int(-1, states);
			const bool stopped = in.Number(1) != 0;
			std::vector<Value> globals = in.Items();
			if (globals.size() != m_globals.size())
				return false;
			std::vector<uint8_t> whens(m_whens.size());
			for (uint8_t& when : whens)
				when = (uint8_t)in.Number(1);
			std::vector<std::pair<int32_t, std::vector<Value>>> waiting(in.Count());
			for (auto& event : waiting)
			{
				event.first = in.Int(0, events);
				event.second = in.Items();
			}
			std::vector<std::unique_ptr<Task>> tasks(in.Count());
			for (auto& task : tasks)
			{
				task = std::make_unique<Task>();
				task->event = in.Int(-1, events);
				task->state = in.Int(-1, states);
				task->wake = (int64_t)in.Number(8);
				task->arguments = in.Items();
				task->stack = in.Items();
				const size_t frames = in.Count();
				if (frames == 0 || frames > (size_t)MaxCallDepth)
					return false;
				for (size_t i = 0; i < frames; i++)
				{
					Frame frame;
					frame.function = in.Int(0, (int32_t)m_program->functions.size());
					const Function& function = m_program->functions[frame.function];
					frame.pc = in.Int(0, (int32_t)function.code.size());
					frame.base = in.Int(0, (int32_t)task->stack.size() + 1);
					if ((size_t)frame.base + function.locals > task->stack.size())
						return false;
					task->frames.push_back(frame);
				}
			}
			if (in.at != data.size())
				return false;
			m_now = now;
			m_state = state;
			m_stopped = stopped;
			m_failed = false;
			m_globals = std::move(globals);
			m_whens = std::move(whens);
			m_events = std::move(waiting);
			m_tasks = std::move(tasks);
			return true;
		}
		catch (const Damaged&)
		{
			return false;
		}
	}
}
