#include "TitleScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../ActorUseDefine.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Object/UI/UIManager.h"
#include "../../Object/UI/Title/Title.h"

#include "../SceneManager.h"

TitleScene::TitleScene() : SceneBase()
{
}

void TitleScene::SubPostLoad(void)
{
	// 音声のシーン切り替え
	Snd::GetIns().ChangeScene("Title");

	AddActor(new UIManager);
}

void TitleScene::SubPostInit(void)
{
	UIManager* uiManager = ActorSerch<UIManager>(actors);
	if (uiManager == nullptr) { return; }

	//タイトル画像
	uiManager->AddUI(new Title);
}

void TitleScene::SubPostUpdate(void)
{
	Input& input = Input::GetIns();

	// ゲーム終了処理
	if (input.GetInfo(KEY_TYPE::End).down)
	{
		App::GetIns().GameEnd();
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
	case TitleScene::SELECT::Game:
	{
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Game);
		break;
	}
	case TitleScene::SELECT::Option:
	{
		break;
	}
	case TitleScene::SELECT::End:
	{
		App::GetIns().GameEnd();
		break;
	}
	}
}

void TitleScene::SubUiDraw(void)
{
}
