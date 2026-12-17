#include "SkillWind.h"

#include <DxLib.h>

#include "../../../Manager/TimeScale/TimeScale.h"

#include "../../../Manager/Sound/SoundManager.h"

#include "../../Common/Collider/SphereCollider.h"

SkillWind::SkillWind(const Transform& userTrans, SKILL_USER user)
	:
	SkillBase(userTrans, user)
{
}

void SkillWind::Load(void)
{
	// モデルをロード
	trans.LoadModel("Skill/Wind/Wind");

	trans.scale = 0.5f;

	//オブジェクト初期設定
	SetUpSkillObject();

#pragma region パラメータ登録

	//属性登録
	element = ELEMENT::Wind;
	//スキルアイコン登録
	iconTag = "Element_Wind";
	//攻撃ID
	attackId = "Skill_Wind";
	//着弾エフェクト
	hitEffect = "Hit_Wind";

	//ダメージ量
	damage = WIND_DAMAGE;
	//攻撃サイズ
	collRadius = WIND_RADIUS;
	//攻撃スピード
	moveSpeed = WIND_SPEED;
	//スキル生存時間
	skillAliveTime = WIND_ALIVE_TIME;
	//スキル消費コスト
	mpCost = WIND_MP_COST;

#pragma endregion

	//当たり判定の追加
	AddSkillCollider();
}

void SkillWind::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	//当てる相手に当たったら消える
	if (IsTarget(other.GetTag())) { OnHitTarget(other); }
}

void SkillWind::SkillStart(void)
{
	//正面の方向に位置を調整
	const Vector3 offset = userTrans.rotation.Rotate(startOffset);
	//位置を更新
	trans.pos = userTrans.pos + offset;

	//スキル使用者の向きを取得
	moveDir = userTrans.rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f));

	//風魔法再生
	Snd::GetIns().Play("Wind");
}

void SkillWind::SkillUpdate(void)
{
	//まっすぐ進む
	trans.pos += moveDir * moveSpeed * TimeScale::Get();
}

void SkillWind::SubDraw(void)
{
	//【仮】モデルができるまで、半透明の緑の球で表示する
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);
	DrawSphere3D(trans.pos.ToVECTOR(), WIND_RADIUS, TEMP_DRAW_DIV, TEMP_DRAW_COLOR, TEMP_DRAW_COLOR, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
