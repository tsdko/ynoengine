#ifndef EP_MOVEQUEUE_H
#define EP_MOVEQUEUE_H

#include <deque>
#include <memory>
#include <iostream> // XXX temp?

struct Game_PlayerOther;
struct Sprite_Character;
struct ChatName;
struct BattleAnimation;
struct PlayerOther;

class MoveQueue {
	// also consider the cost of having an additional custom api,
	// people having to figure out how it differs from the well-known one

public:
	struct Cmd {
		enum {
			MOVE,
			JUMP,
			FACING,
		} type;
		union {
			struct { int x, y; } pos;
			int facing;
		};

		friend std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);
		bool Apply(Game_PlayerOther& ch);
		bool ApplyNow(Game_PlayerOther& ch);
	};

private:
	std::deque<Cmd> q;
	using size_type = decltype(q)::size_type;
	size_type max_size;
	PlayerOther *p;

	void Push(Game_PlayerOther& ch, Cmd&& cmd);

public:
	// TODO: figure out a way to pass moving_queue_limit
	// XXX might want to take note of the fact max_size <= 0 is probably the same as 1 in behavor right now
	// (also verify it actually is)
	MoveQueue(size_type max_size = 4);
	bool IsEmpty();
	Cmd Pop();
	void PushMove(Game_PlayerOther& ch, int x, int y);
	void PushJump(Game_PlayerOther& ch, int x, int y);
	void PushFacing(Game_PlayerOther& ch, int facing);
};
std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);

#endif

