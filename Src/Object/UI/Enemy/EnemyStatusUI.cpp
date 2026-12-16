#include "EnemyStatusUI.h"

#include <cstring>
#include <algorithm>

#include "../../Enemy/EnemyBase.h"

#include "../../../Application/Application.h"

#include "../../../Manager/Image/ImageManager.h"
#include "../../../Manager/Font/FontManager.h"


EnemyStatusUI::EnemyStatusUI(const std::vector<EnemyBase*>& enemies)
	:
	UIBase(),
	enemies(enemies)
{
}

void EnemyStatusUI::Draw(void)
{
	for (const EnemyBase* enemy : enemies)
	{
		//敵がいない、死亡している場合は何もしない
		if (enemy == nullptr || enemy->IsDead() || enemy->IsWaiting()) { continue; }

		DrawEnemy(*enemy);
	}
}

std::string EnemyStatusUI::GetElementTag(ELEMENT element)
{
	switch (element)
	{
	case ELEMENT::Physics:	return "Element_Physics";
	case ELEMENT::Fire:		return "Element_Fire";
	case ELEMENT::Ice:		return "Element_Ice";
	case ELEMENT::Wind:		return "Element_Wind";
	case ELEMENT::Thunder:	return "Element_Thunder";
	default:				return "";	//属性無し
	}
}

void EnemyStatusUI::DrawEnemy(const EnemyBase& enemy) const
{
	//ボスのHP・シールドは画面の上に出す（カメラの向きに関係なく表示）
	if (enemy.IsBoss()) { DrawBossBar(enemy); }

	//頭の上を画面座標に変換
	const VECTOR screen = ConvWorldPosToScreenPos(enemy.GetUIPos().ToVECTOR());

	//カメラの後ろ側なら描かない
	if (screen.z <= 0.0f || screen.z >= 1.0f) { return; }

	//バーの左上（中心をUI位置に合わせる）
	const int left = (int)screen.x - BAR_WIDTH / 2;
	const int top = (int)screen.y - BAR_HEIGHT / 2;

	//ボス以外は、頭の上にHPバーとシールド
	if (!enemy.IsBoss())
	{
		//背景
		DrawBox(left, top, left + BAR_WIDTH, top + BAR_HEIGHT, BACK_COLOR, true);

		//HPの割合分
		const CharacterBase::CharacterStatus& status = enemy.GetStatus();
		const float rate = GetRate((float)status.hp, (float)status.maxHp);
		DrawBox(left, top, left + (int)(BAR_WIDTH * rate), top + BAR_HEIGHT, HP_COLOR, true);

		//シールド（持っている敵だけ・HPバーの左）
		if (enemy.HasShield())
		{
			DrawShieldIcon(enemy, left - SHIELD_ICON_SPACE - SHIELD_ICON_SIZE / 2, (int)screen.y, SHIELD_ICON_SIZE);
		}
	}

	//スキル名（スキルを使った時だけ・HPバーの上）
	DrawSkillName(enemy, (int)screen.x, top - SKILL_NAME_SPACE);
	
	//弱点硬直中は「弱点！」
	if (enemy.IsWeakStun())
	{
		//弱点画像
		const Img::ImageData& weak = Img::GetIns().GetImage("Weak");
		const Img::ImageData& weakFrame = Img::GetIns().GetImage("WeakFrame");
		const Img::ImageData& weakFill = Img::GetIns().GetImage("WeakFill");


		//ボスは残り時間と属性を画面の上に出すので、頭の上には「弱点！」だけ
		if (!enemy.IsBoss())
		{
			//残り時間バー（HPバーの下・中身は枠の中央に置かれる）
			const int timeTop = top + BAR_HEIGHT + WEAK_TIME_BAR_SPACE;
			const int timeH = DrawFrameGauge(weakFrame, weakFill,
				(int)screen.x, timeTop, WEAK_TIME_DRAW_WIDTH, enemy.GetWeakStunRate());

			//弱点属性（残り時間バーの左隣・縦の中心をそろえる）
			const int timeLeft = (int)screen.x - WEAK_TIME_DRAW_WIDTH / 2;
			DrawWeakElement(enemy, timeLeft - ELEMENT_SPACE - ELEMENT_FRAME_SIZE / 2, timeTop + timeH / 2, ELEMENT_FRAME_SIZE);
		}

		//表示サイズ
		const float scale = (float)WEAK_DRAW_HEIGHT / (float)weak.sizeY;
		//表示位置
		const int drawH = (int)(weak.sizeY * scale);

		DrawRotaGraph((int)screen.x + WEAK_OFFSET_X, top - WEAK_TEXT_SPACE - drawH / 2, scale, 0.0f, weak.handle, true);
	}

}

void EnemyStatusUI::DrawBossBar(const EnemyBase& enemy) const
{
	//バーの左上（画面の上・中央）
	const int left = App::SCREEN_SIZE_X / 2 - BOSS_BAR_WIDTH / 2;
	const int top = BOSS_BAR_TOP;

	//名前（バーの左上）
	const int font = Font::GetIns().GetFont(FontKinds::Comand24);
	const int nameTop = top - BOSS_BAR_FRAME - BOSS_NAME_SPACE - GetFontSizeToHandle(font);
	DrawStringToHandle(left, nameTop, enemy.GetBossName().c_str(), BOSS_NAME_COLOR, font);

	//枠
	DrawBox(left - BOSS_BAR_FRAME, top - BOSS_BAR_FRAME,
		left + BOSS_BAR_WIDTH + BOSS_BAR_FRAME, top + BOSS_BAR_HEIGHT + BOSS_BAR_FRAME, BOSS_FRAME_COLOR, true);
	//背景
	DrawBox(left, top, left + BOSS_BAR_WIDTH, top + BOSS_BAR_HEIGHT, BACK_COLOR, true);

	//HPの割合分
	const CharacterBase::CharacterStatus& status = enemy.GetStatus();
	const float rate = GetRate((float)status.hp, (float)status.maxHp);
	DrawBox(left, top, left + (int)(BOSS_BAR_WIDTH * rate), top + BOSS_BAR_HEIGHT, HP_COLOR, true);

	//シールド（バーの左）
	if (enemy.HasShield())
	{
		DrawShieldIcon(enemy,
			left - BOSS_BAR_FRAME - SHIELD_ICON_SPACE - BOSS_SHIELD_ICON_SIZE / 2,
			top + BOSS_BAR_HEIGHT / 2, BOSS_SHIELD_ICON_SIZE);
	}

	//弱点硬直中：HPバーの下に、左に属性・右に残り時間
	if (enemy.IsWeakStun())
	{
		const int rowTop = top + BOSS_BAR_HEIGHT + BOSS_BAR_FRAME + BOSS_WEAK_ROW_SPACE;

		//列の左端（HPバーの左端から少し左へ）
		const int rowLeft = left + BOSS_WEAK_OFFSET_X;

		//残り時間バー（属性の枠の右隣から）
		const int timeLeft = rowLeft + BOSS_ELEMENT_FRAME_SIZE + ELEMENT_SPACE;
		const int timeH = DrawFrameGauge(
			Img::GetIns().GetImage("WeakFrame"), Img::GetIns().GetImage("WeakFill"),
			timeLeft + BOSS_WEAK_TIME_WIDTH / 2, rowTop, BOSS_WEAK_TIME_WIDTH, enemy.GetWeakStunRate());

		//属性（HPバーの左端の下・残り時間バーと縦の中心をそろえる）
		DrawWeakElement(enemy, rowLeft + BOSS_ELEMENT_FRAME_SIZE / 2, rowTop + timeH / 2, BOSS_ELEMENT_FRAME_SIZE);
	}
}

void EnemyStatusUI::DrawWeakElement(const EnemyBase& enemy, int centerX, int centerY, int frameSize) const
{
	const std::string elementTag = GetElementTag(enemy.GetWeakStunElement());
	if (elementTag.empty()) { return; }

	const int iconSize = (int)(frameSize * ELEMENT_ICON_RATE);

	//枠
	DrawImageCenter(centerX, centerY, frameSize, frameSize, Img::GetIns().GetImage("WeakElementFrame"));
	//アイコン
	DrawImageCenter(centerX, centerY, iconSize, iconSize, Img::GetIns().GetImage(elementTag));
}

void EnemyStatusUI::DrawShieldIcon(const EnemyBase& enemy, int centerX, int centerY, int size) const
{
	const double scale = size / SHIELD_IMAGE_SIZE;

	//ブレイク中は暗くして、復活までの進み具合をゲージで出す
	const bool isActive_ = enemy.IsShieldActive();
	const float shieldRate = isActive_ ? enemy.GetShieldRate() : enemy.GetShieldRegenRate();
	if (!isActive_) { SetDrawBright(SHIELD_BREAK_BRIGHT, SHIELD_BREAK_BRIGHT, SHIELD_BREAK_BRIGHT); }

	//縮小しても粗くならないように、周りの色を混ぜて描く
	SetDrawMode(DX_DRAWMODE_BILINEAR);

	//土台（空のゲージとアイコン）
	DrawRotaGraph(centerX, centerY, scale, 0.0, Img::GetIns().GetImage("ShieldBreak_Base").handle, true);
	//残っている分だけ金色のリング（右側＝12時のすぐ右から減っていく）
	//終わりを100%に固定して、始まりを (100 - 残り) にずらす
	DrawCircleGauge(centerX, centerY, 100.0, Img::GetIns().GetImage("ShieldBreak_Sub").handle, (1.0 - shieldRate) * 100.0, scale);

	//元に戻す（ほかの描画に影響しないように）
	SetDrawMode(DX_DRAWMODE_NEAREST);

	SetDrawBright(255, 255, 255);
}

void EnemyStatusUI::DrawSkillName(const EnemyBase& enemy, int centerX, int bottomY)
{
	if (!enemy.IsSkillNameShow()) { return; }

	const std::string& name = enemy.GetSkillName();
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	const int textW = GetDrawStringWidthToHandle(name.c_str(), (int)name.size(), font);
	const int textH = GetFontSizeToHandle(font);

	//背景の範囲（横は中央そろえ・下端をbottomYに合わせる）
	const int boxRight = centerX + textW / 2 + SKILL_NAME_PAD_X;
	const int boxLeft = centerX - textW / 2 - SKILL_NAME_PAD_X;
	const int boxBottom = bottomY;
	const int boxTop = bottomY - textH - SKILL_NAME_PAD_Y * 2;

	//消える直前は薄くする
	const float alpha = enemy.GetSkillNameAlpha();

	//背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(SKILL_NAME_BACK_ALPHA * alpha));
	DrawBox(boxLeft, boxTop, boxRight, boxBottom, SKILL_NAME_BACK_COLOR, true);

	//文字（お友達は色を変える）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(255 * alpha));
	const unsigned int color = enemy.IsFriend() ? SKILL_NAME_FRIEND_COLOR : SKILL_NAME_COLOR;
	DrawStringToHandle(centerX - textW / 2, boxTop + SKILL_NAME_PAD_Y, name.c_str(), color, font);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
