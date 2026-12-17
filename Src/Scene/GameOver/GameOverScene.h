#pragma once

#include"../SceneBase.h"

class GameOverScene : public SceneBase
{
public:
	GameOverScene();
	~GameOverScene()override = default;

private:

	//コマンド
	enum class SELECT
	{
		Retry,		//リトライ
		Title,		//タイトルに戻る

		Max
	};

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// UI描画
	void SubUiDraw(void)override;

#pragma endregion

#pragma region 定数

	//色
	static constexpr unsigned int COLOR_HEAD = 0xff4040;	//「任務失敗」
	static constexpr unsigned int COLOR_SELECT = 0xffff00;	//選択中
	static constexpr unsigned int COLOR_NORMAL = 0xffffff;	//通常

	//文字の位置（上端）
	static constexpr int HEAD_Y = 220;			//「任務失敗」
	static constexpr int ITEM_TOP = 420;		//1つ目のコマンド
	static constexpr int ITEM_SPACE = 80;		//コマンドの間隔

	//入力を受け付けない時間（前のシーンの押しっぱなしで決定しないように）
	static constexpr int INPUT_WAIT_FRAME = 30;

#pragma endregion

	//選択中のコマンド
	SELECT select = SELECT::Retry;

	//シーンに入ってからの経過フレーム
	int frameCounter = 0;

	//シーンを移り始めたか（フェード中に操作させない）
	bool isChanging_ = false;

	//文字列を画面の横中央に描画する
	static void DrawStringCenter(int y, const char* str, unsigned int color, int font);

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }
};
