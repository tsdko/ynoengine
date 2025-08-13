#ifndef EP_MOVEQUEUE_H
#define EP_MOVEQUEUE_H

#include <deque>
#include <cstdint>
#include <ostream>

struct Game_PlayerOther;
struct Sprite_Character;
struct ChatName;
struct BattleAnimation;
struct PlayerOther;

class MoveQueue {
	// also consider the cost of having an additional custom api,
	// people having to figure out how it differs from the well-known one

public:
	class Cmd {
		enum Flags : uint8_t {
			IS_JUMP = 1 << 0,
			HAS_FACING = 1 << 1,
		};
		Flags flags;
		uint8_t extra;
		int x, y;

		Cmd(int x, int y, Flags flags = Flags(0), uint8_t extra = 0);
		friend class MoveQueue;
		friend std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);

	public:
		bool Move(Game_PlayerOther& ch);
	};

private:
	std::deque<Cmd> q;
	using size_type = decltype(q)::size_type;
	static constexpr size_type MAX_SIZE = 4;

	void Push(Cmd&& cmd);

public:
	bool IsEmpty();
	Cmd Pop();
	void PushMove(int x, int y);
	void PushJump(int x, int y);
	void PushFacing(uint8_t facing, int cur_x, int cur_y);
};
std::ostream& operator<<(std::ostream& os, const MoveQueue::Cmd& m);

#endif

