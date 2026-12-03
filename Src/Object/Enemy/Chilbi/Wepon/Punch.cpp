#include "Punch.h"

#include "../../../../Utility/Utility.h"

#include "../../../Common/Collider/SphereCollider.h"

Punch::Punch(const Transform& chilbiTrans, bool isFriend)
	:
	chilbiTrans(chilbiTrans),
	isFriend_(isFriend),
	punchColl(nullptr)
{
}

void Punch::Load(void)
{
#pragma region オブジェクト設定

	//移動判定ON
	SetDynamicFlg(true);
	//重力OFF
	SetGravityFlg(false);
	//コライダー同士の押し出しOFF
	SetPushFlg(false);

#pragma endregion

	//お友達のパンチは敵に、敵のパンチはプレイヤー・お友達に当たるタグにする
	const COLLIDER_TAG tag = isFriend_ ? COLLIDER_TAG::FriendPunch : COLLIDER_TAG::Enemy_ChilbiPunch;

	// 生成したコライダーをアクター所有コライダーに追加
	punchColl = new SphereCollider(tag, 80, trans.pos);
	AddCollider(punchColl);

	//当たり判定OFF
	SetJudgeFlg(false);

	//攻撃パラメータ追加
	ApplyAttackParam("ChilbiPunch", tag);

}

void Punch::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	const COLLIDER_TAG otherTag = other.GetTag();

	//当たったら判定終了（敵のパンチはプレイヤー・お友達、お友達のパンチは敵）
	const bool isHit_ = isFriend_
		? (otherTag == COLLIDER_TAG::Enemy)
		: (otherTag == COLLIDER_TAG::Player || otherTag == COLLIDER_TAG::Friend);

	if (isHit_) { JudgeEnd(); }
}

void Punch::JudgeStart(void)
{
	//新しい攻撃として通し番号を進める（同じパンチで2回当たらない・次のパンチは当たる）
	if (punchColl) { punchColl->NextAttackSerial(); }

	SetJudgeFlg(true);
}

void Punch::JudgeEnd(void)
{
	SetJudgeFlg(false);
}


void Punch::SubUpdate(void)
{
	//正面の方向に位置を調整
	const Vector3 offset = chilbiTrans.rotation.Rotate(Vector3(0.0f, PUNCH_OFFSET_POS_Y, PUNCH_OFFSET_POS_Z));

	trans.pos = chilbiTrans.pos + offset;

}