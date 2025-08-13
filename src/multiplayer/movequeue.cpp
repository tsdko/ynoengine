#include <fmt/ostream.h>

#include "movequeue.h"
#include "game_multiplayer.h"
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

// character must be stopped, the move will fail otherwise
bool MoveQueue::Cmd::Move(Game_PlayerOther& ch) {
	if (!ch.IsStopping()) {
		Output::Error("MoveQueue::Cmd::Move unexpected error: the player is busy being animated");
	}
	switch (type) {
	case MOVE:
		return MovePlayerToPos(ch, pos.x, pos.y);
	case JUMP:
		if (ch.Jump(pos.x, pos.y)) {
			ch.SetMaxStopCount(ch.GetMaxStopCountForStep(ch.GetMoveFrequency()));
		}
		return true;
	case FACING:
		ch.SetFacing(facing);
		return true;
	}
	Output::Error("unexpected, {}:{}", __FILE__, __LINE__);
}

bool MoveQueue::Cmd::ForceMove(Game_PlayerOther& ch) {
	// cancel all pending movement animations
	ch.SetRemainingStep(0);
	ch.UpdateMovement(0);
	return Move(ch);
}

void MoveQueue::Push(Game_PlayerOther& ch, Cmd&& cmd) {
	Output::Warning("pushing {}", cmd);
	// if player moves too fast
		// XXX this is cool and all but should we make it this implicit? maybe it is better to keep it explicit in Game_Multiplayer::Update for clarity?
		// yeh but that would either mean letting it grow boundlessly like it does now on current master or repeating this while loop in every single call site of Push*
	// FIXME: this *will* inf loop on sizes 0 and lower; negatives shouldn't be possible on most size_types but 0 should still be handled gracefully
	while (q.size() >= MAX_SIZE) {
		Output::Warning("spill, applying {} now", q.front());
		// FIXME
		// very serious issue here: changing the player pos outside of that one Update spot
		// means we can no longer easily get last seen pos for shadow management
		q.front().ForceMove(ch);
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

