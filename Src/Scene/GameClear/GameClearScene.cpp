#include "GameClearScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"

GameClearScene::GameClearScene() : SceneBase()
{
}

void GameClearScene::SubPostLoad(void)
{
	// 音声のシーン切り替え
	Snd::GetIns().ChangeScene("GameClear");
}

void GameClearScene::SubPostUpdate(void)
{
	if (
		Input::GetIns().GetInfo(KEY_TYPE::End).down ||
		Input::GetIns().GetInfo(KEY_TYPE::Enter).down
		) {
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
	}
}

void GameClearScene::SubUiDraw(void)
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand72);

	//見出し
	DrawStringToHandle(App::SCREEN_SIZE_X_HALF/2, App::SCREEN_SIZE_Y_HALF, "ー　ゲームクリア　ー", COLOR_TEXT, font);

	DrawStringToHandle(0, 0, "ゲームクリアってやつ", 0xffffff, Font::GetIns().GetFont(FontKinds::Gokusyou32));
}