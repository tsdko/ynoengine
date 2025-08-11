#include <deque>
#include <memory>
#include <fmt/ostream.h>
#include "movequeue.h"
#include "playerother.h" // XXX check if this doesn't have to beheader-included instead (probably not)
#include "../output.h"
#include "../game_map.h"
#include "../game_playerother.h"

static constexpr char const *type_str[] = {"MOVE", "JUMP", "FACING"};
std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m) {
	os << "MoveCommand[";
	os << type_str[m.type];
	if (m.type == MoveQueue::Cmd::FACING) {
		os << m.facing;
	} else {
		os << "(" << m.pos.x << ", " << m.pos.y << ")";
	}
	os << "]";
	return os;
}

// this assumes that the player is stopped
// return true if player moves normally, false if players teleports
static bool MovePlayerToPos(Game_PlayerOther& player, int x, int y) {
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

bool MoveQueue::Cmd::Apply(Game_PlayerOther& ch) {
	// XXX try dequalifying, ugly
	switch (type) {
	case MoveQueue::Cmd::MOVE:
		return MovePlayerToPos(ch, pos.x, pos.y);
	case MoveQueue::Cmd::JUMP:
		//ch.Jump(pos.x, pos.y);
		// TODO: is this still necessary?
		if (ch.Jump(pos.x, pos.y)) {
			ch.SetMaxStopCount(ch.GetMaxStopCountForStep(ch.GetMoveFrequency()));
		}
		return true;
	case MoveQueue::Cmd::FACING:
		ch.SetFacing(facing);
		return true;
	}
	Output::Error("unexpected, {}:{}", __FILE__, __LINE__);
}

void MoveQueue::Push(Cmd&& cmd) {
	Output::Warning("pushing {}", cmd);
	// if player moves too fast
	while (q.size() >= max_size) {
		q.front().Apply(*p->ch);
		q.pop_front();
		p->ch->SetRemainingStep(0);
		p->ch->UpdateMovement(0);
	}

	q.emplace_back(cmd);
}

void MoveQueue::PushOrReplace(Cmd&& cmd) {
	if (!q.empty() && cmd.type == q.back().type) {
		Output::Warning("replacing {}", cmd);
		q.back() = cmd;
		return;
	}
	Push(std::move(cmd));
}

MoveQueue::MoveQueue(PlayerOther *p, size_type max_size) : p(p), max_size(max_size) {}

bool MoveQueue::IsEmpty() {
	return q.empty();
}

MoveQueue::Cmd MoveQueue::Pop() {
	auto c = q.front();
	q.pop_front();
	return c;
}

void MoveQueue::PushMove(int x, int y) {
	Push(Cmd{.type = Cmd::MOVE, .pos = {x, y}});
}

void MoveQueue::PushJump(int x, int y) {
	Push(Cmd{.type = Cmd::JUMP, .pos = {x, y}});
}

void MoveQueue::PushFacing(int facing) {
	Push(Cmd{.type = Cmd::FACING, .facing = facing});
}
template <> struct fmt::formatter<MoveQueue::Cmd> : fmt::ostream_formatter {};

