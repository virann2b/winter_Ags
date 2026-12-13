#include "FriendStatusUI.h"

#include "../../Friend/FriendManager.h"
#include "../../Enemy/EnemyBase.h"
#include "../Enemy/EnemyStatusUI.h"

FriendStatusUI::FriendStatusUI(const FriendManager& friendManager)
	:
	UIBase(),
	friendManager(friendManager)
{
}

void FriendStatusUI::Draw(void)
{
	for (const EnemyBase* body : friendManager.GetActiveFriends())
	{
		//頭の上を画面座標に変換
		const VECTOR screen = ConvWorldPosToScreenPos(body->GetUIPos().ToVECTOR());

		//カメラの後ろ側なら描かない
		if (screen.z <= 0.0f || screen.z >= 1.0f) { continue; }

		//バーの左上（中心をUI位置に合わせる）
		const int left = (int)screen.x - BAR_WIDTH / 2;
		const int top = (int)screen.y - BAR_HEIGHT / 2;

		//背景
		DrawBox(left, top, left + BAR_WIDTH, top + BAR_HEIGHT, BACK_COLOR, true);

		//HPの割合分
		const CharacterBase::CharacterStatus& status = body->GetStatus();
		const float rate = GetRate((float)status.hp, (float)status.maxHp);
		DrawBox(left, top, left + (int)(BAR_WIDTH * rate), top + BAR_HEIGHT, HP_COLOR, true);

		//枠
		DrawBox(left, top, left + BAR_WIDTH, top + BAR_HEIGHT, FRAME_COLOR, false);

		//スキル名（スキルを使った時だけ・HPバーの上）
		EnemyStatusUI::DrawSkillName(*body, (int)screen.x, top - 6);
	}
}
