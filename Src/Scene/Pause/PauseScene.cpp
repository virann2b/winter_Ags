#include "PauseScene.h"

#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Input/InputManager.h"

#include "../../Application/Application.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"



PauseScene::PauseScene()
{
}

void PauseScene::SubPostInit(void)
{
	//再生中のサウンドをすべて止める
	Snd::GetIns().AllStop();

	//エフェクト停止
	Eff::GetIns().Pause();
	
	//マウスの固定解除
	Input::GetIns().SetMouseFixed(false);
}

void PauseScene::SubPostUpdate(void)
{
	Input& input = Input::GetIns();

	//Escを押すとそのまま閉じる
	if (input.GetInfo(KEY_TYPE::End).down)
	{
		SceneManager::GetIns().PopScene();
		return;
	}

	// コマンド選択
	//上
	if (input.GetInfo(KEY_TYPE::Up).down)
	{
		select = (SELECT)(((int)select + (int)SELECT::Max - 1) % (int)SELECT::Max);
	}
	//下
	if (input.GetInfo(KEY_TYPE::Down).down)
	{
		select = (SELECT)(((int)select + 1) % (int)SELECT::Max);
	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }


	switch (select)
	{
	case PauseScene::SELECT::Return:
	{
		//そのままゲームに戻る
		SceneManager::GetIns().PopScene();
		break;
	}
	case PauseScene::SELECT::Title:
	{
		//タイトルに戻る
		SceneManager::GetIns().JumpScene(SCENE_ID::Title);
		break;
	}
	}
	
}

void PauseScene::SubUiDraw(void)
{
	//後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//項目（選択中は黄色）
	//画像を作ったら DrawRotaGraph に差し替える
	const int font = Font::GetIns().GetFont(FontKinds::Gokusyou32);
	DrawStringToHandle(Application::SCREEN_SIZE_X_HALF - 100, Application::SCREEN_SIZE_Y_HALF, "ゲームもどる", select == SELECT::Return ? 0xffff00 : 0xffffff, font);
	DrawStringToHandle(Application::SCREEN_SIZE_X_HALF - 100, Application::SCREEN_SIZE_Y_HALF + 100, "タイトルへ", select == SELECT::Title ? 0xffff00 : 0xffffff, font);
}

void PauseScene::SubPreRelease(void)
{
	//止めていたものを再開
	Snd::GetIns().PausePlay();
	Eff::GetIns().Resume();
	Input::GetIns().SetMouseFixed(true);
}
