#include "McsScript.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

namespace Mcs
{
	const char* TypeName(Type type)
	{
		static const char* names[] = { "null", "integer", "bool", "text", "pos", "entity", "list" };
		return names[(int)type];
	}

	std::string Error::Text() const
	{
		return file + ":" + std::to_string(line) + (column ? ":" + std::to_string(column) : "") + ": " + message;
	}

	template <class Item> static int Find(const std::vector<Item>& items, const std::string& name)
	{
		for (size_t i = 0; i < items.size(); i++)
			if (items[i].name == name)
				return (int)i;
		return -1;
	}

	int Api::FindEvent(const std::string& name) const { return Find(events, name); }
	int Api::FindFunction(const std::string& name) const { return Find(functions, name); }
	int Api::FindValue(const std::string& name) const { return Find(values, name); }
	int Api::FindProperty(const std::string& name) const { return Find(properties, name); }
	int Api::FindMethod(const std::string& name) const { return Find(methods, name); }

	bool Api::IsNamespace(const std::string& name) const
	{
		const std::string start = name + ".";
		for (const ApiFunction& item : functions)
			if (item.name.compare(0, start.size(), start) == 0)
				return true;
		for (const ApiValue& item : values)
			if (item.name.compare(0, start.size(), start) == 0)
				return true;
		return false;
	}

	namespace
	{
		constexpr size_t MaxErrors = 100;
		constexpr int MaxNesting = 32; // of expressions and blocks, the parser is recursive and the stack has 1 MB
		constexpr int MaxChain = 128; // of operators in one expression

		struct Where { int file = 0, line = 0, column = 0; };

		enum class Tok : uint8_t { Name, Keyword, Number, Text, Symbol, NewLine, Indent, Dedent, End };

		struct Token
		{
			Tok type;
			std::string text;
			int32_t number;
			Where where;
		};

		const std::set<std::string> keywords = { "use", "const", "var", "func", "on", "when", "whenever", "state", "if",
			"elif", "else", "while", "for", "in", "break", "continue", "return", "pass", "goto", "wait", "until", "and",
			"or", "not", "true", "false", "null" };

		class Errors
		{
		public:
			Errors(std::vector<Error>& errors, const std::vector<std::string>& files) : m_errors(errors), m_files(files) {}
			void Add(const Where& where, const std::string& message)
			{
				if (m_errors.size() < MaxErrors)
					m_errors.push_back({ m_files[where.file], where.line, where.column, message });
			}
		private:
			std::vector<Error>& m_errors;
			const std::vector<std::string>& m_files;
		};

		// ---- text to tokens ----

		bool IsNameStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
		bool IsDigit(char c) { return c >= '0' && c <= '9'; }

		class Lexer
		{
		public:
			Lexer(const std::string& text, int file, Errors& errors) : m_text(text), m_file(file), m_errors(errors) {}

			std::vector<Token> Run()
			{
				size_t at = m_text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
				std::vector<int> indents = { 0 };
				int line = 0;
				while (at < m_text.size())
				{
					size_t end = m_text.find('\n', at);
					if (end == std::string::npos)
						end = m_text.size();
					m_line = m_text.substr(at, end - at);
					if (!m_line.empty() && m_line.back() == '\r')
						m_line.pop_back();
					at = end + 1;
					m_lineNumber = ++line;
					Line(indents);
				}
				m_lineNumber = line + 1;
				m_line.clear();
				for (; indents.size() > 1; indents.pop_back())
					Push(Tok::Dedent, "", 0);
				Push(Tok::End, "", 0);
				return std::move(m_tokens);
			}

		private:
			void Line(std::vector<int>& indents)
			{
				size_t at = 0;
				bool tab = false;
				for (; at < m_line.size() && (m_line[at] == ' ' || m_line[at] == '\t'); at++)
					tab |= m_line[at] == '\t';
				if (at == m_line.size() || m_line[at] == '#')
					return;
				int indent = (int)at;
				if (tab)
				{
					m_errors.Add(At(0), "tab in the indentation, use four spaces");
					indent = indents.back();
				}
				if (indent > indents.back())
				{
					if (indent != indents.back() + 4)
						m_errors.Add(At(0), "the indentation must be four spaces deeper");
					indents.push_back(indent);
					Push(Tok::Indent, "", at);
				}
				while (indent < indents.back())
				{
					indents.pop_back();
					Push(Tok::Dedent, "", at);
				}
				if (indent != indents.back())
				{
					m_errors.Add(At(0), "the indentation does not match any line above");
					if (indents.size() > 1)
						indents.back() = indent;
				}
				const size_t before = m_tokens.size();
				while (at < m_line.size() && m_line[at] != '#')
				{
					if (m_line[at] == ' ' || m_line[at] == '\t')
						at++;
					else
						at = One(at);
				}
				if (m_tokens.size() == before) // nothing readable, the parser needs something in the block
					Push(Tok::Keyword, "pass", 0);
				Push(Tok::NewLine, "", at);
			}

			size_t One(size_t at)
			{
				const char c = m_line[at];
				size_t end = at + 1;
				if (IsNameStart(c))
				{
					while (end < m_line.size() && (IsNameStart(m_line[end]) || IsDigit(m_line[end])))
						end++;
					const std::string name = m_line.substr(at, end - at);
					Push(keywords.count(name) ? Tok::Keyword : Tok::Name, name, at);
					return end;
				}
				if (IsDigit(c))
					return Number(at);
				if (c == '"')
					return Text(at);
				static const char* pairs[] = { "..", "==", "!=", "<=", ">=", "<<", ">>", "+=", "-=", "*=", "/=", "%=" };
				for (const char* pair : pairs)
					if (m_line.compare(at, 2, pair) == 0)
					{
						Push(Tok::Symbol, pair, at);
						return at + 2;
					}
				if (std::string("+-*/%=<>()[],.:|^&").find(c) != std::string::npos)
				{
					Push(Tok::Symbol, std::string(1, c), at);
					return end;
				}
				while (end < m_line.size() && ((uint8_t)m_line[end] & 0xC0) == 0x80)
					end++;
				m_errors.Add(At(at), "unknown character " + m_line.substr(at, end - at));
				return end;
			}

			size_t Number(size_t at)
			{
				size_t end = at;
				uint64_t number = 0;
				bool tooBig = false;
				const bool hex = m_line[at] == '0' && at + 1 < m_line.size() && (m_line[at + 1] == 'x' || m_line[at + 1] == 'X');
				if (hex)
				{
					end += 2;
					const size_t digits = end;
					for (; end < m_line.size() && isxdigit((uint8_t)m_line[end]); end++)
					{
						const char c = (char)(m_line[end] | 0x20);
						number = number << 4 | (uint32_t)(IsDigit(c) ? c - '0' : c - 'a' + 10);
						tooBig |= number > 0xFFFFFFFFull;
						if (tooBig)
							number = 0;
					}
					if (end == digits)
						m_errors.Add(At(at), "digits are missing after 0x");
				}
				else
					for (; end < m_line.size() && IsDigit(m_line[end]); end++)
					{
						number = number * 10 + (uint32_t)(m_line[end] - '0');
						tooBig |= number > 0x7FFFFFFFull;
						if (tooBig)
							number = 0;
					}
				size_t word = end;
				while (word < m_line.size() && (IsNameStart(m_line[word]) || IsDigit(m_line[word])))
					word++;
				const std::string unit = m_line.substr(end, word - end);
				if (unit == "s" && !hex)
					number *= TicksPerSecond;
				else if (unit == "ms" && !hex)
					number = (number * TicksPerSecond + 999) / 1000;
				else if (!unit.empty())
					m_errors.Add(At(at), "wrong number " + m_line.substr(at, word - at));
				if (tooBig || (!hex && number > 0x7FFFFFFFull))
				{
					m_errors.Add(At(at), "the number is too big");
					number = 0;
				}
				Push(Tok::Number, "", at, (int32_t)(uint32_t)number);
				return word;
			}

			size_t Text(size_t at)
			{
				std::string text;
				size_t end = at + 1;
				for (; end < m_line.size() && m_line[end] != '"'; end++)
				{
					if (m_line[end] != '\\')
					{
						text += m_line[end];
						continue;
					}
					const char c = ++end < m_line.size() ? m_line[end] : ' ';
					if (c == 'n') text += '\n';
					else if (c == '"' || c == '\\') text += c;
					else m_errors.Add(At(end - 1), "only \\\" \\\\ and \\n can follow \\ in a text");
				}
				if (end >= m_line.size())
					m_errors.Add(At(at), "the text has no closing \"");
				if (text.size() > (size_t)MaxTextLength)
				{
					m_errors.Add(At(at), "the text is too long");
					text.clear();
				}
				Push(Tok::Text, text, at);
				return std::min(end + 1, m_line.size());
			}

			// the column in characters; goes on from the last place, a long line would take too much time
			Where At(size_t at)
			{
				if (m_columnLine != m_lineNumber || at < m_columnAt)
				{
					m_columnLine = m_lineNumber;
					m_columnAt = 0;
					m_column = 1;
				}
				for (; m_columnAt < at && m_columnAt < m_line.size(); m_columnAt++)
					m_column += ((uint8_t)m_line[m_columnAt] & 0xC0) != 0x80;
				return { m_file, m_lineNumber, m_column };
			}

			void Push(Tok type, const std::string& text, size_t at, int32_t number = 0)
			{
				m_tokens.push_back({ type, text, number, At(at) });
			}

			const std::string& m_text;
			const int m_file;
			Errors& m_errors;
			std::string m_line;
			int m_lineNumber = 0;
			int m_columnLine = -1, m_column = 1;
			size_t m_columnAt = 0;
			std::vector<Token> m_tokens;
		};

		// ---- tokens to a tree ----

		enum class Ex : uint8_t { Constant, Name, List, Unary, Binary, And, Or, Member, Index, Call };

		struct Expr
		{
			Ex type;
			Where where;
			std::string name; // Name, Member
			Op op = Op::Add; // Unary, Binary
			Value value; // Constant
			std::vector<std::unique_ptr<Expr>> items; // operands; object, index; callee, arguments
			int depth = 1;
			void Add(std::unique_ptr<Expr> item)
			{
				depth = std::max(depth, item->depth + 1);
				items.push_back(std::move(item));
			}
		};
		using ExprPtr = std::unique_ptr<Expr>;

		enum class St : uint8_t { Var, Assign, If, While, ForRange, ForList, Break, Continue, Pass, Return, Goto, Wait, WaitUntil, Expression };

		struct Stmt;
		using Block = std::vector<std::unique_ptr<Stmt>>;

		struct Stmt
		{
			St type;
			Where where;
			std::string name; // variable, state
			bool compound = false; // += and the like
			Op op = Op::Add;
			std::vector<ExprPtr> items; // If: the conditions
			std::vector<Block> blocks; // If: one more than the conditions with else
		};

		struct HandlerTree
		{
			std::string word; // on, when, whenever
			std::string event;
			Where where;
			bool named = false; // the arguments are written
			std::vector<std::pair<std::string, Where>> arguments;
			ExprPtr condition;
			Block body;
			int state = -1;
		};

		struct FunctionTree
		{
			std::string name;
			Where where;
			std::vector<std::pair<std::string, Where>> arguments;
			Block body;
		};

		struct VariableTree { std::string name; Where where; ExprPtr value; };

		struct Tree
		{
			std::vector<std::pair<std::string, Where>> uses;
			std::vector<VariableTree> constants, variables;
			std::vector<FunctionTree> functions;
			std::vector<HandlerTree> handlers;
			std::vector<std::pair<std::string, Where>> states;
		};

		struct SyntaxError {}; // already reported

		class Parser
		{
		public:
			Parser(std::vector<Token> tokens, Errors& errors, Tree& tree) : m_tokens(std::move(tokens)), m_errors(errors), m_tree(tree) {}

			void Run()
			{
				while (Now().type != Tok::End)
				{
					if (Now().type == Tok::Dedent)
						m_at++;
					else
						Recover([this] { Item(); });
				}
			}

		private:
			const Token& Now() const { return m_tokens[m_at]; }
			bool Is(const char* text) const { return (Now().type == Tok::Symbol || Now().type == Tok::Keyword) && Now().text == text; }

			bool Take(const char* text)
			{
				if (!Is(text))
					return false;
				m_at++;
				return true;
			}

			[[noreturn]] void Fail(const std::string& expected)
			{
				const Token& token = Now();
				std::string found = "'" + token.text + "'";
				if (token.type == Tok::NewLine) found = "the end of the line";
				else if (token.type == Tok::End) found = "the end of the file";
				else if (token.type == Tok::Indent) found = "a deeper indentation";
				else if (token.type == Tok::Dedent) found = "the end of the block";
				else if (token.type == Tok::Number) found = "a number";
				else if (token.type == Tok::Text) found = "a text";
				m_errors.Add(token.where, "expected " + expected + ", found " + found);
				throw SyntaxError();
			}

			void Expect(const char* text) { if (!Take(text)) Fail("'" + std::string(text) + "'"); }

			std::string Name(const char* what)
			{
				if (Now().type != Tok::Name)
					Fail(what);
				return m_tokens[m_at++].text;
			}

			void Line()
			{
				if (Now().type != Tok::NewLine)
					Fail("the end of the line");
				m_at++;
			}

			// after an error goes on with the next line, without its block
			template <class Work> void Recover(Work work)
			{
				const size_t start = m_at;
				const int nesting = m_nesting;
				try
				{
					work();
				}
				catch (const SyntaxError&)
				{
					m_nesting = nesting;
					// the error may be deep in the blocks of the item: go back to its first line and skip all of it
					m_at = start;
					do
						SkipLine();
					while (Is("elif") || Is("else"));
				}
			}

			void SkipLine()
			{
				if (Now().type != Tok::Indent)
				{
					while (Now().type != Tok::NewLine && Now().type != Tok::End)
						m_at++;
					if (Now().type == Tok::NewLine)
						m_at++;
				}
				for (int depth = 0; Now().type != Tok::End; m_at++)
				{
					depth += Now().type == Tok::Indent;
					if (depth == 0)
						break;
					depth -= Now().type == Tok::Dedent;
					if (depth == 0)
					{
						m_at++;
						break;
					}
				}
			}

			struct Deeper
			{
				Deeper(Parser& parser) : m_parser(parser)
				{
					if (++m_parser.m_nesting > MaxNesting)
					{
						m_parser.m_errors.Add(m_parser.Now().where, "nested too deep");
						throw SyntaxError();
					}
				}
				~Deeper() { m_parser.m_nesting--; }
				Parser& m_parser;
			};

			void Item()
			{
				const Where where = Now().where;
				if (Take("use"))
				{
					if (Now().type != Tok::Text)
						Fail("the name of a file");
					m_tree.uses.push_back({ m_tokens[m_at++].text, where });
					Line();
				}
				else if (Is("const") || Is("var"))
				{
					const bool constant = Is("const");
					m_at++;
					const Where nameWhere = Now().where;
					const std::string name = Name("a name");
					Expect("=");
					ExprPtr value = Expression();
					Line();
					(constant ? m_tree.constants : m_tree.variables).push_back({ name, nameWhere, std::move(value) });
				}
				else if (Take("func"))
				{
					FunctionTree function;
					function.where = Now().where;
					function.name = Name("the name of the function");
					function.arguments = Arguments();
					function.body = Body();
					m_tree.functions.push_back(std::move(function));
				}
				else if (Take("state"))
				{
					const Where nameWhere = Now().where;
					const int state = (int)m_tree.states.size();
					m_tree.states.push_back({ Name("the name of the state"), nameWhere });
					Expect(":");
					Line();
					if (Now().type != Tok::Indent)
						Fail("a block with four more spaces");
					m_at++;
					while (Now().type != Tok::Dedent)
						Recover([&] { HandlerItem(state); });
					m_at++;
				}
				else if (Is("on") || Is("when") || Is("whenever"))
					HandlerItem(-1);
				else
					Fail("use, const, var, func, on, when, whenever or state");
			}

			void HandlerItem(int state)
			{
				HandlerTree handler;
				handler.state = state;
				handler.where = Now().where;
				handler.word = Now().text;
				if (Take("on"))
				{
					handler.where = Now().where;
					handler.event = Name("the name of an event");
					if (Is("("))
					{
						handler.named = true;
						handler.arguments = Arguments();
					}
				}
				else if (Take("when") || Take("whenever"))
					handler.condition = Expression();
				else
					Fail("on, when or whenever");
				handler.body = Body();
				m_tree.handlers.push_back(std::move(handler));
			}

			std::vector<std::pair<std::string, Where>> Arguments()
			{
				std::vector<std::pair<std::string, Where>> names;
				Expect("(");
				while (!Is(")"))
				{
					const Where where = Now().where;
					names.push_back({ Name("a name"), where });
					if (!Is(")"))
						Expect(",");
				}
				m_at++;
				return names;
			}

			Block Body()
			{
				Deeper deeper(*this);
				Expect(":");
				Line();
				if (Now().type != Tok::Indent)
					Fail("a block with four more spaces");
				m_at++;
				Block block;
				while (Now().type != Tok::Dedent)
					Recover([&] { block.push_back(Statement()); });
				m_at++;
				return block;
			}

			std::unique_ptr<Stmt> Statement()
			{
				auto stmt = std::make_unique<Stmt>();
				stmt->where = Now().where;
				if (Take("var"))
				{
					stmt->type = St::Var;
					stmt->where = Now().where;
					stmt->name = Name("the name of the variable");
					Expect("=");
					stmt->items.push_back(Expression());
				}
				else if (Take("if"))
				{
					stmt->type = St::If;
					do
					{
						stmt->items.push_back(Expression());
						stmt->blocks.push_back(Body());
					} while (Take("elif"));
					if (Take("else"))
						stmt->blocks.push_back(Body());
					return stmt;
				}
				else if (Take("while"))
				{
					stmt->type = St::While;
					stmt->items.push_back(Expression());
					stmt->blocks.push_back(Body());
					return stmt;
				}
				else if (Take("for"))
				{
					stmt->where = Now().where;
					stmt->name = Name("the name of the variable");
					Expect("in");
					stmt->items.push_back(Expression());
					stmt->type = St::ForList;
					if (Take(".."))
					{
						stmt->type = St::ForRange;
						stmt->items.push_back(Expression());
					}
					stmt->blocks.push_back(Body());
					return stmt;
				}
				else if (Take("break")) stmt->type = St::Break;
				else if (Take("continue")) stmt->type = St::Continue;
				else if (Take("pass")) stmt->type = St::Pass;
				else if (Take("return"))
				{
					stmt->type = St::Return;
					if (Now().type != Tok::NewLine)
						stmt->items.push_back(Expression());
				}
				else if (Take("goto"))
				{
					stmt->type = St::Goto;
					stmt->where = Now().where;
					stmt->name = Name("the name of a state");
				}
				else if (Take("wait"))
				{
					stmt->type = Take("until") ? St::WaitUntil : St::Wait;
					stmt->items.push_back(Expression());
					if (stmt->type == St::WaitUntil && Take(","))
						stmt->items.push_back(Expression());
				}
				else
				{
					stmt->type = St::Expression;
					stmt->items.push_back(Expression());
					static const std::map<std::string, Op> assigns = { { "+=", Op::Add }, { "-=", Op::Sub }, { "*=", Op::Mul }, { "/=", Op::Div }, { "%=", Op::Mod } };
					const auto assign = Now().type == Tok::Symbol ? assigns.find(Now().text) : assigns.end();
					if (Is("=") || assign != assigns.end())
					{
						stmt->type = St::Assign;
						stmt->compound = assign != assigns.end();
						if (stmt->compound)
							stmt->op = assign->second;
						m_at++;
						stmt->items.push_back(Expression());
					}
					else if (stmt->items[0]->type != Ex::Call)
					{
						m_errors.Add(stmt->where, "the line does nothing");
						throw SyntaxError();
					}
				}
				Line();
				return stmt;
			}

			static ExprPtr Make(Ex type, const Where& where)
			{
				auto expr = std::make_unique<Expr>();
				expr->type = type;
				expr->where = where;
				return expr;
			}

			ExprPtr Expression() { return OrLevel(); }

			ExprPtr OrLevel()
			{
				Deeper deeper(*this);
				ExprPtr left = AndLevel();
				while (Is("or"))
					left = Join(Ex::Or, Op::BitOr, std::move(left), [this] { return AndLevel(); });
				return left;
			}

			ExprPtr AndLevel()
			{
				ExprPtr left = NotLevel();
				while (Is("and"))
					left = Join(Ex::And, Op::BitAnd, std::move(left), [this] { return NotLevel(); });
				return left;
			}

			template <class Right> ExprPtr Join(Ex type, Op op, ExprPtr left, Right right)
			{
				ExprPtr expr = Make(type, Now().where);
				m_at++;
				expr->op = op;
				expr->Add(std::move(left));
				expr->Add(right());
				return Checked(std::move(expr));
			}

			// a long chain makes a deep tree, the compiler goes through it recursively
			ExprPtr Checked(ExprPtr expr)
			{
				if (expr->depth > MaxChain)
				{
					m_errors.Add(expr->where, "the expression is too long");
					throw SyntaxError();
				}
				return expr;
			}

			ExprPtr NotLevel()
			{
				if (!Is("not"))
					return Compare();
				Deeper deeper(*this);
				ExprPtr expr = Make(Ex::Unary, Now().where);
				m_at++;
				expr->op = Op::Not;
				expr->Add(NotLevel());
				return expr;
			}

			ExprPtr Compare()
			{
				static const std::map<std::string, Op> ops = { { "==", Op::Eq }, { "!=", Op::Ne }, { "<", Op::Lt }, { "<=", Op::Le }, { ">", Op::Gt }, { ">=", Op::Ge } };
				ExprPtr left = Binary(0);
				const auto op = Now().type == Tok::Symbol ? ops.find(Now().text) : ops.end();
				if (op == ops.end()) // a < b < c is left for the caller, it finds no end of the line
					return left;
				return Join(Ex::Binary, op->second, std::move(left), [this] { return Binary(0); });
			}

			// operators of this level and the stronger ones, without a call for each level
			ExprPtr Binary(int level)
			{
				static const std::map<std::string, std::pair<int, Op>> ops = {
					{ "|", { 0, Op::BitOr } }, { "^", { 1, Op::BitXor } }, { "&", { 2, Op::BitAnd } }, { "<<", { 3, Op::Shl } }, { ">>", { 3, Op::Shr } },
					{ "+", { 4, Op::Add } }, { "-", { 4, Op::Sub } }, { "*", { 5, Op::Mul } }, { "/", { 5, Op::Div } }, { "%", { 5, Op::Mod } } };
				ExprPtr left = Unary();
				while (Now().type == Tok::Symbol)
				{
					const auto op = ops.find(Now().text);
					if (op == ops.end() || op->second.first < level)
						break;
					left = Join(Ex::Binary, op->second.second, std::move(left), [&] { return Binary(op->second.first + 1); });
				}
				return left;
			}

			ExprPtr Unary()
			{
				if (!Is("-"))
					return Postfix();
				Deeper deeper(*this);
				ExprPtr expr = Make(Ex::Unary, Now().where);
				m_at++;
				expr->op = Op::Neg;
				expr->Add(Unary());
				return expr;
			}

			ExprPtr Postfix()
			{
				ExprPtr expr = Atom();
				int length = 0;
				while (Is(".") || Is("(") || Is("["))
				{
					if (++length > MaxNesting)
						Fail("a shorter expression");
					const Where where = Now().where;
					if (Take("."))
					{
						ExprPtr member = Make(Ex::Member, Now().where);
						member->name = Name("a name after the dot");
						member->Add(std::move(expr));
						expr = std::move(member);
					}
					else if (Take("["))
					{
						ExprPtr index = Make(Ex::Index, where);
						index->Add(std::move(expr));
						index->Add(Expression());
						Expect("]");
						expr = std::move(index);
					}
					else
					{
						m_at++;
						ExprPtr call = Make(Ex::Call, expr->where);
						call->Add(std::move(expr));
						Items(*call, ")");
						expr = std::move(call);
					}
					expr = Checked(std::move(expr));
				}
				return expr;
			}

			void Items(Expr& expr, const char* end)
			{
				while (!Is(end))
				{
					expr.Add(Expression());
					if (!Is(end))
						Expect(",");
				}
				m_at++;
			}

			ExprPtr Atom()
			{
				const Token& token = Now();
				ExprPtr expr = Make(Ex::Constant, token.where);
				if (token.type == Tok::Number) expr->value = Value::Int(token.number);
				else if (token.type == Tok::Text) expr->value = Value::Text(token.text);
				else if (Is("true")) expr->value = Value::Bool(true);
				else if (Is("false")) expr->value = Value::Bool(false);
				else if (Is("null")) {}
				else if (token.type == Tok::Name)
				{
					expr->type = Ex::Name;
					expr->name = token.text;
				}
				else if (Take("("))
				{
					expr = Expression();
					Expect(")");
					return expr;
				}
				else if (Take("["))
				{
					expr->type = Ex::List;
					Items(*expr, "]");
					return expr;
				}
				else
					Fail("a value");
				m_at++;
				return expr;
			}

			std::vector<Token> m_tokens;
			size_t m_at = 0;
			int m_nesting = 0;
			Errors& m_errors;
			Tree& m_tree;
		};

		// ---- tree to the code ----

		const std::map<std::string, std::pair<Builtin, int>> builtins = { { "rand", { Builtin::Rand, 1 } }, { "min", { Builtin::Min, 2 } },
			{ "max", { Builtin::Max, 2 } }, { "abs", { Builtin::Abs, 1 } }, { "len", { Builtin::Len, 1 } }, { "append", { Builtin::Append, 2 } } };

		class Generator
		{
		public:
			Generator(Tree& tree, const Api& api, Kind kind, Program& program, Errors& errors)
				: m_tree(tree), m_api(api), m_kind(kind), m_program(program), m_errors(errors) {}

			void Run()
			{
				m_constants["TILE"] = Value::Int(TileSize);
				for (const FunctionTree& function : m_tree.functions)
				{
					if (m_functions.count(function.name) || builtins.count(function.name) || function.name == "native" || m_api.FindFunction(function.name) >= 0)
						m_errors.Add(function.where, "the function " + function.name + " already exists");
					m_functions[function.name] = AddFunction(function.name, function.where);
					m_program.functions.back().arguments = (int)function.arguments.size();
				}
				for (const auto& state : m_tree.states)
				{
					if (std::count(m_program.states.begin(), m_program.states.end(), state.first))
						m_errors.Add(state.second, "the state " + state.first + " already exists");
					m_program.states.push_back(state.first);
				}
				for (const VariableTree& constant : m_tree.constants)
				{
					Free(constant.name, constant.where);
					Value value;
					if (Constant(*constant.value, value))
						m_constants[constant.name] = value;
					else
						m_errors.Add(constant.value->where, "a constant can hold only numbers, texts and other constants above it");
					m_constants.insert({ constant.name, value });
				}

				m_program.init = Begin("var", Where());
				m_info[m_current].quiet = "the value of a variable";
				for (const VariableTree& variable : m_tree.variables)
				{
					Free(variable.name, variable.where);
					m_program.functions[m_current].file = variable.where.file;
					Compile(*variable.value);
					Emit(Op::StoreGlobal, (int)m_program.globals.size(), 0, variable.where);
					m_globals[variable.name] = (int)m_program.globals.size();
					m_program.globals.push_back(variable.name);
				}
				End(Where());

				for (const FunctionTree& function : m_tree.functions)
				{
					m_current = m_functions[function.name];
					Start();
					for (const auto& argument : function.arguments)
						Declare(argument.first, argument.second);
					Compile(function.body);
					End(function.where);
				}
				for (const HandlerTree& handler : m_tree.handlers)
					Compile(handler);
				CheckWaits();
			}

		private:
			struct Info
			{
				Where where;
				std::string quiet; // not empty: wait is not allowed, says where
				bool noGoto = false;
				bool waits = false, goes = false;
				std::vector<std::pair<int, Where>> calls;
			};

			struct Loop { std::vector<int> breaks, continues; };

			int AddFunction(const std::string& name, const Where& where)
			{
				Function function;
				function.name = name;
				function.file = where.file;
				m_program.functions.push_back(function);
				m_info.push_back({});
				m_info.back().where = where;
				return (int)m_program.functions.size() - 1;
			}

			int Begin(const std::string& name, const Where& where)
			{
				m_current = AddFunction(name, where);
				Start();
				return m_current;
			}

			void Start()
			{
				m_scopes.assign(1, {});
				m_loops.clear();
				m_used = 0;
			}

			void End(const Where& where)
			{
				EmitConstant(Value(), where);
				Emit(Op::Return, 0, 0, where);
			}

			// a name of a global variable or a constant is not used yet
			void Free(const std::string& name, const Where& where)
			{
				if (m_constants.count(name) || m_globals.count(name))
					m_errors.Add(where, name + " already exists");
				else if (m_api.FindValue(name) >= 0 || m_api.IsNamespace(name))
					m_errors.Add(where, name + " is a name of the game");
			}

			int Hidden()
			{
				Function& function = m_program.functions[m_current];
				function.locals = std::max(function.locals, m_used + 1);
				return m_used++;
			}

			int Declare(const std::string& name, const Where& where)
			{
				if (Local(name) >= 0 || m_globals.count(name) || m_constants.count(name))
					m_errors.Add(where, name + " already exists");
				const int slot = Hidden();
				m_scopes.back()[name] = slot;
				return slot;
			}

			int Local(const std::string& name) const
			{
				for (size_t i = m_scopes.size(); i-- > 0;)
				{
					const auto found = m_scopes[i].find(name);
					if (found != m_scopes[i].end())
						return found->second;
				}
				return -1;
			}

			int Emit(Op op, int a, int b, const Where& where)
			{
				std::vector<Instruction>& code = m_program.functions[m_current].code;
				code.push_back({ op, a, b, where.line });
				return (int)code.size() - 1;
			}

			int Here() const { return (int)m_program.functions[m_current].code.size(); }
			void Patch(int at) { m_program.functions[m_current].code[at].a = Here(); }

			void EmitConstant(const Value& value, const Where& where)
			{
				for (size_t i = 0; i < m_program.constants.size(); i++)
				{
					const Value& other = m_program.constants[i];
					if (other.type == value.type && other.x == value.x && (value.type != Type::Text || *other.text == *value.text))
					{
						Emit(Op::Const, (int)i, 0, where);
						return;
					}
				}
				m_program.constants.push_back(value);
				Emit(Op::Const, (int)m_program.constants.size() - 1, 0, where);
			}

			bool Constant(const Expr& expr, Value& value)
			{
				if (expr.type == Ex::Constant)
				{
					value = expr.value;
					return true;
				}
				if (expr.type == Ex::Name)
				{
					const auto found = m_constants.find(expr.name);
					if (found == m_constants.end())
						return false;
					value = found->second;
					return true;
				}
				Value a, b;
				if (expr.type == Ex::Unary && expr.op == Op::Neg && Constant(*expr.items[0], a) && a.type == Type::Int)
				{
					value = Value::Int((int32_t)(0u - (uint32_t)a.x));
					return true;
				}
				if (expr.type != Ex::Binary || !Constant(*expr.items[0], a) || !Constant(*expr.items[1], b) || a.type != Type::Int || b.type != Type::Int)
					return false;
				const uint32_t x = (uint32_t)a.x, y = (uint32_t)b.x;
				switch (expr.op)
				{
				case Op::Add: value = Value::Int((int32_t)(x + y)); return true;
				case Op::Sub: value = Value::Int((int32_t)(x - y)); return true;
				case Op::Mul: value = Value::Int((int32_t)(x * y)); return true;
				case Op::Div:
				case Op::Mod:
					if (b.x == 0)
						return false;
					if (b.x == -1)
						value = Value::Int(expr.op == Op::Div ? (int32_t)(0u - x) : 0);
					else
						value = Value::Int(expr.op == Op::Div ? a.x / b.x : a.x % b.x);
					return true;
				case Op::BitAnd: value = Value::Int(a.x & b.x); return true;
				case Op::BitOr: value = Value::Int(a.x | b.x); return true;
				case Op::BitXor: value = Value::Int(a.x ^ b.x); return true;
				case Op::Shl: value = Value::Int((int32_t)(x << (y & 31))); return true;
				case Op::Shr: value = Value::Int(a.x >> (y & 31)); return true;
				default: return false;
				}
			}

			void Compile(const HandlerTree& handler)
			{
				if (handler.word != "on")
				{
					When when;
					when.state = handler.state;
					when.every = handler.word == "whenever";
					when.condition = Begin(handler.word, handler.where);
					m_info[m_current].quiet = "a condition";
					m_info[m_current].noGoto = true;
					Compile(*handler.condition);
					Emit(Op::CheckBool, 0, 0, handler.where);
					Emit(Op::Return, 0, 0, handler.where);
					when.body = Begin(handler.word, handler.where);
					Compile(handler.body);
					End(handler.where);
					m_program.whens.push_back(when);
					return;
				}
				const int event = m_api.FindEvent(handler.event);
				if (event < 0 || !(m_api.events[event].kinds & (uint8_t)m_kind))
				{
					m_errors.Add(handler.where, event < 0 ? "unknown event " + handler.event : "the event " + handler.event + " does not come to this kind of script");
					return;
				}
				const ApiEvent& api = m_api.events[event];
				if (api.place == Place::State && handler.state < 0)
					m_errors.Add(handler.where, "on " + handler.event + " belongs into a state");
				if (api.place == Place::Outside && handler.state >= 0)
					m_errors.Add(handler.where, "on " + handler.event + " belongs outside the states");
				for (const Handler& other : m_program.handlers)
					if (other.event == event && other.state == handler.state)
						m_errors.Add(handler.where, "on " + handler.event + " is here twice");
				if (handler.named && (int)handler.arguments.size() != api.arguments)
					m_errors.Add(handler.where, "on " + handler.event + " has " + std::to_string(api.arguments) + " arguments");
				const int function = Begin("on " + handler.event, handler.where);
				m_program.functions[function].arguments = api.arguments;
				if (!api.mayWait)
					m_info[function].quiet = "on " + handler.event;
				m_info[function].noGoto = handler.event == "exit";
				for (const auto& argument : handler.arguments)
					Declare(argument.first, argument.second);
				while (m_used < api.arguments)
					Hidden();
				m_event = event;
				Compile(handler.body);
				m_event = -1;
				End(handler.where);
				m_program.handlers.push_back({ event, handler.state, function });
			}

			void Compile(const Block& block)
			{
				m_scopes.push_back({});
				const int used = m_used;
				for (const auto& stmt : block)
					Compile(*stmt);
				m_used = used;
				m_scopes.pop_back();
			}

			void Compile(const Stmt& stmt)
			{
				const Where& where = stmt.where;
				switch (stmt.type)
				{
				case St::Var:
					Compile(*stmt.items[0]);
					Emit(Op::StoreLocal, Declare(stmt.name, where), 0, where);
					break;
				case St::Assign:
					Assign(stmt);
					break;
				case St::If:
				{
					std::vector<int> ends;
					for (size_t i = 0; i < stmt.items.size(); i++)
					{
						Compile(*stmt.items[i]);
						const int next = Emit(Op::JumpIfFalse, 0, 0, stmt.items[i]->where);
						Compile(stmt.blocks[i]);
						ends.push_back(Emit(Op::Jump, 0, 0, where));
						Patch(next);
					}
					if (stmt.blocks.size() > stmt.items.size())
						Compile(stmt.blocks.back());
					for (const int end : ends)
						Patch(end);
					break;
				}
				case St::While:
				{
					const int start = Here();
					Compile(*stmt.items[0]);
					const int out = Emit(Op::JumpIfFalse, 0, 0, where);
					m_loops.push_back({});
					Compile(stmt.blocks[0]);
					for (const int at : m_loops.back().continues)
						Patch(at);
					Emit(Op::Jump, start, 1, where);
					Patch(out);
					for (const int at : m_loops.back().breaks)
						Patch(at);
					m_loops.pop_back();
					break;
				}
				case St::ForRange:
				case St::ForList:
				{
					// hidden: the next number and the end, or the next index and the list
					const int used = m_used;
					m_scopes.push_back({});
					const bool range = stmt.type == St::ForRange;
					if (!range)
						EmitConstant(Value::Int(0), where);
					Compile(*stmt.items[0]);
					if (range)
						Compile(*stmt.items[1]);
					const int state = Hidden();
					Hidden();
					Emit(Op::StoreLocal, state + 1, 0, where);
					Emit(Op::StoreLocal, state, 0, where);
					Declare(stmt.name, where); // state + 2
					const int start = Here();
					const int next = Emit(range ? Op::RangeNext : Op::ListNext, 0, state, where);
					m_loops.push_back({});
					Compile(stmt.blocks[0]);
					for (const int at : m_loops.back().continues)
						Patch(at);
					Emit(Op::Jump, start, 1, where);
					Patch(next);
					for (const int at : m_loops.back().breaks)
						Patch(at);
					m_loops.pop_back();
					m_scopes.pop_back();
					m_used = used;
					break;
				}
				case St::Break:
				case St::Continue:
				{
					if (m_loops.empty())
					{
						m_errors.Add(where, stmt.type == St::Break ? "break outside a loop" : "continue outside a loop");
						break;
					}
					const int at = Emit(Op::Jump, 0, 0, where);
					(stmt.type == St::Break ? m_loops.back().breaks : m_loops.back().continues).push_back(at);
					break;
				}
				case St::Pass:
					break;
				case St::Return:
					if (stmt.items.empty())
						EmitConstant(Value(), where);
					else
						Compile(*stmt.items[0]);
					Emit(Op::Return, 0, 0, where);
					break;
				case St::Goto:
				{
					const auto state = std::find(m_program.states.begin(), m_program.states.end(), stmt.name);
					if (state == m_program.states.end())
						m_errors.Add(where, "unknown state " + stmt.name);
					if (m_info[m_current].noGoto)
						m_errors.Add(where, "goto is not allowed here");
					m_info[m_current].goes = true;
					Emit(Op::Goto, (int)(state - m_program.states.begin()), 0, where);
					break;
				}
				case St::Wait:
					NoteWait(where);
					Compile(*stmt.items[0]);
					Emit(Op::Wait, 0, 0, where);
					break;
				case St::WaitUntil:
				{
					NoteWait(where);
					const int used = m_used;
					const int left = Hidden(); // ticks to the end, null without it
					if (stmt.items.size() > 1)
						Compile(*stmt.items[1]);
					else
						EmitConstant(Value(), where);
					Emit(Op::StoreLocal, left, 0, where);
					const int start = Here();
					Compile(*stmt.items[0]);
					Emit(Op::Not, 0, 0, where);
					const int done = Emit(Op::JumpIfFalse, 0, 0, where);
					const int late = Emit(Op::WaitPoll, 0, left, where);
					Emit(Op::Jump, start, 0, where);
					Patch(done);
					Patch(late);
					m_used = used;
					break;
				}
				case St::Expression:
					Compile(*stmt.items[0]);
					Emit(Op::Pop, 0, 0, where);
					break;
				}
			}

			void NoteWait(const Where& where)
			{
				if (!m_info[m_current].quiet.empty())
					m_errors.Add(where, "wait is not allowed in " + m_info[m_current].quiet);
				m_info[m_current].waits = true;
			}

			void Assign(const Stmt& stmt)
			{
				const Expr& target = *stmt.items[0];
				const Expr& value = *stmt.items[1];
				if (target.type == Ex::Name)
				{
					int slot, global;
					if (!Variable(target, slot, global))
						return;
					if (stmt.compound)
						Emit(global ? Op::LoadGlobal : Op::LoadLocal, slot, 0, stmt.where);
					Compile(value);
					if (stmt.compound)
						Emit(stmt.op, 0, 0, stmt.where);
					Emit(global ? Op::StoreGlobal : Op::StoreLocal, slot, 0, stmt.where);
				}
				else if (target.type == Ex::Index)
				{
					int slot, global;
					if (target.items[0]->type != Ex::Name)
					{
						m_errors.Add(target.where, "only an item of a list in a variable can be changed");
						return;
					}
					if (!Variable(*target.items[0], slot, global))
						return;
					Compile(*target.items[1]);
					if (stmt.compound)
						Emit(Op::PeekIndexVar, slot, global, stmt.where);
					Compile(value);
					if (stmt.compound)
						Emit(stmt.op, 0, 0, stmt.where);
					Emit(Op::StoreIndexVar, slot, global, stmt.where);
				}
				else if (target.type == Ex::Member && !NamespaceOf(target))
				{
					const int property = m_api.FindProperty(target.name);
					if (property < 0)
						m_errors.Add(target.where, IsCoordinate(target.name) ? "a place cannot be changed in part, assign a whole one" : "unknown property " + target.name);
					else if (!m_api.properties[property].writable)
						m_errors.Add(target.where, target.name + " can only be read");
					Compile(*target.items[0]);
					if (stmt.compound)
					{
						Emit(Op::Dup, 0, 0, stmt.where);
						Emit(Op::GetProperty, property, 0, stmt.where);
					}
					Compile(value);
					if (stmt.compound)
						Emit(stmt.op, 0, 0, stmt.where);
					Emit(Op::SetProperty, property, 0, stmt.where);
				}
				else
					m_errors.Add(target.where, "this cannot be changed");
			}

			bool Variable(const Expr& name, int& slot, int& global)
			{
				slot = Local(name.name);
				global = 0;
				if (slot >= 0)
					return true;
				const auto found = m_globals.find(name.name);
				if (found != m_globals.end())
				{
					slot = found->second;
					global = 1;
					return true;
				}
				const bool known = m_constants.count(name.name) || m_api.FindValue(name.name) >= 0;
				m_errors.Add(name.where, known ? name.name + " cannot be changed" : "unknown variable " + name.name + ", a new one starts with var");
				return false;
			}

			static bool IsCoordinate(const std::string& name) { return name == "x" || name == "y" || name == "z"; }

			// "terrain" of terrain.raise, not a variable of the same name
			bool NamespaceOf(const Expr& member) const
			{
				const Expr& object = *member.items[0];
				return object.type == Ex::Name && Local(object.name) < 0 && !m_globals.count(object.name) && m_api.IsNamespace(object.name);
			}

			void LoadValue(const std::string& name, const Where& where)
			{
				const int value = m_api.FindValue(name);
				if (value < 0)
					m_errors.Add(where, "unknown name " + name);
				else if (!(m_api.values[value].kinds & (uint8_t)m_kind))
					m_errors.Add(where, name + " is not in this kind of script");
				Emit(Op::LoadValue, value, 0, where);
			}

			void Compile(const Expr& expr)
			{
				const Where& where = expr.where;
				switch (expr.type)
				{
				case Ex::Constant:
					EmitConstant(expr.value, where);
					break;
				case Ex::Name:
				{
					const int local = Local(expr.name);
					if (local >= 0)
						Emit(Op::LoadLocal, local, 0, where);
					else if (m_globals.count(expr.name))
						Emit(Op::LoadGlobal, m_globals[expr.name], 0, where);
					else if (m_constants.count(expr.name))
						EmitConstant(m_constants[expr.name], where);
					else
						LoadValue(expr.name, where);
					break;
				}
				case Ex::List:
					if (expr.items.size() > (size_t)MaxListItems)
						m_errors.Add(where, "the list is too long");
					for (const ExprPtr& item : expr.items)
						Compile(*item);
					Emit(Op::MakeList, (int)expr.items.size(), 0, where);
					break;
				case Ex::Unary:
					Compile(*expr.items[0]);
					Emit(expr.op, 0, 0, where);
					break;
				case Ex::Binary:
				{
					// a + b + c is deep on the left side, that goes without recursion
					std::vector<const Expr*> chain;
					const Expr* left = &expr;
					for (; left->type == Ex::Binary; left = left->items[0].get())
						chain.push_back(left);
					Compile(*left);
					for (; !chain.empty(); chain.pop_back())
					{
						Compile(*chain.back()->items[1]);
						Emit(chain.back()->op, 0, 0, chain.back()->where);
					}
					break;
				}
				case Ex::And:
				case Ex::Or:
				{
					Compile(*expr.items[0]);
					const int out = Emit(expr.type == Ex::And ? Op::JumpIfFalseKeep : Op::JumpIfTrueKeep, 0, 0, where);
					Compile(*expr.items[1]);
					Emit(Op::CheckBool, 0, 0, where);
					Patch(out);
					break;
				}
				case Ex::Member:
					if (NamespaceOf(expr))
					{
						LoadValue(expr.items[0]->name + "." + expr.name, where);
						break;
					}
					Compile(*expr.items[0]);
					if (IsCoordinate(expr.name))
						Emit(Op::GetProperty, -1 - (expr.name[0] - 'x'), 0, where);
					else
					{
						const int property = m_api.FindProperty(expr.name);
						if (property < 0)
							m_errors.Add(where, "unknown property " + expr.name);
						Emit(Op::GetProperty, property, 0, where);
					}
					break;
				case Ex::Index:
					Compile(*expr.items[0]);
					Compile(*expr.items[1]);
					Emit(Op::GetIndex, 0, 0, where);
					break;
				case Ex::Call:
					Call(expr);
					break;
				}
			}

			void CheckCount(const Where& where, const std::string& name, int count, int from, int to)
			{
				if (count >= from && count <= to)
					return;
				const std::string expected = from == to ? std::to_string(from) : std::to_string(from) + " to " + std::to_string(to);
				m_errors.Add(where, name + " needs " + expected + " arguments, here " + (count == 1 ? "is " : "are ") + std::to_string(count));
			}

			void Call(const Expr& expr)
			{
				const Expr& callee = *expr.items[0];
				const Where& where = expr.where;
				const int count = (int)expr.items.size() - 1;
				std::string name = callee.name;
				const bool space = callee.type == Ex::Member && NamespaceOf(callee);
				if (callee.type == Ex::Member && !space)
				{
					const int method = m_api.FindMethod(name);
					if (method < 0)
						m_errors.Add(callee.where, "unknown function " + name);
					else
						CheckCount(where, name, count, m_api.methods[method].minArguments, m_api.methods[method].maxArguments);
					Compile(*callee.items[0]);
					Arguments(expr);
					Emit(Op::CallMethod, method, count, where);
					return;
				}
				if (callee.type != Ex::Name && !space)
				{
					m_errors.Add(callee.where, "this is not a function");
					return;
				}
				if (space)
					name = callee.items[0]->name + "." + name;
				Arguments(expr);
				const auto own = m_functions.find(name);
				const auto builtin = builtins.find(name);
				const int api = m_api.FindFunction(name);
				if (own != m_functions.end())
				{
					CheckCount(where, name, count, m_program.functions[own->second].arguments, m_program.functions[own->second].arguments);
					m_info[m_current].calls.push_back({ own->second, where });
					Emit(Op::Call, own->second, count, where);
				}
				else if (builtin != builtins.end())
				{
					CheckCount(where, name, count, builtin->second.second, builtin->second.second);
					Emit(Op::CallBuiltin, (int)builtin->second.first, count, where);
				}
				else if (name == "native")
				{
					CheckCount(where, name, count, 0, 0);
					if (m_event < 0 || m_kind == Kind::Level)
						m_errors.Add(where, "native() belongs into an on handler of a creature, spell, projectile or effect");
					Emit(Op::Native, 0, 0, where);
				}
				else if (api >= 0)
				{
					const ApiFunction& function = m_api.functions[api];
					CheckCount(where, name, count, function.minArguments, function.maxArguments);
					if (!(function.kinds & (uint8_t)m_kind))
						m_errors.Add(where, name + " is not in this kind of script");
					if (function.waits)
					{
						if (!m_info[m_current].quiet.empty())
							m_errors.Add(where, name + " waits, it is not allowed in " + m_info[m_current].quiet);
						m_info[m_current].waits = true;
					}
					Emit(Op::CallApi, api, count, where);
				}
				else
					m_errors.Add(callee.where, "unknown function " + name);
			}

			void Arguments(const Expr& call)
			{
				for (size_t i = 1; i < call.items.size(); i++)
					Compile(*call.items[i]);
			}

			// wait and goto hidden in the called functions
			void CheckWaits()
			{
				for (bool changed = true; changed;)
				{
					changed = false;
					for (Info& info : m_info)
						for (const auto& call : info.calls)
						{
							const Info& called = m_info[call.first];
							if ((called.waits && !info.waits) || (called.goes && !info.goes))
							{
								info.waits |= called.waits;
								info.goes |= called.goes;
								changed = true;
							}
						}
				}
				for (const Info& info : m_info)
					for (const auto& call : info.calls)
					{
						const std::string& name = m_program.functions[call.first].name;
						if (!info.quiet.empty() && m_info[call.first].waits)
							m_errors.Add(call.second, name + " waits, it is not allowed in " + info.quiet);
						if (info.noGoto && m_info[call.first].goes)
							m_errors.Add(call.second, name + " uses goto, it is not allowed here");
					}
			}

			Tree& m_tree;
			const Api& m_api;
			const Kind m_kind;
			Program& m_program;
			Errors& m_errors;
			std::map<std::string, Value> m_constants;
			std::map<std::string, int> m_globals, m_functions;
			std::vector<Info> m_info; // by the functions of the program
			std::vector<std::map<std::string, int>> m_scopes;
			std::vector<Loop> m_loops;
			int m_current = 0;
			int m_used = 0;
			int m_event = -1;
		};
	}

	std::shared_ptr<const Program> Compile(const std::string& path, const Loader& loader, const Api& api, Kind kind,
		std::vector<Error>& errors)
	{
		errors.clear();
		auto program = std::make_shared<Program>();
		program->kind = kind;
		program->checksum = 0xCBF29CE484222325ull;
		program->files.push_back(path);
		Errors log(errors, program->files);
		Tree tree;
		std::vector<Where> usedAt(1);
		// the files of `use` are added at the end, each once
		for (size_t file = 0; file < program->files.size(); file++)
		{
			std::string text;
			if (!loader(program->files[file], text))
			{
				errors.push_back({ file ? program->files[usedAt[file].file] : path, usedAt[file].line, usedAt[file].column, "the file " + program->files[file] + " cannot be read" });
				continue;
			}
			for (const std::string& part : { program->files[file], text })
			{
				for (const char c : part)
					program->checksum = (program->checksum ^ (uint8_t)c) * 0x100000001B3ull;
				program->checksum = program->checksum * 0x100000001B3ull;
			}
			Tree part;
			Parser(Lexer(text, (int)file, log).Run(), log, part).Run();
			if (file)
			{
				for (const VariableTree& item : part.variables)
					log.Add(item.where, "a file of use can have only func and const");
				for (const HandlerTree& item : part.handlers)
					log.Add(item.where, "a file of use can have only func and const");
				part.variables.clear();
				part.handlers.clear();
				part.states.clear();
			}
			else
			{
				tree.variables = std::move(part.variables);
				tree.handlers = std::move(part.handlers);
				tree.states = std::move(part.states);
			}
			for (FunctionTree& item : part.functions)
				tree.functions.push_back(std::move(item));
			// constants of the used files first, the main file may need them
			tree.constants.insert(tree.constants.begin(), std::make_move_iterator(part.constants.begin()), std::make_move_iterator(part.constants.end()));
			for (const auto& use : part.uses)
				if (std::find(program->files.begin(), program->files.end(), use.first) == program->files.end())
				{
					program->files.push_back(use.first);
					usedAt.push_back(use.second);
				}
		}
		Generator(tree, api, kind, *program, log).Run();
		if (!errors.empty())
		{
			std::stable_sort(errors.begin(), errors.end(), [&](const Error& a, const Error& b)
				{
					const auto fileA = std::find(program->files.begin(), program->files.end(), a.file);
					const auto fileB = std::find(program->files.begin(), program->files.end(), b.file);
					return fileA != fileB ? fileA < fileB : a.line < b.line;
				});
			return nullptr;
		}
		return program;
	}
}
