#include "PlayerOperationUI.h"

#include "../../Player/Player.h"

#include "../../Enemy/EnemyBase.h"

#include "../../Skill/SkillBase.h"

#include "../../Friend/FriendManager.h"

#include "../../../Manager/Image/ImageManager.h"
#include "../../../Application/Application.h"


PlayerOperationUI::PlayerOperationUI(const Player& player)
	:
	UIBase(),
	player(player)
{
}

void PlayerOperationUI::Draw(void)
{
	//アイテム・召喚の操作（十字キー）は左側に常に表示
	const Img::ImageData& itemOperation = Img::GetIns().GetImage("Player_ItemOperation");
	DrawGraph(ITEM_DRAW_POS_X, ITEM_DRAW_POS_Y, itemOperation.handle, true);

	//十字キー左右でスキルを止めたお友達の枠は、「Ⅰ」「Ⅱ」の丸の上に Stop を重ねる
	if (friendManager)
	{
		for (int slot = 0; slot < FriendManager::GetSlotMax(); ++slot)
		{
			if (friendManager->IsSkillEnabled(slot)) { continue; }

			DrawImageCenter(ITEM_DRAW_POS_X + FRIEND_SKILL_CENTER_X[slot], ITEM_DRAW_POS_Y + FRIEND_SKILL_CENTER_Y,
				STOP_ICON_SIZE, STOP_ICON_SIZE, Img::GetIns().GetImage("SkillStop"));
		}
	}

	//デフォルトの操作方法
	const Img::ImageData& operation_1 = Img::GetIns().GetImage("Operation_1");

	//スキルメニュー中はスキルの操作
	if (player.IsSkillMenuOpen())
	{
		DrawSkillMenu();
		return;
	}
	else
	{
		//通常操作描画
		DrawGraph(1100, 500, operation_1.handle, true);
	}

	
	//今のフレームと１フレームが入力を受け付けている時のみ再生する
	if (player.IsChance())
	{
		//デフォルトの操作方法
		const Img::ImageData& operation_SP = Img::GetIns().GetImage("Operation_SP");
		DrawGraph(Application::SCREEN_SIZE_X_HALF - 30, Application::SCREEN_SIZE_Y_HALF, operation_SP.handle, true);
	}

}

void PlayerOperationUI::DrawSkillMenu(void) const
{
	const Img::ImageData& operation_2 = Img::GetIns().GetImage("Operation_2");

	//土台（空の丸4つ）
	DrawGraph(1100, 500, operation_2.handle, true);

	//画像の大きさを表示サイズに合わせる倍率
	const float scale = (float)DRAW_SIZE / (operation_2.sizeX);

	const int mp = player.GetStatus().mp;

	//説得
	const int recruitX = DRAW_POS_X + SLOT_CENTER_X[1];
	const int recruitY = DRAW_POS_Y + SLOT_CENTER_Y[1];
	DrawImageCenter(recruitX, recruitY, ICON_SIZE, ICON_SIZE,
		Img::GetIns().GetImage("Recruit"));

	for (int i = 0; i < Player::GetSkillSlotMax(); ++i)
	{
		const SkillBase* skill = player.GetSkill(i);
		if (skill == nullptr || skill->GetIconTag().empty()) { continue; }

		//丸の中心（画像の左上からの位置をそのまま足す）
		const int centerX = DRAW_POS_X + SLOT_CENTER_X[i];
		const int centerY = DRAW_POS_Y + SLOT_CENTER_Y[i];

		//クールタイム中か
		const bool isCool_ = player.GetSkillCoolRate(i) > 0.0f;

		//使えないとき（MP不足・発動中・クールタイム中）は暗くする
		const bool isUsable_ = (mp >= skill->GetMpCost()) && !skill->IsActive() && !isCool_;
		if (!isUsable_) { SetDrawBright(DISABLE_BRIGHT, DISABLE_BRIGHT, DISABLE_BRIGHT); }

		DrawImageCenter(centerX, centerY, ICON_SIZE, ICON_SIZE,
			Img::GetIns().GetImage(skill->GetIconTag()));

		SetDrawBright(255, 255, 255);

		//クールタイム中はアイコンの上に Stop を重ねる
		if (isCool_)
		{
			DrawImageCenter(centerX, centerY, STOP_ICON_SIZE, STOP_ICON_SIZE,
				Img::GetIns().GetImage("SkillStop"));
		}
	}
}
