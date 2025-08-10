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

void PlayerOther::RunQueued(QueuedMove m) {
	// XXX not sure how braces in switch affect indentation
	switch (m.t) {
	case QueuedMove::MOVE: {
		auto [x, y] = m.args;
		GMI().MovePlayerToPos(ch, x, y);
		// Re-implement when we find a way to improve this visually
		/*struct {
			int x, y;
		} previous{
			ch->GetX(), ch->GetY()
		};
		auto isNormalMove = GMI().MovePlayerToPos(*ch, x, y);
		if (!isNormalMove) {
			// fade in at new position
			ch->SetBaseOpacity(0);
			dc_players.emplace_back(Shadow(previous.x, previous.y));
		}*/
	        break;
	}
	case QueuedMove::JUMP: {
		auto [x, y] = m.args;
		auto rc = ch->Jump(x, y);
		// TODO: is this still necessary?
		if (rc) {
			ch->SetMaxStopCount(ch->GetMaxStopCountForStep(ch->GetMoveFrequency()));
		}
	        break;
	}
	case QueuedMove::FACING: {
		auto facing = m.args[0];
		ch->SetFacing(facing);
	        break;
	}
	}
}
