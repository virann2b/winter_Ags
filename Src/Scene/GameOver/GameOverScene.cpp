#include "GameOverScene.h"

#include <cstring>

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"

GameOverScene::GameOverScene() : SceneBase()
{
}

void GameOverScene::SubPostLoad(void)
{
	// 音声のシーン切り替え
	Snd::GetIns().ChangeScene("GameOver");

	select = SELECT::Retry;
	frameCounter = 0;
	isChanging_ = false;
}

void GameOverScene::SubPostUpdate(void)
{
	++frameCounter;

	//シーンを移る途中・入力を受け付けない間は何もしない
	if (isChanging_ || frameCounter < INPUT_WAIT_FRAME) { return; }

	Input& input = Input::GetIns();

	//上下でコマンドを選ぶ
	if (input.GetInfo(KEY_TYPE::Up).down)
	{
		Snd::GetIns().Play("Comand_Select");
		select = (SELECT)(((int)select + (int)SELECT::Max - 1) % (int)SELECT::Max);
	}
	if (input.GetInfo(KEY_TYPE::Down).down)
	{
		Snd::GetIns().Play("Comand_Select");
		select = (SELECT)(((int)select + 1) % (int)SELECT::Max);
	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	Snd::GetIns().Play("Comand_Decision");
	isChanging_ = true;

	switch (select)
	{
	case SELECT::Retry:
		//もう一度ゲームを始める
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Game);
		break;

	case SELECT::Title:
		//タイトルに戻る
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
		break;

	default:
		isChanging_ = false;
		break;
	}
}

void GameOverScene::SubUiDraw(void)
{
	//見出し
	DrawStringCenter(HEAD_Y, "任務失敗", COLOR_HEAD, Font::GetIns().GetFont(FontKinds::Comand72));

	//コマンド
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);
	DrawStringCenter(ITEM_TOP, "リトライ",
		select == SELECT::Retry ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringCenter(ITEM_TOP + ITEM_SPACE, "タイトルに戻る",
		select == SELECT::Title ? COLOR_SELECT : COLOR_NORMAL, font);
}

void GameOverScene::DrawStringCenter(int y, const char* str, unsigned int color, int font)
{
	const int width = GetDrawStringWidthToHandle(str, (int)strlen(str), font);
	DrawStringToHandle(App::SCREEN_SIZE_X / 2 - width / 2, y, str, color, font);
}
