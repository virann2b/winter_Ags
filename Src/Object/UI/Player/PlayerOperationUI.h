#pragma once
#include "../UIBase.h"

class Player;
class EnemyBase;
class FriendManager;

class PlayerOperationUI : public UIBase
{

public:

	PlayerOperationUI(const Player& player);
	~PlayerOperationUI(void) override = default;

	// 描画
	void Draw(void) override;

	//お友達の管理（十字キー左右のスキル停止の表示用）
	void SetFriendManager(const FriendManager* manager) { friendManager = manager; }

private:


#pragma region 定数


	// 操作図の表示位置（左上）と表示サイズ
	static constexpr int DRAW_POS_X = 1100;
	static constexpr int DRAW_POS_Y = 500;
	static constexpr int DRAW_SIZE = 300;

	// アイテム・召喚の操作図（十字キー）の表示位置（左上）
	static constexpr int ITEM_DRAW_POS_X = 40;
	static constexpr int ITEM_DRAW_POS_Y = DRAW_POS_Y;

	// 各スロットの丸の中心
	// 並びはスキルスロットの番号順・入力（PlayerSkill1～4）のボタンに合わせる
	// Y, A, B, X
	static constexpr int SLOT_CENTER_X[4] = { 150, 150, 245,  55 };
	static constexpr int SLOT_CENTER_Y[4] = {  55, 245, 150, 150 };
	// 丸の中に描くアイコンの大きさ
	static constexpr int ICON_SIZE = 68;

	// 使えないときの暗さ（0～255）
	static constexpr int DISABLE_BRIGHT = 90;

	// クールタイム中に重ねる Stop の大きさ
	static constexpr int STOP_ICON_SIZE = 56;

	// 十字キー画像の「Ⅰ」「Ⅱ」の丸の中心（画像の左上から。お友達の1枠目・2枠目）
	static constexpr int FRIEND_SKILL_CENTER_X[2] = { 55, 245 };
	static constexpr int FRIEND_SKILL_CENTER_Y = 150;

#pragma endregion

	//スロット取得用プレイヤー
	const Player& player;

	//お友達の管理（スキル停止の表示用）
	const FriendManager* friendManager = nullptr;

	//番号から敵を探す関数
	std::function<EnemyBase* (int)> findEnemy;

	//ロックオン中の敵の番号
	int lockOnEnemyId;

	// スキルメニューの描画
	void DrawSkillMenu(void) const;
};

