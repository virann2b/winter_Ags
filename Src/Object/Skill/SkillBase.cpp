#include "SkillBase.h"

#include "../../Manager/TimeScale/TimeScale.h"

#include "../Common/Collider/SphereCollider.h"

#include "../Common/Collider/CapsuleCollider.h"

SkillBase::SkillBase
(
	const Transform& userTrans,
	SKILL_USER user
):
	ActorBase(),
	user(user),
	mpCost(0),
	damage(1),
	collRadius(0.0f),
	moveSpeed(0.0f),
	scale(SCALE::None),
	distance(DISTANCE::None),
	step(STEP::None),
	moveDir(),
	skillAliveTime(60.0f),
	skillAliveCount(0.0f),
	userTrans(userTrans),
	element(ELEMENT::None)
{
}

bool SkillBase::Activate(void)
{
	//発動中は重ねて発動しない
	if (IsActive()) { return false; }

	skillAliveCount = 0.0f;

	//派生先の開始処理（位置・向きの決定など）
	//発動した瞬間の使用者の向きを使うため、ここで即座に行う
	SkillStart();

	//当たり判定・描画オン
	SetJudgeFlg(true);
	SetIsDraw(true);

	//発動するたびに新しい攻撃として扱う
	if (SkillColl != nullptr) { SkillColl->NextAttackSerial(); }

	step = STEP::Active;

	return true;
}

void SkillBase::SetUpSkillObject(void)
{
	//移動オン
	SetDynamicFlg(true);

	//重力押し出しオフ
	SetGravityFlg(false);
	SetPushFlg(false);

	//発動するまでは描画しない
	SetIsDraw(false);
}

void SkillBase::AddSkillCollider(void)
{
	//使用者に合わせてタグを決める
	const COLLIDER_TAG tag =
		(user == SKILL_USER::Enemy) ? COLLIDER_TAG::EnemySkill : COLLIDER_TAG::PlayerSkill;

	//コライダーの追加
	SkillColl = new SphereCollider(tag, collRadius, trans.pos);

	//コライダーの追加（属性・ダメージなどは攻撃IDからAttackTableの値を使う）
	AddCollider(SkillColl);
	ApplyAttackParam(attackId, tag);

	//当たり判定オフ（コライダー追加後でないと効かない）
	SetJudgeFlg(false);
}

void SkillBase::Finish(void)
{
	//発動中のみ終了へ
	if (step == STEP::Start || step == STEP::Active) { step = STEP::End; }
}

void SkillBase::OnHitTarget(const ColliderBase& target)
{
	//発動中に当たったときだけ
	if (step != STEP::Active) { return; }

	//当たった相手の体の中心から出す
	if (!hitEffect.empty()) { Eff::GetIns().Play(hitEffect, GetTargetFoot(target)); }

	Finish();
}

bool SkillBase::IsTarget(COLLIDER_TAG otherTag) const
{
	switch (user)
	{
	case SKILL_USER::Player:
	case SKILL_USER::PlayerFriend:
		return otherTag == COLLIDER_TAG::Enemy;

	case SKILL_USER::Enemy:
		//敵のスキルはプレイヤーとお友達に当たる
		return otherTag == COLLIDER_TAG::Player || otherTag == COLLIDER_TAG::Friend;

	default:
		return false;
	}
}

void SkillBase::SubUpdate(void)
{
	switch (step)
	{
	case STEP::None:
	{
		//未使用中は何もしない
		break;
	}
	case STEP::Start:
	{
		//開始処理はActivate()で行うので、ここでは発動中へ進めるだけ
		step = STEP::Active;

		break;
	}
	case STEP::Active:
	{
		//派生先の更新処理
		SkillUpdate();

		//生存時間を過ぎたら終了
		skillAliveCount += TimeScale::Get();
		if (skillAliveCount >= skillAliveTime) { step = STEP::End; }

		break;
	}
	case STEP::End:
	{
		//派生先の終了処理
		SkillEnd();

		//当たり判定・描画オフ
		SetJudgeFlg(false);
		SetIsDraw(false);

		//待機に戻す（1回だけ通る）
		step = STEP::None;

		break;
	}
	}
}

Vector3 SkillBase::GetTargetFoot(const ColliderBase& target)
{
	//体のカプセルなら、下側の端から半径の分だけ下（カプセルの一番下）
	if (target.GetShape() == COLLIDER_SHAPE::Capsule)
	{
		const CapsuleCollider& capsule = static_cast<const CapsuleCollider&>(target);
		const Vector3 start = capsule.GetStartPos();
		const Vector3 end = capsule.GetEndPos();

		Vector3 foot = (start.y < end.y) ? start : end;
		foot.y -= capsule.GetRadius();
		return foot;
	}

	//それ以外はコライダーの位置
	return target.GetPos();
}
