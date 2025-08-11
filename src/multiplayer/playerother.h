#ifndef EP_PLAYEROTHER_H
#define EP_PLAYEROTHER_H

#include <deque>
#include <memory>
#include "../output.h" // XXX temp

struct Game_PlayerOther;
struct Sprite_Character;
struct ChatName;
struct BattleAnimation;
#include "../game_playerother.h" // XXX temp
#include <iostream> // XXX temp
#include <fmt/ostream.h> // XXX temp

struct PlayerOther {
	struct MoveCommand {
		enum {
			MOVE,
			JUMP,
			FACING,
		} type;
		union {
			struct { int x, y; } pos;
			int facing;
		};

		static constexpr char const *type_str[] = {"MOVE", "JUMP", "FACING"};

		friend std::ostream& operator<<(std::ostream& os, const MoveCommand& m) {
			os << "MoveCommand[";
			os << type_str[m.type];
			if (m.type == MoveCommand::FACING) {
				os << m.facing;
			} else {
				os << "(" << m.pos.x << ", " << m.pos.y << ")";
			}
			os << "]";
			return os;
		}
	};

	class MoveQueue {
		// also consider the cost of having an additional custom api,
		// people having to figure out how it differs from the well-known one

		using Cmd = PlayerOther::MoveCommand;
		std::deque<PlayerOther::MoveCommand> q;
		using size_type = decltype(q)::size_type;
		size_type max_size;
		PlayerOther *p;

		void Push(MoveCommand&& cmd) {
			Output::Warning("pushing {}", cmd);
			while (q.size() >= max_size) {
				// diagonal movement updates facing based on current facing
				// so we have to make sure it's up to date;
				// facing updates aren't animated so they can be applied immediately
				if (q.front().type == MoveCommand::FACING) {
					Output::Warning("applying built-up {}", cmd);
					p->ch->SetFacing(q.front().facing);
				}
				q.pop_front();
			}

			q.emplace_back(cmd);
		}

		void PushOrReplace(MoveCommand&& cmd) {
			if (!q.empty() && cmd.type == q.back().type) {
				Output::Warning("replacing {}", cmd);
				q.back() = cmd;
				return;
			}
			Push(std::move(cmd));
		}

	public:
		// TODO: figure out a way to pass moving_queue_limit
		MoveQueue(PlayerOther *p, size_type max_size = 4) : p(p), max_size(max_size) {}

		// XXX temporary measure until we have a complete public interface
		std::deque<PlayerOther::MoveCommand>& Q() {
			return q;
		}

		bool IsEmpty() {
			return q.empty();
		}

		PlayerOther::MoveCommand Pop() {
			auto c = q.front();
			q.pop_front();
			return c;
		}

		void PushMove(int x, int y) {
			Push(Cmd{.type = Cmd::MOVE, .pos = {x, y}});
		}

		void PushJump(int x, int y) {
			Push(Cmd{.type = Cmd::JUMP, .pos = {x, y}});
		}

		// note: this doesn't contain coordinates so the queue must be able to contain at least 2 items
		// to ensure position isn't lost
		void PushFacing(int facing) {
			// having only the last explicit facing update is fine,
			// it's applied without animation and doesn't depend on anything
			PushOrReplace(Cmd{.type = Cmd::FACING, .facing = facing});
		}
	};

	bool account; // player is on an account
	MoveQueue mvq = MoveQueue(this); // queue of move commands
	std::unique_ptr<Game_PlayerOther> ch; // character
	std::unique_ptr<Sprite_Character> sprite;
	std::unique_ptr<ChatName> chat_name;
	std::unique_ptr<BattleAnimation> battle_animation; // battle animation

	// create a shadow of this
	// shadow has no name, no battle animation and no move commands
	// but it is visible, in other words this function modifies the
	// global drawable list
	//
	// a shadow must be put inside dc_players after creation
	// destroying shadows outside dc_players is undefined behavior
	PlayerOther Shadow(int x, int y);
};
template <> struct fmt::formatter<PlayerOther::MoveCommand> : fmt::ostream_formatter {};

#endif

