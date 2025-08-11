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
	};

private:
	std::deque<Cmd> q;
	using size_type = decltype(q)::size_type;
	size_type max_size;
	PlayerOther *p;

	void Push(Cmd&& cmd);
	void PushOrReplace(Cmd&& cmd);

public:
	// TODO: figure out a way to pass moving_queue_limit
	MoveQueue(PlayerOther *p, size_type max_size = 4);
	bool IsEmpty();
	Cmd Pop();
	void PushMove(int x, int y);
	void PushJump(int x, int y);
	void PushFacing(int facing);
};
std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);

#endif

