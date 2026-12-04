#include "PauseScene.h"

#include <cstdio>

#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Input/InputManager.h"

#include "../../Application/Application.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Object/Friend/FriendManager.h"

#include "../SceneManager.h"

namespace
{
	//操作説明の1行（操作・キーボードとマウス・コントローラー）
	struct ControlLine { const char* action; const char* keyboard; const char* pad; };

	const ControlLine CONTROL_LINES[] =
	{
		{ "移動",				"W A S D",					"左スティック・十字キー" },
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



PauseScene::PauseScene(FriendManager* friendManager)
	:
	select(SELECT::Return),
	mode(MODE::Main),
	slotSelect(0),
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

	switch (mode)
	{
	case MODE::Slot:	UpdateSlot();	break;
	case MODE::Friend:	UpdateFriend();	break;
	case MODE::Control:	UpdateControl();	break;
	default:			UpdateMain();	break;
	}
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
		//お友達の管理がなければ入らない
		if (friendManager == nullptr) { break; }

		//お友達の枠の一覧へ
		mode = MODE::Slot;
		slotSelect = 0;
		break;
	}
	case PauseScene::SELECT::Control:
	{
		//操作説明へ
		mode = MODE::Control;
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

void PauseScene::UpdateSlot(void)
{
	Input& input = Input::GetIns();

	//行の数（枠の数＋「戻る」）
	constexpr  int lineMax = FriendManager::GetSlotMax() + 1;

	//上下で選ぶ
	if (input.GetInfo(KEY_TYPE::Up).down) { slotSelect = (slotSelect + lineMax - 1) % lineMax; }
	if (input.GetInfo(KEY_TYPE::Down).down) { slotSelect = (slotSelect + 1) % lineMax; }

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」ならメインの項目へ
	if (slotSelect >= FriendManager::GetSlotMax())
	{
		mode = MODE::Main;
		return;
	}

	//選んだ枠に呼ぶお友達の一覧へ
	mode = MODE::Friend;
	friendSelect = 0;
}

void PauseScene::UpdateFriend(void)
{
	//お友達の管理がなければメインの項目へ
	if (friendManager == nullptr) { mode = MODE::Main; return; }

	Input& input = Input::GetIns();

	const std::vector<FriendLine> lines = MakeFriendLines();
	const int lineMax = (int)lines.size();

	//上下で選ぶ
	if (input.GetInfo(KEY_TYPE::Up).down) { friendSelect = (friendSelect + lineMax - 1) % lineMax; }
	if (input.GetInfo(KEY_TYPE::Down).down) { friendSelect = (friendSelect + 1) % lineMax; }

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	const FriendLine& line = lines[friendSelect];
	switch (line.type)
	{
	case FRIEND_LINE::Friend:
	{
		//選んだ枠に召喚して、そのままゲームに戻る
		//（いなくなった・ほかの枠で召喚中のお友達はFriendManager側で弾く）
		if (friendManager->SummonToSlot(slotSelect, line.index)) { SceneManager::GetIns().PopScene(); }
		break;
	}
	case FRIEND_LINE::Clear:
	{
		//枠を空けて枠の一覧へ
		friendManager->ClearSlot(slotSelect);
		mode = MODE::Slot;
		break;
	}
	default:
	{
		//枠の一覧へ
		mode = MODE::Slot;
		break;
	}
	}
}

std::vector<PauseScene::FriendLine> PauseScene::MakeFriendLines(void) const
{
	std::vector<FriendLine> lines;

	//捕まえたお友達
	const int friendCount = friendManager ? (int)friendManager->GetFriends().size() : 0;
	for (int i = 0; i < friendCount; ++i) { lines.push_back({ FRIEND_LINE::Friend, i }); }

	//枠にお友達がいるときだけ「この枠を空ける」
	if (friendManager && friendManager->GetSlotFriend(slotSelect) >= 0) { lines.push_back({ FRIEND_LINE::Clear, -1 }); }

	//戻る
	lines.push_back({ FRIEND_LINE::Back, -1 });

	return lines;
}

void PauseScene::MakeFriendText(int index, char* text, int size) const
{
	//お友達の管理がなければ空の文字列
	if (friendManager == nullptr) { text[0] = '\0'; return; }

	const FriendManager::FriendData& data = friendManager->GetFriends()[index];
	const int maxHp = friendManager->GetFriendMaxHp();
	const int hp = (data.hp < 0) ? maxHp : data.hp;

	snprintf(text, size, "%s  HP %d / %d", FriendManager::GetDisplayName(data.name), hp, maxHp);
}

void PauseScene::SubUiDraw(void)
{
	//後ろのゲーム画面を暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	switch (mode)
	{
	case MODE::Slot:	DrawSlot();		break;
	case MODE::Friend:	DrawFriend();	break;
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
	DrawStringToHandle(x, y + ITEM_SPACE, "お友達", select == SELECT::Friend ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE * 2, "操作説明", select == SELECT::Control ? COLOR_SELECT : COLOR_NORMAL, font);
	DrawStringToHandle(x, y + ITEM_SPACE * 3, "タイトルへ", select == SELECT::Title ? COLOR_SELECT : COLOR_NORMAL, font);
}

void PauseScene::DrawSlot(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//見出し
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP - FRIEND_LINE_SPACE * 2, "お友達の枠を選ぶ", COLOR_NORMAL, font);

	//枠（いるお友達の名前・HP、いなければ空き）
	for (int slot = 0; slot < FriendManager::GetSlotMax(); ++slot)
	{
		char text[128];
		const int index = friendManager ? friendManager->GetSlotFriend(slot) : -1;
		if (index >= 0)
		{
			char friendText[96];
			MakeFriendText(index, friendText, sizeof(friendText));
			snprintf(text, sizeof(text), "枠%d：%s", slot + 1, friendText);
		}
		else
		{
			snprintf(text, sizeof(text), "枠%d：空き", slot + 1);
		}

		DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP + FRIEND_LINE_SPACE * slot, text,
			slot == slotSelect ? COLOR_SELECT : COLOR_NORMAL, font);
	}

	//戻る
	constexpr int backLine = FriendManager::GetSlotMax();
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP + FRIEND_LINE_SPACE * backLine, "戻る",
		slotSelect == backLine ? COLOR_SELECT : COLOR_NORMAL, font);
}

void PauseScene::DrawFriend(void) const
{
	//お友達の管理がなければ描かない
	if (friendManager == nullptr) { return; }

	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//見出し
	char title[64];
	snprintf(title, sizeof(title), "枠%d に呼ぶお友達", slotSelect + 1);
	DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP - FRIEND_LINE_SPACE * 2, title, COLOR_NORMAL, font);

	const int friendCount = friendManager ? (int)friendManager->GetFriends().size() : 0;

	//まだ捕まえていないときは1行目に表示して、その下から行を並べる
	int row = 0;
	if (friendCount == 0)
	{
		DrawStringToHandle(FRIEND_LEFT, FRIEND_TOP, "お友達がいません", COLOR_NORMAL, font);
		row = 1;
	}

	const std::vector<FriendLine> lines = MakeFriendLines();
	for (int i = 0; i < (int)lines.size(); ++i, ++row)
	{
		const FriendLine& line = lines[i];
		const int y = FRIEND_TOP + FRIEND_LINE_SPACE * row;
		const bool isSelect_ = (i == friendSelect);

		if (line.type == FRIEND_LINE::Clear)
		{
			DrawStringToHandle(FRIEND_LEFT, y, "この枠を空ける", isSelect_ ? COLOR_SELECT : COLOR_NORMAL, font);
			continue;
		}
		if (line.type == FRIEND_LINE::Back)
		{
			DrawStringToHandle(FRIEND_LEFT, y, "戻る", isSelect_ ? COLOR_SELECT : COLOR_NORMAL, font);
			continue;
		}

		//お友達（名前・HP・状態）
		const FriendManager::FriendData& data = friendManager->GetFriends()[line.index];

		char friendText[96];
		MakeFriendText(line.index, friendText, sizeof(friendText));

		//状態（呼べないお友達は灰色）
		char state[32] = "";
		bool isDisable_ = false;
		if (data.isLost_) { snprintf(state, sizeof(state), "いなくなった"); isDisable_ = true; }
		else if (data.body == slotSelect) { snprintf(state, sizeof(state), "この枠にいる"); }
		else if (data.body >= 0) { snprintf(state, sizeof(state), "枠%dで召喚中", data.body + 1); isDisable_ = true; }

		char text[160];
		snprintf(text, sizeof(text), "%s  %s", friendText, state);

		unsigned int color = isDisable_ ? COLOR_LOST : COLOR_NORMAL;
		if (isSelect_) { color = COLOR_SELECT; }

		DrawStringToHandle(FRIEND_LEFT, y, text, color, font);
	}
}

void PauseScene::UpdateControl(void)
{
	//決定でメインの項目へ戻る
	if (Input::GetIns().GetInfo(KEY_TYPE::Enter).down) { mode = MODE::Main; }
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
	//止めていたものを再開
	Snd::GetIns().PausePlay();
	Eff::GetIns().Resume();
	Input::GetIns().SetMouseFixed(true);
}
