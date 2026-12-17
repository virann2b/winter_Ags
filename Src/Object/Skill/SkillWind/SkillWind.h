#pragma once

#include"../SkillBase.h"

class SkillWind : public SkillBase
{
public:

	SkillWind(const Transform& userTrans, SKILL_USER user);
	~SkillWind()override = default;

	void Load(void) override;

	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result) override;

private:

#pragma region 定数

	//風の玉の半径
	static constexpr float WIND_RADIUS = 40.0f;
	//風の玉の速さ
	static constexpr float WIND_SPEED = 25.0f;
	//風の玉の生存時間
	static constexpr float WIND_ALIVE_TIME = 60.0f;
	//消費MP
	static constexpr int WIND_MP_COST = 20;
	//ダメージ量
	static constexpr int WIND_DAMAGE = 10;

	//【仮】モデルができるまでの描画用（球の分割数・色）
	static constexpr int TEMP_DRAW_DIV = 16;
	static constexpr unsigned int TEMP_DRAW_COLOR = 0x80ff80;

#pragma endregion

	//ウィンドの開始処理
	void SkillStart(void) override;
	//ウィンドの発動中処理
	void SkillUpdate(void) override;

	//【仮】モデルができるまでの描画
	void SubDraw(void) override;

};
