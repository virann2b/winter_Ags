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

#include "../../Manager/Camera/DisplayAuto/DisplayAutoCamera.h"

#include "../../Object/Stage/Stage.h"
#include "../../Object/Stage/SkyBox.h"

namespace
{
	//操作説明の1行（操作・キーボードとマウス・コントローラー）
	struct ControlLine { const char* action; const char* keyboard; const char* pad; };

	const ControlLine CONTROL_LINES[] =
	{
		{ "移動",				"W A S D",					"左スティック" },
		{ "カメラ",				"マウス",					"右スティック" },
		{ "攻撃",				"左クリック",				"X" },
		{ "強攻撃",				"F",						"Y" },
		{ "ジャンプ",			"Space",					"A" },
		{ "回避",				"R",						"B" },
		{ "ガード",				"Q",						"LB" },
		{ "ロックオン",			"E",						"右スティック押し込み" },
		{ "ロックオン切り替え",	"T",						"RB" },
		{ "スキル",				"LShift＋Q / E / R / F",	"RT＋Y / A / B / X" },
		{ "説得",				"LShift＋E",				"RT＋A" },
		{ "一閃（体勢崩し中）",	"左クリック",				"X" },
		{ "銃",					"右クリック → 左クリック",	"LT長押し　→　RT" },
		{ "ポーズ",				"Esc",						"Start" },
	};
}

TitleScene::TitleScene()
	:
	SceneBase(),
	select_(SELECT::Game),
	isControlOpen_(false)
{
}

void TitleScene::SubPostLoad(void)
{
	// 音声のシーン切り替え
	Snd::GetIns().ChangeScene("Title");
	Snd::GetIns().AddScene("All");

	//背景の空
	skyBox = new SkyBox();
	skyBox->Load();

	//背景のステージ
	AddActor(new Stage);

	AddActor(new UIManager);
}

void TitleScene::CreateCamera(void)
{
	//ステージの中心を見ながら、横にゆっくり回り続けるカメラ
	camera = new DisplayAutoCamera(
		Vector3(CAMERA_LOOK_X, CAMERA_LOOK_X, CAMERA_LOOK_X),
		Vector3::Zonly(-CAMERA_DISTANCE),
		Deg2Rad(CAMERA_ROT_DEG),
		Vector3(Deg2Rad(CAMERA_PITCH_DEG), 0.0f, 0.0f)
	);
}

void TitleScene::SubPostInit(void)
{
	UIManager* uiManager = ActorSerch<UIManager>(actors);
	if (uiManager == nullptr) { return; }

	//タイトル画像
	uiManager->AddUI(new Title(isControlOpen_));
	//BGM再生
	Snd::GetIns().Play("TitleBgm");
}

void TitleScene::SubPostUpdate(void)
{
	//空の雲を流す
	if (skyBox) { skyBox->Update(); }

	Input& input = Input::GetIns();

	//操作説明を表示中は、決定かEscで閉じるだけ
	if (isControlOpen_)
	{
		if (input.GetInfo(KEY_TYPE::Enter).down || input.GetInfo(KEY_TYPE::End).down)
		{
			isControlOpen_ = false;
			Snd::GetIns().Play("Comand_OptionCancel");
		}
		return;
	}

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
		select_ = (SELECT)(((int)select_ + (int)SELECT::Max - 1) % (int)SELECT::Max);
		Snd::GetIns().Play("Comand_Select");
	}
	//下
	if (input.GetInfo(KEY_TYPE::Down).down)
	{
		select_ = (SELECT)(((int)select_ + 1) % (int)SELECT::Max);
		Snd::GetIns().Play("Comand_Select");

	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	switch (select_)
	{
	case TitleScene::SELECT::Game:
	{
		if (!isControlOpen_)
		{
			//決定SE再生・BGM停止
			Snd::GetIns().Play("Comand_TitleDecision");
			Snd::GetIns().Stop("TitleBgm");
			SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Game);
		}
		break;
	}
	case TitleScene::SELECT::Option:
	{
		//操作説明を開く
		isControlOpen_ = true;
		Snd::GetIns().Play("Comand_OptionSelect");
		break;
	}
	case TitleScene::SELECT::End:
	{
		App::GetIns().GameEnd();
		break;
	}
	}
}

void TitleScene::SubPreDraw(void)
{
	//空は一番最初に描く
	if (skyBox) { skyBox->Draw(); }
}

void TitleScene::SubPreRelease(void)
{
	//スカイボックスの解放
	if (skyBox)
	{
		skyBox->Release();
		delete skyBox;
		skyBox = nullptr;
	}
}

void TitleScene::SubUiDraw(void)
{
	//操作説明
	if (isControlOpen_) { DrawControl(); }
}

void TitleScene::DrawControl(void) const
{
	//後ろのタイトル画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, CONTROL_BACK_ALPHA);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//見出し
	DrawStringToHandle(CONTROL_COL_X[0], CONTROL_TOP - CONTROL_LINE_SPACE * 2, "操作説明（決定でもどる）", COLOR_TEXT, font);
	DrawStringToHandle(CONTROL_COL_X[1], CONTROL_TOP - CONTROL_LINE_SPACE, "キーボード・マウス", COLOR_HEAD, font);
	DrawStringToHandle(CONTROL_COL_X[2], CONTROL_TOP - CONTROL_LINE_SPACE, "コントローラー", COLOR_HEAD, font);

	//1行ずつ
	int row = 0;
	for (const ControlLine& line : CONTROL_LINES)
	{
		const int y = CONTROL_TOP + CONTROL_LINE_SPACE * row;
		DrawStringToHandle(CONTROL_COL_X[0], y, line.action, COLOR_TEXT, font);
		DrawStringToHandle(CONTROL_COL_X[1], y, line.keyboard, COLOR_TEXT, font);
		DrawStringToHandle(CONTROL_COL_X[2], y, line.pad, COLOR_TEXT, font);
		++row;
	}
}
