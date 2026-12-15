#pragma once

#include "../SceneBase.h"

class SkyBox;

class TitleScene : public SceneBase
{
public:

	enum class SELECT
	{
		None = -1,

		Game,		//ゲーム
		Option,		//オプション
		End,		//終了

		Max
	};

	TitleScene();
	~TitleScene()override = default;

	// 取得
	SELECT GetSelect(void) const { return select_; };

private:


	SELECT select_;

	//操作説明を表示フラグ
	bool isControlOpen_;

	//背景の空
	SkyBox* skyBox = nullptr;

#pragma region 背景のステージを回すカメラの定数

	//カメラが見る中心（ステージの中央）
	static constexpr float CAMERA_LOOK_X = 0.0f;
	static constexpr float CAMERA_LOOK_Y = 0.0f;
	static constexpr float CAMERA_LOOK_Z = 0.0f;

	//中心からカメラまでの距離
	static constexpr float CAMERA_DISTANCE = 2000.0f;
	//見下ろす角度（度）
	static constexpr float CAMERA_PITCH_DEG = 20.0f;
	//1フレームに回る角度（度）
	static constexpr float CAMERA_ROT_DEG = 0.05f;

#pragma endregion

#pragma region 操作説明の定数

	//列の左端（操作・キーボードとマウス・コントローラー）
	static constexpr int CONTROL_COL_X[3] = { 200, 520, 940 };
	//1行目の上端・行の間隔
	static constexpr int CONTROL_TOP = 120;
	static constexpr int CONTROL_LINE_SPACE = 42;
	//背景の暗さ（0～255）
	static constexpr int CONTROL_BACK_ALPHA = 200;
	//色
	static constexpr unsigned int COLOR_HEAD = 0xffff00;	//見出し
	static constexpr unsigned int COLOR_TEXT = 0xffffff;	//本文

#pragma endregion

	//操作説明の描画
	void DrawControl(void) const;

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	//初期化
	void SubPostInit(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// 描画（3Dの一番最初）
	void SubPreDraw(void)override;

	// UI描画
	void SubUiDraw(void)override;

	// 解放
	void SubPreRelease(void)override;

	// カメラ生成
	void CreateCamera(void)override;

#pragma endregion

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }
};