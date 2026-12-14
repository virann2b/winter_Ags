#pragma once

#include "../SceneBase.h"

class PauseScene : public SceneBase
{
public:
	PauseScene(void);
	~PauseScene()override = default;

private:

	enum class SELECT
	{
		None = -1,

		Return,		//ゲームに戻る

		Control,	//操作説明

		Title,		//タイトルに戻る

		End,		//ゲーム終了

		Max
	};

	//画面の種類
	enum class MODE
	{
		Main,		//メインの項目
		Control,	//操作説明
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

#pragma region 定数

	//項目の間隔
	static constexpr int ITEM_SPACE = 100;

	//操作説明の列の左端（操作・キーボードとマウス・コントローラー）
	static constexpr int CONTROL_COL_X[3] = { 200, 520, 940 };
	//操作説明の1行目の上端・行の間隔
	static constexpr int CONTROL_TOP = 120;
	static constexpr int CONTROL_LINE_SPACE = 42;

	//色
	static constexpr unsigned int COLOR_SELECT = 0xffff00;	//選択中
	static constexpr unsigned int COLOR_NORMAL = 0xffffff;	//通常

#pragma endregion

	//選択中の項目
	SELECT select;

	//今の画面
	MODE mode;

	//タイトルに戻る途中か（フェード中に操作させない・音を再開しない）
	bool isToTitle_;



	//メインの項目の更新・描画
	void UpdateMain(void);
	void DrawMain(void) const;

	//操作説明の更新・描画
	void UpdateControl(void);
	void DrawControl(void) const;
};
