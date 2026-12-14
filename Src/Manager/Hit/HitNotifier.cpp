#include "HitNotifier.h"

void HitNotifier::AddObserver(std::unique_ptr<IHitObserver> observer)
{
	if (observer == nullptr) { return; }
	observers.push_back(std::move(observer));
}

void HitNotifier::ClearObservers(void)
{
	observers.clear();
}

void HitNotifier::Notify(const HitEvent& hitEvent) const
{
	for (const std::unique_ptr<IHitObserver>& observer : observers)
	{
		observer->OnHit(hitEvent);
	}
}
