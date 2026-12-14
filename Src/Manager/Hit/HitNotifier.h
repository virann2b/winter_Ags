#pragma once

#include <memory>
#include <vector>

#include "HitEvent.h"

class HitNotifier
{
public:

	// 取得
	static HitNotifier& GetIns(void) { static HitNotifier ins; return ins; }

	// オブザーバーを登録する
	void AddObserver(std::unique_ptr<IHitObserver> observer);

	// 登録したオブザーバーを全部消す
	void ClearObservers(void);

	// 当たったことを全オブザーバーに知らせる
	void Notify(const HitEvent& hitEvent) const;

private:

	HitNotifier(void) = default;
	~HitNotifier(void) = default;

	// コピー禁止
	HitNotifier(const HitNotifier&) = delete;
	HitNotifier& operator=(const HitNotifier&) = delete;

	// 登録されたオブザーバー
	std::vector<std::unique_ptr<IHitObserver>> observers;
};
