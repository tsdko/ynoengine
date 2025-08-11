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
#include "../game_map.h" // XXX not temp, move with impl once moved

// this assumes that the player is stopped
// return true if player moves normally, false if players teleports
//static bool MovePlayerToPos(Game_PlayerOther& player, int x, int y) {
inline bool MovePlayerToPos(Game_PlayerOther& player, int x, int y) {
	if (!player.IsStopping()) {
		Output::Error("MovePlayerToPos unexpected error: the player is busy being animated");
	}
	int dx = x - player.GetX();
	int dy = y - player.GetY();
	int adx = abs(dx);
	int ady = abs(dy);
	if (Game_Map::LoopHorizontal() && adx == Game_Map::GetTilesX() - 1) {
		dx = dx > 0 ? -1 : 1;
		adx = 1;
	}
	if (Game_Map::LoopVertical() && ady == Game_Map::GetTilesY() - 1) {
		dy = dy > 0 ? -1 : 1;
		ady = 1;
	}
	if (adx > 1 || ady > 1 || (dx == 0 && dy == 0) || !player.IsMultiplayerVisible()) {
		player.SetX(x);
		player.SetY(y);
		return false;
	}
	using D = Game_Character::Direction;
	constexpr int dir[3][3]{
		{D::UpLeft,   D::Up,   D::UpRight},
		{D::Left,     0,       D::Right},
		{D::DownLeft, D::Down, D::DownRight},
	};
	player.Move(dir[dy+1][dx+1]);
	return true;
}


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

		bool Apply(Game_PlayerOther& ch) {
			// XXX try dequalifying, ugly
			switch (type) {
			case PlayerOther::MoveCommand::MOVE:
				return MovePlayerToPos(ch, pos.x, pos.y);
			case PlayerOther::MoveCommand::JUMP:
				//ch.Jump(pos.x, pos.y);
				// TODO: is this still necessary?
				if (ch.Jump(pos.x, pos.y)) {
					ch.SetMaxStopCount(ch.GetMaxStopCountForStep(ch.GetMoveFrequency()));
				}
				return true;
			case PlayerOther::MoveCommand::FACING:
				ch.SetFacing(facing);
				return true;
			}
			Output::Error("unexpected, {}:{}", __FILE__, __LINE__);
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
				q.front().Apply(*p->ch);
				q.pop_front();
				p->ch->SetRemainingStep(0);
				p->ch->UpdateMovement(0);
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

		void PushFacing(int facing) {
			Push(Cmd{.type = Cmd::FACING, .facing = facing});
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

