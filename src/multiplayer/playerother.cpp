#include "playerother.h"
#include "output.h"
#include "scene.h"
#include "drawable_mgr.h"
#include "../game_playerother.h"
#include "../sprite_character.h"
#include "../battle_animation.h"
#include "chatname.h"

PlayerOther PlayerOther::Shadow(int x, int y) {
	PlayerOther po;
	auto scene_map = Scene::Find(Scene::SceneType::Map);
	if (!scene_map) {
		Output::Error("unexpected, {}:{}", __FILE__, __LINE__);
		return po;
	}

	auto old_list = &DrawableMgr::GetLocalList();
	DrawableMgr::SetLocalList(&scene_map->GetDrawableList());

	po.ch.reset(new Game_PlayerOther(0));
	{
		auto& p = *po.ch;
		p.SetX(x);
		p.SetY(y);
		p.SetFacing(ch->GetFacing());
		p.SetSpriteGraphic(ch->GetSpriteName(), ch->GetSpriteIndex());
		p.SetMoveSpeed(ch->GetMoveSpeed());
		p.SetMoveFrequency(ch->GetMoveFrequency());
		p.SetThrough(true);
		p.SetLayer(ch->GetLayer());
		p.SetMultiplayerVisible(false);
		// shadow disappears slowly
		p.SetBaseOpacity(32);
	}
	po.sprite.reset(new Sprite_Character(po.ch.get()));
	po.sprite->SetTone(sprite->GetTone());
	DrawableMgr::SetLocalList(old_list);
	return po;
}

bool PlayerOther::RunQueued(QueuedMove *m) {
	// TODO check switch style
	switch (this.t) {
	case MOVE:
		auto [x, y] = m.args;
		GMI().MovePlayerToPos(this->ch, x, y);
		// Re-implement when we find a way to improve this visually
		/*struct {
			int x, y;
		} previous{
			this->ch->GetX(), this->ch->GetY()
		};
		auto isNormalMove = GMI().MovePlayerToPos(*ch, x, y);
		if (!isNormalMove) {
			// fade in at new position
			this->ch->SetBaseOpacity(0);
			dc_players.emplace_back(this->Shadow(previous.x, previous.y));
		}*/
	        break;
	case JUMP:
		auto [x, y] = m.args;
		auto rc = this->ch->Jump(x, y);
		// TODO: is this still necessary?
		if (rc) {
			this->ch->SetMaxStopCount(this->ch->GetMaxStopCountForStep(this->ch->GetMoveFrequency()));
		}
	        break;
	case FACING:
		auto facing = m.args[0];
		this->ch->SetFacing(facing);
	        break;
	}
}
