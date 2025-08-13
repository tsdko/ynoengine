#include <fmt/ostream.h>

#include "movequeue.h"
#include "game_multiplayer.h"
#include "../output.h"
#include "../game_map.h"
#include "../game_playerother.h"

std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m) {
	os << "MoveCommand[";
	if (m.flags & MoveQueue::Cmd::IS_JUMP) {
		os << "IS_JUMP ";
	}
	if (m.flags & MoveQueue::Cmd::HAS_FACING) {
		os << "HAS_FACING(";
		os << +m.extra;
		os << ") ";
	}
	os << "(" << m.x << ", " << m.y << ")";
	os << "]";
	return os;
}

// this assumes that the player is stopped
// return true if player moves normally, false if players teleports
static bool MovePlayerToPos(Game_PlayerOther& player, int x, int y) {
	int dx = x - player.GetX();
	int dy = y - player.GetY();
	int adx = abs(dx);
	int ady = abs(dy);
	if (dx == 0 && dy == 0) {
		return true;
	}
	if (Game_Map::LoopHorizontal() && adx == Game_Map::GetTilesX() - 1) {
		dx = dx > 0 ? -1 : 1;
		adx = 1;
	}
	if (Game_Map::LoopVertical() && ady == Game_Map::GetTilesY() - 1) {
		dy = dy > 0 ? -1 : 1;
		ady = 1;
	}
	if (adx > 1 || ady > 1 || !player.IsMultiplayerVisible()) {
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

MoveQueue::Cmd::Cmd(int x, int y, MoveQueue::Cmd::Flags flags, uint8_t extra)
	: x(x), y(y), flags(flags), extra(extra) {}

// character must be stopped, the move will fail otherwise
bool MoveQueue::Cmd::Move(Game_PlayerOther& ch) {
	if (!ch.IsStopping()) {
		Output::Error("MoveQueue::Cmd::Move unexpected error: the player is busy being animated");
	}
	bool is_normal_move = true;
	if (flags & IS_JUMP) {
		auto rc = ch.Jump(x, y);
		if (rc) {
			ch.SetMaxStopCount(ch.GetMaxStopCountForStep(ch.GetMoveFrequency()));
		}
	} else {
		is_normal_move = MovePlayerToPos(ch, x, y);
	}

	if (flags & HAS_FACING) {
		ch.SetFacing(extra);
	}

	return is_normal_move;
}

void MoveQueue::Push(Cmd&& cmd) {
	Output::Warning("pushing {} (size {})", cmd, sizeof (cmd));
	//Output::Warning("pushing {}", cmd);
	// FIXME: this *will* inf loop on sizes 0 and lower; negatives shouldn't be possible on most size_types but 0 should still be handled gracefully
	while (q.size() >= MAX_SIZE) {
		Output::Warning("spill, dropping {}", q.front());
		q.pop_front();
	}

	q.emplace_back(cmd);
}

bool MoveQueue::IsEmpty() {
	return q.empty();
}

MoveQueue::Cmd MoveQueue::Pop() {
	auto c = q.front();
	q.pop_front();
	return c;
}

void MoveQueue::PushMove(int x, int y) {
	Push(Cmd(x, y));
}

void MoveQueue::PushJump(int x, int y) {
	Push(Cmd(x, y, Cmd::IS_JUMP));
}

void MoveQueue::PushFacing(uint8_t facing, int cur_x, int cur_y) {
	if (!IsEmpty()) {
		cur_x = q.back().x;
		cur_y = q.back().y;
	}
	Push(Cmd(cur_x, cur_y, Cmd::HAS_FACING, facing));
}
template <> struct fmt::formatter<MoveQueue::Cmd> : fmt::ostream_formatter {};

