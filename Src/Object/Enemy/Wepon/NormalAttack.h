#pragma once
#include <string>
#include "../../Common/ActorBase/ActorBase.h"

class SphereCollider;

//敵の通常攻撃（全ての敵で共通の当たり判定）
class NormalAttack : public ActorBase
{
public:

	//攻撃IDの初期値
	static constexpr const char* DEFAULT_ATTACK_ID = "Enemy_NormalAttack";

	//ownerTrans：使う敵のTransform
	//isFriend：お友達の通常攻撃（敵に当たる）ならtrue
	//attackId：攻撃表のID（敵ごとに威力を変えたいときに指定）
	NormalAttack(const Transform& ownerTrans, bool isFriend = false, const std::string& attackId = DEFAULT_ATTACK_ID);

	~NormalAttack() override = default;

	void Load(void) override;

	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result) override;

	//攻撃当たり判定開始
	void JudgeStart(void);
	//攻撃当たり判定終了
	void JudgeEnd(void);

	//攻撃を出す位置を設定（使う側の正面基準。ボスなど体の大きい敵用）
	void SetOffset(const Vector3& pos) { offsetPos = pos; }

private:

	static constexpr float DEFAULT_OFFSET_POS_Y = -20.0f;
	static constexpr float DEFAULT_OFFSET_POS_Z = 100.0f;

	//当たり判定の半径
	static constexpr float RADIUS = 80.0f;

	//攻撃を出す位置（使う側の正面基準）
	Vector3 offsetPos = Vector3(0.0f, DEFAULT_OFFSET_POS_Y, DEFAULT_OFFSET_POS_Z);

	//使う敵のTransformの参照
	const Transform& ownerTrans;

	//お友達の通常攻撃か
	bool isFriend_;

	//攻撃表のID
	std::string attackId;

	//通常攻撃のコライダー（1回の攻撃ごとに通し番号を進める）
	SphereCollider* attackColl;

	void SubUpdate(void) override;
};
