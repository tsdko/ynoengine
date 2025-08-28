#include <fmt/ostream.h>

#include "movequeue.h"
#include "game_multiplayer.h"
#include "../output.h"
#include "../game_map.h"
#include "../game_playerother.h"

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

MoveQueue::Cmd::Cmd(int x, int y, Flags flags, uint8_t extra)
	: x(x), y(y), flags(flags), extra(extra) {}

bool MoveQueue::Cmd::Move(Game_PlayerOther& ch) {
	if (!ch.IsStopping()) {
		Output::Error("MoveQueue::Cmd::Move unexpected error: the player is busy being animated");
	}

	// applied before moving, meaning this is a snapshot of pre-move state rather than an override;
	// still effectively an override if this command's (x, y) is the same as the player's current (x, y)
	if (flags & HAS_FACING) {
		ch.SetFacing(extra);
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

	return is_normal_move;
}

std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m) {
	os << "MoveQueue::Cmd[";
	if (m.flags & MoveQueue::Cmd::Flags::IS_JUMP) {
		os << "IS_JUMP ";
	}
	if (m.flags & MoveQueue::Cmd::Flags::HAS_FACING) {
		os << "HAS_FACING(";
		os << +m.extra;
		os << ") ";
	}
	os << "(" << m.x << ", " << m.y << ")";
	os << "]";
	return os;
}
template <> struct fmt::formatter<MoveQueue::Cmd> : fmt::ostream_formatter {};

void MoveQueue::Push(Cmd&& cmd) {
	Output::Warning("pushing {} (size {})", cmd, sizeof (cmd));
	static_assert(MAX_SIZE > 0);
	// if player moves too fast
	while (q.size() >= MAX_SIZE) {
		Output::Warning("spill, dropping {}", q.front());
		auto dropped = q.front();
		q.pop_front();
		// copy over explicit facing (if any) so we have at least one in the queue;
		// required for correct facing during diagonal movement
		if ((dropped.flags & Cmd::Flags::HAS_FACING) && !(q.front().flags & Cmd::Flags::HAS_FACING)) {
			q.front().extra = dropped.extra;
			q.front().flags = Cmd::Flags(q.front().flags | Cmd::Flags::HAS_FACING);
		}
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
	Push(Cmd(x, y, Cmd::Flags::IS_JUMP));
}

void MoveQueue::PushFacing(uint8_t facing, int cur_x, int cur_y) {
	if (!IsEmpty()) {
		cur_x = q.back().x;
		cur_y = q.back().y;
	}
	Push(Cmd(cur_x, cur_y, Cmd::Flags::HAS_FACING, facing));
}
