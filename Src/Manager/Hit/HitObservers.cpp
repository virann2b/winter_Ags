#include "HitObservers.h"

#include "../AttackParam/AttackParamManager.h"
#include "../Sound/SoundManager.h"
#include "../Effect/EffectManager.h"

void HitSoundObserver::OnHit(const HitEvent& hitEvent)
{
	//HITSEが設定されてなかったら何もしない
	if (hitEvent.param == nullptr || hitEvent.param->hitSE.empty()) { return; }

	//弱点硬直中は弱点HIT、それ以外は攻撃IDのSE（プレイヤーが受けたときも攻撃IDのSEを鳴らす）
	const bool isWeak_ = hitEvent.isWeakHit_ && !hitEvent.isPlayerTarget_;
	Snd::GetIns().Play(isWeak_ ? WEAK_HIT_SE : hitEvent.param->hitSE);
}

void HitEffectObserver::OnHit(const HitEvent& hitEvent)
{
	//プレイヤーが受けたときは出さない
	if (hitEvent.isPlayerTarget_) { return; }

	//スキルは着弾エフェクトをスキル側で出すので、共通のヒットは出さない
	if (hitEvent.attackTag == COLLIDER_TAG::PlayerSkill || hitEvent.attackTag == COLLIDER_TAG::EnemySkill) { return; }

	//当たった敵の大きさに合わせて大きくする
	Eff::GetIns().Play("Hit", hitEvent.hitPos, Vector3(), hitEvent.effectScale);
}
