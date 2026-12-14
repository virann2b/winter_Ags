#include "PauseScene.h"

#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Input/InputManager.h"

#include "../../Application/Application.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"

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
		{ "コマンド",			"Tab",						"View" },
		{ "アイテム",			"Tab → アイテム",			"十字キー上" },
		{ "お友達召喚",			"Tab → 召喚",				"十字キー下" },
		{ "ポーズ",				"Esc",						"Start" },
	};
}



PauseScene::PauseScene(void)
	:
	select(SELECT::Return),
	mode(MODE::Main),
	isToTitle_(false)
{
}

void PauseScene::SubPostInit(void)
{
	//再生中のサウンドをすべて止める
	Snd::GetIns().Pause();

	//エフェクト停止
	Eff::GetIns().Pause();
	
	//マウスの固定解除
	Input::GetIns().SetMouseFixed(false);
}

void PauseScene::SubPostUpdate(void)
{
	//タイトルに戻る途中は何も受け付けない
	if (isToTitle_) { return; }

	//Escを押すとそのまま閉じる（操作説明を表示中は、操作説明を閉じるだけ）
	if (mode == MODE::Main && Input::GetIns().GetInfo(KEY_TYPE::End).down)
	{
		SceneManager::GetIns().PopScene();
		return;
	}

	switch (mode)
	{
	case MODE::Control:	UpdateControl();	break;
	default:			UpdateMain();		break;
	}
}

void PauseScene::UpdateMain(void)
{
	Input& input = Input::GetIns();

	// コマンド選択
	//上
	if (input.GetInfo(KEY_TYPE::Up).down)
	{
		Snd::GetIns().Play("Comand_Select");
		select = (SELECT)(((int)select + (int)SELECT::Max - 1) % (int)SELECT::Max);
	}
	//下
	if (input.GetInfo(KEY_TYPE::Down).down)
	{
		Snd::GetIns().Play("Comand_Select");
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
		Snd::GetIns().PausePlay();
		break;
	}
	case PauseScene::SELECT::Control:
	{
		//操作説明を開く
		mode = MODE::Control;
		Snd::GetIns().Play("Comand_OptionSelect");
		break;
	}
	case PauseScene::SELECT::Title:
	{
		//ゲームを破棄してタイトルへ（ポーズ・ゲームのシーンをまとめて消す）
		isToTitle_ = true;
		Snd::GetIns().Play("GameCommand_Decision");
		SceneManager::GetIns().JumpSceneFade(SCENE_ID::Title);
		break;
	}
	case PauseScene::SELECT::End:
	{
		//ゲーム終了
		App::GetIns().GameEnd();
		break;
	}
	default:
		break;
	}
}

void PauseScene::SubUiDraw(void)
{
	//後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	switch (mode)
	{
	case MODE::Control:	DrawControl();	break;
	default:			DrawMain();		break;
	}
}

void PauseScene::DrawMain(void) const
{
	//項目
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);
	const int x = Application::SCREEN_SIZE_X_HALF - 100;
	const int y = Application::SCREEN_SIZE_Y_HALF - ITEM_SPACE;

	DrawStringToHandle(x, y, "ゲームにもどる", select == SELECT::Return ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE, "操作説明", select == SELECT::Control ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE * 2, "タイトルにもどる", select == SELECT::Title ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE * 3, "ゲーム終了", select == SELECT::End ? COLOR_SELECT : COLOR_NORMAL, font);
}

void PauseScene::UpdateControl(void)
{
	Input& input = Input::GetIns();

	//決定かEscでメインの項目へ戻る
	if (input.GetInfo(KEY_TYPE::Enter).down || input.GetInfo(KEY_TYPE::End).down)
	{
		mode = MODE::Main;
		Snd::GetIns().Play("Comand_OptionCancel");
	}
}

void PauseScene::DrawControl(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//見出し
	DrawStringToHandle(CONTROL_COL_X[0], CONTROL_TOP - CONTROL_LINE_SPACE * 2, "操作説明（決定でもどる）", COLOR_NORMAL, font);
	DrawStringToHandle(CONTROL_COL_X[1], CONTROL_TOP - CONTROL_LINE_SPACE, "キーボード・マウス", COLOR_SELECT, font);
	DrawStringToHandle(CONTROL_COL_X[2], CONTROL_TOP - CONTROL_LINE_SPACE, "コントローラー", COLOR_SELECT, font);

	//1行ずつ
	int row = 0;
	for (const ControlLine& line : CONTROL_LINES)
	{
		const int y = CONTROL_TOP + CONTROL_LINE_SPACE * row;
		DrawStringToHandle(CONTROL_COL_X[0], y, line.action, COLOR_NORMAL, font);
		DrawStringToHandle(CONTROL_COL_X[1], y, line.keyboard, COLOR_NORMAL, font);
		DrawStringToHandle(CONTROL_COL_X[2], y, line.pad, COLOR_NORMAL, font);
		++row;
	}
}

void PauseScene::SubPreRelease(void)
{
	Eff::GetIns().Resume();

	//タイトルに戻るときは、ゲームの音を再開せず全部止める（マウスも固定しない）
	if (isToTitle_)
	{
		Snd::GetIns().AllStop();
		return;
	}

	//止めていたものを再開
	Snd::GetIns().PausePlay();
	Input::GetIns().SetMouseFixed(true);
}
