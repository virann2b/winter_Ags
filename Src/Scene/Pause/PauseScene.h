#pragma once

#include "../SceneBase.h"

class PauseScene : public SceneBase
{
public:
	PauseScene();
	~PauseScene()override = default;

private:

	enum class SELECT
	{
		None = -1,

		Return,		//ゲームに戻る

		Title,		//タイトル

		Max
	};

#pragma region 主要関数再定義

	//初期化
	void SubPostInit(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// UI描画
	void SubUiDraw(void)override;

	// 解放
	void SubPreRelease(void)override;

#pragma endregion

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }

	// ロード読み込みは行わない
	bool IsUseLoadingScreen(void)const override { return false; }

	//別シーンを挟んでもエフェクトを残す
	bool IsStopEffectOnRelease(void)const override { return false; } 

	//選択中の項目
	SELECT select;

};

