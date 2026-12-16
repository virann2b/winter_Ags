#pragma once

#include "../UIBase.h"

#include "../../Skill/ElementDefine.h"

#include <vector>


class EnemyBase;

class EnemyStatusUI : public UIBase
{
public:

	EnemyStatusUI(const std::vector<EnemyBase*>& enemies);

	~EnemyStatusUI() override = default;

	void Draw(void) override;

	//スキル名の表示（centerX：横の中心 / bottomY：下端）お友達のUIからも使う
	static void DrawSkillName(const EnemyBase& enemy, int centerX, int bottomY);

private:

#pragma region 定数

	// HPバーの大きさ（画面のピクセル）
	static constexpr int BAR_WIDTH = 70;
	static constexpr int BAR_HEIGHT = 8;

	static constexpr int WEAK_DRAW_HEIGHT = 60;
	static constexpr int WEAK_OFFSET_X = -50;

	//弱点属性の枠の大きさ（画面のピクセル）
	static constexpr int ELEMENT_FRAME_SIZE = 50;
	// 枠に対するアイコンの大きさ
	static constexpr float ELEMENT_ICON_RATE = 0.8f;
	// 残り時間バーとの隙間
	static constexpr int ELEMENT_SPACE = 4;

	static constexpr unsigned int HP_COLOR = 0xe03030;		// 赤
	static constexpr unsigned int BACK_COLOR = 0x303030;	// 背景

	// 「弱点！」をバーの上端からどれだけ上に出すか
	static constexpr int WEAK_TEXT_SPACE = 4;

	// 弱点硬直の残り時間バーを画面に表示する横幅
	static constexpr int WEAK_TIME_DRAW_WIDTH = 110;

	// HPバーと残り時間バーの隙間
	static constexpr int WEAK_TIME_BAR_SPACE = 5;

	// スキル名をHPバーの上端からどれだけ上に出すか
	static constexpr int SKILL_NAME_SPACE = 6;
	// スキル名の背景の余白
	static constexpr int SKILL_NAME_PAD_X = 14;
	static constexpr int SKILL_NAME_PAD_Y = 4;
	// スキル名の背景の濃さ（0～255）
	static constexpr int SKILL_NAME_BACK_ALPHA = 170;
	// スキル名の色
	static constexpr unsigned int SKILL_NAME_COLOR = 0xffe060;			// 敵
	static constexpr unsigned int SKILL_NAME_FRIEND_COLOR = 0x80e0ff;	// お友達
	static constexpr unsigned int SKILL_NAME_BACK_COLOR = 0x101018;

	// シールドのアイコン（HPバーの左）
	static constexpr int SHIELD_ICON_SIZE = 40;		// 表示サイズ
	static constexpr int SHIELD_ICON_SPACE = 6;		// HPバーとの隙間
	static constexpr int SHIELD_BREAK_BRIGHT = 100;	// ブレイク中の暗さ（0～255）
	static constexpr float SHIELD_IMAGE_SIZE = 80.0f;	// 元画像の大きさ

	// ボスのHPバー（画面の上・中央）
	static constexpr int BOSS_BAR_WIDTH = 600;			// 横幅
	static constexpr int BOSS_BAR_HEIGHT = 12;			// 高さ
	static constexpr int BOSS_BAR_TOP = 50;				// 画面の上からの位置
	static constexpr int BOSS_BAR_FRAME = 2;			// 枠の太さ
	static constexpr int BOSS_NAME_SPACE = 4;			// 名前とバーの隙間
	static constexpr int BOSS_SHIELD_ICON_SIZE = 48;	// シールドのアイコンの大きさ
	static constexpr unsigned int BOSS_FRAME_COLOR = 0x101010;	// 枠
	static constexpr unsigned int BOSS_NAME_COLOR = 0xffffff;	// 名前

	// ボスの弱点硬直（HPバーの下：左に属性・右に残り時間）
	static constexpr int BOSS_WEAK_ROW_SPACE = 16;			// HPバーとの隙間
	static constexpr int BOSS_WEAK_OFFSET_X = -40;			// HPバーの左端からの横のずらし（マイナスで左）
	static constexpr int BOSS_ELEMENT_FRAME_SIZE = 44;		// 属性の枠の大きさ
	static constexpr int BOSS_WEAK_TIME_WIDTH = 240;		// 残り時間バーの横幅


#pragma endregion


	// 敵の一覧（EnemyManagerのものを参照するだけ）
	const std::vector<EnemyBase*>& enemies;

	// 敵1体分の描画
	void DrawEnemy(const EnemyBase& enemy) const;

	// ボスのHPバー（画面の上）
	void DrawBossBar(const EnemyBase& enemy) const;

	// 弱点属性の枠とアイコン（centerX, centerY：中心 / frameSize：枠の大きさ）
	void DrawWeakElement(const EnemyBase& enemy, int centerX, int centerY, int frameSize) const;

	// シールドのアイコンとゲージ（centerX, centerY：中心 / size：表示サイズ）
	void DrawShieldIcon(const EnemyBase& enemy, int centerX, int centerY, int size) const;

	//属性に対応する画像取得
	static std::string GetElementTag(ELEMENT element);
};

