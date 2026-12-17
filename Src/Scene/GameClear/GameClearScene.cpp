#include "GameClearScene.h"

#include <cstring>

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

	frameCounter = 0;
	isInputReleased_ = false;
	isChanging_ = false;
}

void GameClearScene::SubPostUpdate(void)
{
	++frameCounter;

	if (isChanging_) { return; }

	//少しの間は入力を受け付けない
	if (frameCounter < INPUT_WAIT_FRAME) { return; }

	//何か押されているか（キーボード・パッド・マウス）
	const bool isAnyInput_ = CheckHitKeyAll(DX_CHECKINPUT_ALL) != 0;

	//いったん全部離されるのを待つ（押しっぱなしで飛ばさないように）
	if (!isAnyInput_) { isInputReleased_ = true; return; }
	if (!isInputReleased_) { return; }

	//ボタンが押されたらタイトルへ
	isChanging_ = true;
	SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
}

void GameClearScene::SubUiDraw(void)
{
	//見出し
	DrawStringCenter(HEAD_Y, "GameClear", COLOR_HEAD, Font::GetIns().GetFont(FontKinds::Comand72));

	//本文
	DrawStringCenter(TEXT_Y, "Thank you for Playing!!", COLOR_TEXT, Font::GetIns().GetFont(FontKinds::Comand48));

	//入力を受け付けたら「ボタンを押すとタイトルに戻る」を点滅
	const bool isBlinkOn_ = (frameCounter / BLINK_FRAME) % 2 == 0;
	if (frameCounter >= INPUT_WAIT_FRAME && isBlinkOn_)
	{
		DrawStringCenter(PROMPT_Y, "ボタンを押すとタイトルに戻る", COLOR_PROMPT, Font::GetIns().GetFont(FontKinds::Comand24));
	}
}

void GameClearScene::DrawStringCenter(int y, const char* str, unsigned int color, int font)
{
	const int width = GetDrawStringWidthToHandle(str, (int)strlen(str), font);
	DrawStringToHandle(App::SCREEN_SIZE_X / 2 - width / 2, y, str, color, font);
}
