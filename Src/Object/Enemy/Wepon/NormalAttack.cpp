#include "NormalAttack.h"

#include "../../../Utility/Utility.h"

#include "../../Common/Collider/SphereCollider.h"

NormalAttack::NormalAttack(const Transform& ownerTrans, bool isFriend, const std::string& attackId)
	:
	ownerTrans(ownerTrans),
	isFriend_(isFriend),
	attackId(attackId),
	attackColl(nullptr)
{
}

void NormalAttack::Load(void)
{
#pragma region オブジェクト設定

	//移動判定ON
	SetDynamicFlg(true);
	//重力OFF
	SetGravityFlg(false);
	//コライダー同士の押し出しOFF
	SetPushFlg(false);

#pragma endregion

	//お友達の通常攻撃は敵に、敵の通常攻撃はプレイヤー・お友達に当たるタグにする
	const COLLIDER_TAG tag = isFriend_ ? COLLIDER_TAG::FriendNormalAttack : COLLIDER_TAG::EnemyNormalAttack;

	// 生成したコライダーをアクター所有コライダーに追加
	attackColl = new SphereCollider(tag, RADIUS, trans.pos);
	AddCollider(attackColl);

	//当たり判定OFF
	SetJudgeFlg(false);

	//攻撃パラメータ追加
	ApplyAttackParam("Enemy_NormalAttack", tag);
}

void NormalAttack::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	const COLLIDER_TAG otherTag = other.GetTag();

	//当たったら判定終了（敵の攻撃はプレイヤー・お友達、お友達の攻撃は敵）
	const bool isHit_ = isFriend_
		? (otherTag == COLLIDER_TAG::Enemy)
		: (otherTag == COLLIDER_TAG::Player || otherTag == COLLIDER_TAG::Friend);

	if (isHit_) { JudgeEnd(); }
}

void NormalAttack::JudgeStart(void)
{
	//新しい攻撃として通し番号を進める（同じ攻撃で2回当たらない・次の攻撃は当たる）
	if (attackColl) { attackColl->NextAttackSerial(); }

	SetJudgeFlg(true);
}

void NormalAttack::JudgeEnd(void)
{
	SetJudgeFlg(false);
}

void NormalAttack::SubUpdate(void)
{
	//正面の方向に位置を調整
	const Vector3 offset = ownerTrans.rotation.Rotate(offsetPos);

	trans.pos = ownerTrans.pos + offset;
}
