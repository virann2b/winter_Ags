#pragma once

#include "../SceneBase.h"

class FriendManager;

class PauseScene : public SceneBase
{
public:
	//friendManager：お友達の召喚・取り消しに使う（ゲームシーン以外からはnullptr）
	PauseScene(FriendManager* friendManager = nullptr);
	~PauseScene()override = default;

private:

	enum class SELECT
	{
		None = -1,

		Return,		//ゲームに戻る

		Friend,		//お友達

		Title,		//タイトル

		Max
	};

	//画面の種類
	enum class MODE
	{
		Main,		//メインの項目
		Friend,		//お友達の一覧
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
	//お友達の一覧の行の間隔
	static constexpr int FRIEND_LINE_SPACE = 50;
	//お友達の一覧の左端・上端
	static constexpr int FRIEND_LEFT = 400;
	static constexpr int FRIEND_TOP = 200;

	//色
	static constexpr unsigned int COLOR_SELECT = 0xffff00;	//選択中
	static constexpr unsigned int COLOR_NORMAL = 0xffffff;	//通常
	static constexpr unsigned int COLOR_LOST = 0x808080;	//いなくなったお友達

#pragma endregion

	//選択中の項目
	SELECT select;

	//今の画面
	MODE mode;

	//お友達の一覧で選択中の行（お友達の数の次は「戻る」）
	int friendSelect;

	//お友達の管理
	FriendManager* friendManager;

	//メインの項目の更新・描画
	void UpdateMain(void);
	void DrawMain(void) const;

	//お友達の一覧の更新・描画
	void UpdateFriend(void);
	void DrawFriend(void) const;
};
