#pragma once

#include"../SceneBase.h"

class GameClearScene : public SceneBase
{
public:
	GameClearScene();
	~GameClearScene()override = default;

private:

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// UI描画
	void SubUiDraw(void)override;

#pragma endregion

	//色
	static constexpr unsigned int COLOR_HEAD = 0xffff00;	//見出し
	static constexpr unsigned int COLOR_TEXT = 0xffffff;	//本文
	static constexpr unsigned int COLOR_PROMPT = 0xcccccc;	//「ボタンを押すとタイトルに戻る」

	//文字の位置（上端）
	static constexpr int HEAD_Y = 240;		//「GameClear」
	static constexpr int TEXT_Y = 360;		//「Thank you for Playing!!」
	static constexpr int PROMPT_Y = 560;	//「ボタンを押すとタイトルに戻る」

	//「ボタンを押すとタイトルに戻る」の点滅
	static constexpr int BLINK_FRAME = 40;			//点灯・消灯それぞれのフレーム数
	//入力を受け付けない時間（前のシーンの押しっぱなしで飛ばさないように）
	static constexpr int INPUT_WAIT_FRAME = 60;

	//シーンに入ってからの経過フレーム
	int frameCounter = 0;
	//一度ボタンが全部離されたか
	bool isInputReleased_ = false;
	//タイトルへ移り始めたか
	bool isChanging_ = false;

	//文字列を画面の横中央に描画する
	static void DrawStringCenter(int y, const char* str, unsigned int color, int font);

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }
};
