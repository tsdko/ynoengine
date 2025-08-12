#ifndef EP_MOVEQUEUE_H
#define EP_MOVEQUEUE_H

#include <deque>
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
		bool Move(Game_PlayerOther& ch);
		bool ForceMove(Game_PlayerOther& ch);
	};

private:
	std::deque<Cmd> q;
	using size_type = decltype(q)::size_type;
	static constexpr size_type MAX_SIZE = 4;
	PlayerOther *p;

	void Push(Game_PlayerOther& ch, Cmd&& cmd);

public:
	bool IsEmpty();
	Cmd Pop();
	void PushMove(Game_PlayerOther& ch, int x, int y);
	void PushJump(Game_PlayerOther& ch, int x, int y);
	void PushFacing(Game_PlayerOther& ch, int facing);
};
std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);

#endif

