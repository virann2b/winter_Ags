#pragma once

#include <vector>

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

		Control,	//操作説明

		Title,		//タイトル

		Max
	};

	//画面の種類
	enum class MODE
	{
		Main,		//メインの項目
		Slot,		//お友達の枠の一覧
		Friend,		//枠に呼ぶお友達の一覧
		Control,	//操作説明
	};

	//お友達の一覧の行の種類
	enum class FRIEND_LINE
	{
		Friend,		//お友達
		Clear,		//この枠を空ける
		Back,		//戻る
	};

	//お友達の一覧の1行
	struct FriendLine
	{
		FRIEND_LINE type;	//行の種類
		int index;			//お友達の番号（お友達の行のみ）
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

	//操作説明の列の左端（操作・キーボードとマウス・コントローラー）
	static constexpr int CONTROL_COL_X[3] = { 200, 520, 940 };
	//操作説明の1行目の上端・行の間隔
	static constexpr int CONTROL_TOP = 120;
	static constexpr int CONTROL_LINE_SPACE = 42;

	//色
	static constexpr unsigned int COLOR_SELECT = 0xffff00;	//選択中
	static constexpr unsigned int COLOR_NORMAL = 0xffffff;	//通常
	static constexpr unsigned int COLOR_LOST = 0x808080;	//いなくなったお友達

#pragma endregion

	//選択中の項目
	SELECT select;

	//今の画面
	MODE mode;

	//枠の一覧で選択中の行（枠の数の次は「戻る」）
	int slotSelect;

	//お友達の一覧で選択中の行
	int friendSelect;

	//お友達の管理
	FriendManager* friendManager;

	//メインの項目の更新・描画
	void UpdateMain(void);
	void DrawMain(void) const;

	//枠の一覧の更新・描画
	void UpdateSlot(void);
	void DrawSlot(void) const;

	//お友達の一覧の更新・描画
	void UpdateFriend(void);
	void DrawFriend(void) const;

	//操作説明の更新・描画
	void UpdateControl(void);
	void DrawControl(void) const;

	//お友達の一覧の行を作る（お友達・この枠を空ける・戻る）
	std::vector<FriendLine> MakeFriendLines(void) const;

	//お友達1体分の表示（名前・HP）
	void MakeFriendText(int index, char* text, int size) const;
};
