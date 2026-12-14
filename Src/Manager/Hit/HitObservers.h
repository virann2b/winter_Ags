#pragma once

#include "HitEvent.h"

// 当たったときにHIT SEを鳴らす係
class HitSoundObserver : public IHitObserver
{
public:

	void OnHit(const HitEvent& hitEvent) override;

private:

	// 弱点硬直中に当たったときのSE
	static constexpr const char* WEAK_HIT_SE = "SwordWeakHit";
};

// 当たったときにHitエフェクトを出す係
class HitEffectObserver : public IHitObserver
{
public:

	void OnHit(const HitEvent& hitEvent) override;
};
