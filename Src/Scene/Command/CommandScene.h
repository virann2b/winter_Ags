#pragma once

#include <vector>
#include <string>

#include "../SceneBase.h"

class FriendManager;
class Player;

//戦闘中にTabで開くコマンド（召喚・アイテム）
class CommandScene : public SceneBase
{
public:

	//開いたときに最初に出す画面
	enum class OPEN_TYPE
	{
		Main,		//メインの項目（Tab / View）
		Summon,		//お友達召喚の一覧（十字キー下）
		Item,		//アイテムの一覧（十字キー上）
	};

	//friendManager：お友達の召喚・帰還に使う / player：アイテムを使う / openType：最初に出す画面
	CommandScene(FriendManager* friendManager, Player* player, OPEN_TYPE openType = OPEN_TYPE::Main);
	~CommandScene()override = default;

private:

	//メインの項目
	enum class SELECT
	{
		None = -1,

		Summon,		//召喚

		Item,		//アイテム

		Back,		//戻る（戦闘再開）

		Max
	};

	//画面の種類
	enum class MODE
	{
		Main,		//メインの項目
		Summon,		//召喚：お友達の一覧（呼ぶ・帰還させる）
		Slot,		//召喚：枠が埋まっているとき、入れ替える枠を選ぶ
		Item,		//アイテムの一覧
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

	//コマンドの帯（画面右端に並べる）
	static constexpr int PANEL_WIDTH = 600;		//帯の横幅
	static constexpr int PANEL_TOP = 220;		//1行目の上端
	static constexpr int ROW_HEIGHT = 46;		//1行の高さ
	static constexpr int ROW_SPACE = 4;			//行の間隔
	static constexpr int TEXT_OFFSET_X = 30;	//帯の左端から文字までの距離
	static constexpr int ROW_ALPHA = 200;		//帯の透明度
	static constexpr int SELECT_MARK_WIDTH = 6;	//選択中の帯の左端の線の太さ

	//見出しの位置（1行目の上）
	static constexpr int HEADER_SPACE = 56;

	//下の説明の帯
	static constexpr int FOOTER_HEIGHT = 56;
	static constexpr int FOOTER_TEXT_X = 40;

	//後ろの画面を暗くする濃さ
	static constexpr int BACK_ALPHA = 90;

	//色
	static constexpr unsigned int COLOR_ROW_NORMAL = 0x3a4070;		//帯（通常）
	static constexpr unsigned int COLOR_ROW_SELECT = 0xb03050;		//帯（選択中）
	static constexpr unsigned int COLOR_TEXT_NORMAL = 0xffffff;		//文字（通常）
	static constexpr unsigned int COLOR_TEXT_SELECT = 0xffe060;		//文字（選択中）
	static constexpr unsigned int COLOR_TEXT_DISABLE = 0x808080;	//文字（選べない）
	static constexpr unsigned int COLOR_FOOTER = 0x101018;			//下の説明の帯

#pragma endregion

	//メインで選択中の項目
	SELECT select;

	//今の画面
	MODE mode;

	//お友達の一覧で選択中の行（お友達の数の次は「戻る」）
	int summonSelect;
	//入れ替える枠の一覧で選択中の行（枠の数の次は「戻る」）
	int slotSelect;
	//アイテムの一覧で選択中の行（アイテムの数の次は「戻る」）
	int itemSelect;

	//決定した結果の表示（空なら選択中の項目の説明を出す）
	std::string resultMessage;

	//お友達の管理
	FriendManager* friendManager;
	//プレイヤー（アイテムを使う）
	Player* player;

	//最初に出す画面
	OPEN_TYPE openType;

	//メインの項目の更新・描画
	void UpdateMain(void);
	void DrawMain(void) const;

	//召喚：お友達の一覧の更新・描画
	void UpdateSummon(void);
	void DrawSummon(void) const;

	//召喚：入れ替える枠の一覧の更新・描画
	void UpdateSlot(void);
	void DrawSlot(void) const;

	//アイテムの一覧の更新・描画
	void UpdateItem(void);
	void DrawItem(void) const;

	//お友達の数（
	int GetFriendCount(void) const;
	//空いている枠があるか
	bool HasEmptySlot(void) const;

	//お友達1体分の表示
	void MakeFriendText(int index, char* text, int size) const;
	//お友達の状態の表示
	const char* GetFriendState(int index, bool& isDisable_) const;

	//上下で選択を動かす
	void MoveSelect(int& selectIndex, int lineMax);

	//1行分の帯を描く
	void DrawRow(int row, const char* text, bool isSelect_, bool isDisable_, int font) const;
	//見出しを描く
	void DrawHeader(const char* text) const;
	//下の説明の帯を描く
	void DrawFooter(void) const;
	//選択中の項目の説明
	const char* GetHelpText(void) const;
};
