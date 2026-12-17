#pragma once

#include <string>

#include "../../Common/Vector3.h"
#include "../../Object/Common/Collider/ColliderTagDefine.h"

struct AttackParam;

struct HitEvent
{
	// 攻撃ID
	std::string attackId;

	// 攻撃IDのパラメータ参照
	const AttackParam* param = nullptr;

	// 攻撃してきたコライダーのタグ
	COLLIDER_TAG attackTag = COLLIDER_TAG::None;

	// 当たった位置（エフェクト用）
	Vector3 hitPos;

	// ヒットエフェクトの大きさ（当たった敵の大きさに合わせる）
	float effectScale = 1.0f;

	// 弱点硬直中にHITフラグ（弱点HITのSEに切り替える用）
	bool isWeakHit_ = false;

	// 攻撃を受けたのがプレイヤーか
	bool isPlayerTarget_ = false;

	// 死亡フラグ
	bool isDead_ = false;
};

// 当たったことを受け取る側
class IHitObserver
{
public:

	virtual ~IHitObserver(void) = default;

	// 攻撃が当たったときに呼ばれる
	virtual void OnHit(const HitEvent& hitEvent) = 0;
};
