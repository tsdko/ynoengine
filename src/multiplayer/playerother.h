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

struct PlayerOther {
	struct MoveCommand {
		enum Extra {
			IS_JUMP = 1 << 31,
			HAS_FACING = 1 << 30,
		};
		static constexpr int FACING_MASK = 0b11;

		long extra;
		int x, y;

		void SetExtra(long extra) {
			this->extra = extra;
		}
	};

	class MoveQueue {
		using Cmd = PlayerOther::MoveCommand;
		std::deque<PlayerOther::MoveCommand> q;
		PlayerOther *p;

		// return (x, y) of the player with all pending move commands applied
		std::pair<int, int> FinalPos() {
			if (q.empty()) {
				return std::make_pair(p->ch->GetX(), p->ch->GetY());
			}
			return std::make_pair(q.back().x, q.back().y);
		}

	public:
		MoveQueue(PlayerOther *p) : p(p) {}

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
			Output::Warning("pushing ({}, {})", x, y);
			q.emplace_back(Cmd{.x = x, .y = y});
		}

		void PushJump(int x, int y) {
			Output::Warning("pushing ({}, {}) jump", x, y);
			q.emplace_back(Cmd{.extra = Cmd::IS_JUMP, .x = x, .y = y});
		}

		void PushFacing(int facing) {
			long extra_facing = Cmd::HAS_FACING | (facing & Cmd::FACING_MASK);
			// add facing to the last pushed element if it doesn't have one
			if (!q.empty() && (q.back().extra & Cmd::HAS_FACING) == 0) {
				Output::Warning("adding facing {} to ({}, {})", facing & Cmd::FACING_MASK, q.back().x, q.back().y);
				q.back().extra |= extra_facing;
				return;
			}
			auto [x, y] = FinalPos();
			Output::Warning("pushing ({}, {}) facing {}", x, y, facing & Cmd::FACING_MASK);
			q.emplace_back(MoveCommand{
				.extra = extra_facing,
				.x = x,
				.y = y,
			});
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

#endif

