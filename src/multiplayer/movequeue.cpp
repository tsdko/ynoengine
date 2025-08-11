#include <deque>
#include <memory>
#include <fmt/ostream.h>

#include "movequeue.h"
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

// XXX: I don't like this name, feels too unclear, the relation to how it differs from Apply isn't clear either
bool MoveQueue::Cmd::ApplyNow(Game_PlayerOther& ch) {
	// cancel all pending movement animations
	ch.SetRemainingStep(0);
	ch.UpdateMovement(0);
	return Apply(ch);
}

void MoveQueue::Push(Game_PlayerOther& ch, Cmd&& cmd) {
	Output::Warning("pushing {}", cmd);
	// if player moves too fast
		// XXX this is cool and all but should we make it this implicit? maybe it is better to keep it explicit in Game_Multiplayer::Update for clarity?
		// yeh but that would either mean letting it grow boundlessly like it does now on current master or repeating this while loop in every single call site of Push*
	while (q.size() >= max_size) {
		q.front().ApplyNow(ch);
		q.pop_front();
	}

	q.emplace_back(cmd);
}

MoveQueue::MoveQueue(size_type max_size)
	: max_size(max_size) {}

bool MoveQueue::IsEmpty() {
	return q.empty();
}

MoveQueue::Cmd MoveQueue::Pop() {
	auto c = q.front();
	q.pop_front();
	return c;
}

void MoveQueue::PushMove(Game_PlayerOther& ch, int x, int y) {
	Push(ch, Cmd{.type = Cmd::MOVE, .pos = {x, y}});
}

void MoveQueue::PushJump(Game_PlayerOther& ch, int x, int y) {
	Push(ch, Cmd{.type = Cmd::JUMP, .pos = {x, y}});
}

void MoveQueue::PushFacing(Game_PlayerOther& ch, int facing) {
	Push(ch, Cmd{.type = Cmd::FACING, .facing = facing});
}
template <> struct fmt::formatter<MoveQueue::Cmd> : fmt::ostream_formatter {};

