#include "PauseScene.h"

#include <cstdio>

#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Input/InputManager.h"

#include "../../Application/Application.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Object/Friend/FriendManager.h"

#include "../SceneManager.h"



PauseScene::PauseScene(FriendManager* friendManager)
	:
	select(SELECT::Return),
	mode(MODE::Main),
	friendSelect(0),
	friendManager(friendManager)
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
	//Escを押すとそのまま閉じる
	if (Input::GetIns().GetInfo(KEY_TYPE::End).down)
	{
		SceneManager::GetIns().PopScene();
		return;
	}

	if (mode == MODE::Friend) { UpdateFriend(); }
	else { UpdateMain(); }
}

void PauseScene::UpdateMain(void)
{
	Input& input = Input::GetIns();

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
	case PauseScene::SELECT::Friend:
	{
		//お友達の一覧へ
		mode = MODE::Friend;
		friendSelect = 0;
		break;
	}
	case PauseScene::SELECT::Title:
	{
		//タイトルに戻る
		SceneManager::GetIns().JumpScene(SCENE_ID::Title);
		break;
	}
	default:
		break;
	}
}

void PauseScene::UpdateFriend(void)
{
	Input& input = Input::GetIns();

	//行の数
	const int friendCount = friendManager ? (int)friendManager->GetFriends().size() : 0;
	const int lineMax = friendCount + 1;

	//上下で選ぶ
	if (input.GetInfo(KEY_TYPE::Up).down) { friendSelect = (friendSelect + lineMax - 1) % lineMax; }
	if (input.GetInfo(KEY_TYPE::Down).down) { friendSelect = (friendSelect + 1) % lineMax; }

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」ならメインの項目へ
	if (friendSelect >= friendCount)
	{
		mode = MODE::Main;
		return;
	}

	//召喚中なら戻す、そうでなければ召喚する
	if (friendManager->IsSummoned(friendSelect)) { friendManager->Dismiss(friendSelect); }
	else { friendManager->Summon(friendSelect); }
}

void PauseScene::SubUiDraw(void)
{
	//後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if (mode == MODE::Friend) { DrawFriend(); }
	else { DrawMain(); }
}

void PauseScene::DrawMain(void) const
{
	//項目
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);
	const int x = Application::SCREEN_SIZE_X_HALF - 100;
	const int y = Application::SCREEN_SIZE_Y_HALF - ITEM_SPACE;

	DrawStringToHandle(x, y, "ゲームにもどる", select == SELECT::Return ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE, "お友達", select == SELECT::Friend ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE * 2, "タイトルへ", select == SELECT::Title ? COLOR_SELECT : COLOR_NORMAL, font);
}

void PauseScene::DrawFriend(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//見出し
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP - FRIEND_LINE_SPACE * 2, "お友達（決定：召喚する／戻す）", COLOR_NORMAL, font);

	const int friendCount = friendManager ? (int)friendManager->GetFriends().size() : 0;

	//まだ捕まえていない
	if (friendCount == 0)
	{
		DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP, "お友達がいません", COLOR_NORMAL, font);
	}

	//お友達の一覧（名前・HP・状態）
	for (int i = 0; i < friendCount; ++i)
	{
		const FriendManager::FriendData& data = friendManager->GetFriends()[i];
		const int maxHp = friendManager->GetFriendMaxHp();
		const int hp = (data.hp < 0) ? maxHp : data.hp;

		//状態
		const char* state = "";
		if (data.isLost_) { state = "いなくなった"; }
		else if (data.body >= 0) { state = "召喚中"; }

		char line[128];
		snprintf(line, sizeof(line), "%s  HP %d / %d  %s", data.name.c_str(), hp, maxHp, state);

		//色（選択中は黄色・いなくなったお友達は灰色）
		unsigned int color = data.isLost_ ? COLOR_LOST : COLOR_NORMAL;
		if (i == friendSelect) { color = COLOR_SELECT; }

		DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP + FRIEND_LINE_SPACE * i, line, color, font);
	}

	//戻る
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP + FRIEND_LINE_SPACE * friendCount, "戻る",
		friendSelect == friendCount ? COLOR_SELECT : COLOR_NORMAL, font);

	//同時に出せる数
	char note[64];
	snprintf(note, sizeof(note), "同時に出せるのは %d 体まで", FriendManager::GetSummonMax());
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP + FRIEND_LINE_SPACE * (friendCount + 2), note, COLOR_NORMAL, font);
}

void PauseScene::SubPreRelease(void)
{
	//止めていたものを再開
	Snd::GetIns().PausePlay();
	Eff::GetIns().Resume();
	Input::GetIns().SetMouseFixed(true);
}
