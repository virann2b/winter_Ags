#pragma once
#include "../../../Common/ActorBase/ActorBase.h"

class SphereCollider;

class Punch : public ActorBase
{
public:

	//isFriend：お友達のパンチ（敵に当たる）ならtrue
	Punch(const Transform& chilbiTrans, bool isFriend = false);

	~Punch() override = default;

	void Load(void) override;

	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result) override;

	//攻撃当たり判定開始
	void JudgeStart(void);
	//攻撃当たり判定終了
	void JudgeEnd(void);

	//パンチを出す位置を設定（使う側の正面基準。ボスなど体の大きい敵用）
	void SetOffset(const Vector3& pos) { offsetPos = pos; }

private:

	static constexpr float PUNCH_OFFSET_POS_Y = -20.0f;
	static constexpr float PUNCH_OFFSET_POS_Z = 100.0f;

	//パンチを出す位置（使う側の正面基準）
	Vector3 offsetPos = Vector3(0.0f, PUNCH_OFFSET_POS_Y, PUNCH_OFFSET_POS_Z);


	// プレイヤーのモデル制御情報の参照
	const Transform& chilbiTrans;

	//お友達のパンチか
	bool isFriend_;

	//パンチのコライダー（1回の攻撃ごとに通し番号を進める）
	SphereCollider* punchColl;

	void SubUpdate(void) override;
	//void SubDraw(void)override;


};

