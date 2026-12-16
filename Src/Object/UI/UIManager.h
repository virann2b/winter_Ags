#pragma once
#include <vector>

#include "../Common/ActorBase/ActorBase.h"

class UIBase;

class UIManager : public ActorBase
{
public:

	UIManager(void);
	~UIManager(void) override = default;

	// 読み込み
	void Load(void) override;

	/// <summary>
	/// UIを登録する（登録した順に描画・解放はUIManagerが行う）
	/// </summary>
	/// <param name="ui">newで生成したUI</param>
	/// <returns>登録したUI</returns>
	UIBase* AddUI(UIBase* ui);

	// UIをまとめて表示・非表示にする（戦闘終了の演出中など）
	void SetVisible(bool isVisible) { SetIsDraw(isVisible); }

private:

	// 更新
	void SubUpdate(void) override;
	// 描画
	void SubDraw(void) override;
	// 解放
	void SubRelease(void) override;

	// 登録されているUI（描画順）
	std::vector<UIBase*> uiList;
};

