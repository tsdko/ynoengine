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
		bool is_jump;
		unsigned char facing;
		int x, y;
	};

	class MoveQueue {
		using Cmd = PlayerOther::MoveCommand;
		std::deque<PlayerOther::MoveCommand> q;
		PlayerOther *p;

		// return (x, y) with all queued move commands applied
		std::pair<int, int> FinalPos() {
			if (q.empty()) {
				return std::make_pair(p->ch->GetX(), p->ch->GetY());
			}
			return std::make_pair(q.back().x, q.back().y);
		}

		// return facing with all queued move commands applied
		// XXX: this is technically incorrect, moving modifies facing in non-obvious ways (diagonal), we just save the existing value
		// maybe: revert to prev model of optional facing, apply dropped commands immediately? (by stopping the character explicitly)
		// but it's worth trying to break the existing implementation first, I think this is an issue but maybe we're missing something and it's actually not?
		// I think it's because clients currently set facing changes explicitly even though they don't have to
		unsigned char FinalFacing() {
			if (q.empty()) {
				return p->ch->GetFacing();
			}
			return q.back().facing;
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
			q.emplace_back(Cmd{.facing = FinalFacing(), .x = x, .y = y});
		}

		void PushJump(int x, int y) {
			Output::Warning("pushing ({}, {}) jump", x, y);
			q.emplace_back(Cmd{.is_jump = true, .facing = FinalFacing(), .x = x, .y = y});
		}

		void PushFacing(unsigned char facing) {
			auto [x, y] = FinalPos();
			Output::Warning("pushing ({}, {}) facing {}", x, y, facing);
			q.emplace_back(MoveCommand{
				.facing = facing,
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

