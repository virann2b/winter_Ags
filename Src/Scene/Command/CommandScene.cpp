#include "CommandScene.h"

#include <cstdio>
#include <cstring>

#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Input/InputManager.h"

#include "../../Application/Application.h"
#include "../../Manager/Font/FontManager.h"
#include "../../Manager/Image/ImageManager.h"

#include "../../Object/Friend/FriendManager.h"
#include "../../Object/Player/Player.h"

#include "../SceneManager.h"

namespace
{
	//アイテムの数
	constexpr int ITEM_MAX = (int)Player::ITEM_TYPE::Max;
}

CommandScene::CommandScene(FriendManager* friendManager, Player* player, OPEN_TYPE openType)
	:
	select(SELECT::Summon),
	mode(MODE::Main),
	summonSelect(0),
	slotSelect(0),
	itemSelect(0),
	resultMessage(),
	friendManager(friendManager),
	player(player),
	openType(openType)
{
}

void CommandScene::SubPostInit(void)
{
	//エフェクト停止
	Eff::GetIns().Pause();

	//マウスの固定解除
	Input::GetIns().SetMouseFixed(false);

	//十字キーで開いたときは、その一覧から始める（戻るとメインの項目へ）
	if (openType == OPEN_TYPE::Summon && friendManager != nullptr)
	{
		select = SELECT::Summon;
		mode = MODE::Summon;
		summonSelect = 0;
	}
	else if (openType == OPEN_TYPE::Item && player != nullptr)
	{
		select = SELECT::Item;
		mode = MODE::Item;
		itemSelect = 0;
	}
}

void CommandScene::SubPostUpdate(void)
{
	//Tabでいつでも戦闘再開
	if (Input::GetIns().GetInfo(KEY_TYPE::GameCommand).down)
	{
		Snd::GetIns().Play("GameCommand_Close");
		SceneManager::GetIns().PopScene();
		return;
	}

	switch (mode)
	{
	case MODE::Summon:	UpdateSummon();	break;
	case MODE::Slot:	UpdateSlot();	break;
	case MODE::Item:	UpdateItem();	break;
	default:			UpdateMain();	break;
	}
}

void CommandScene::MoveSelect(int& selectIndex, int lineMax)
{
	if (lineMax <= 0) { return; }

	Input& input = Input::GetIns();

	const int prev = selectIndex;
	//上入力
	if (input.GetInfo(KEY_TYPE::Up).down)
	{ 
		Snd::GetIns().Play("Comand_Select");
		selectIndex = (selectIndex + lineMax - 1) % lineMax;
	}
	//下入力
	if (input.GetInfo(KEY_TYPE::Down).down) 
	{ 
		Snd::GetIns().Play("Comand_Select");

		selectIndex = (selectIndex + 1) % lineMax; 
	}

	//選択が動いたら結果の表示を消す
	if (prev != selectIndex) { resultMessage.clear(); }
}

#pragma region メイン

void CommandScene::UpdateMain(void)
{
	Input& input = Input::GetIns();

	//上下で選ぶ
	int index = (int)select;
	MoveSelect(index, (int)SELECT::Max);
	select = (SELECT)index;

	//戻る：戦闘再開
	if (input.GetInfo(KEY_TYPE::Cancel).down)
	{
		Snd::GetIns().Play("GameCommand_Close");
		SceneManager::GetIns().PopScene();
		return;
	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」なら戦闘再開（Esc/Aと同じ）
	if (select == SELECT::Back)
	{
		Snd::GetIns().Play("GameCommand_Close");
		SceneManager::GetIns().PopScene();
		return;
	}

	//決定SE
	Snd::GetIns().Play("GameCommand_Decision");

	resultMessage.clear();

	switch (select)
	{
	case SELECT::Summon:
	{
		//お友達の管理がなければ入らない
		if (friendManager == nullptr) { resultMessage = "召喚できません"; break; }

		//お友達の一覧へ
		mode = MODE::Summon;
		summonSelect = 0;
		break;
	}
	case SELECT::Item:
	{
		//プレイヤーがいなければ入らない
		if (player == nullptr) { resultMessage = "アイテムを使えません"; break; }

		//アイテムの一覧へ
		mode = MODE::Item;
		itemSelect = 0;
		break;
	}
	default:
		break;
	}
}

void CommandScene::DrawMain(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	DrawHeader("コマンド");
	DrawRow(0, "召喚", select == SELECT::Summon, friendManager == nullptr, font);
	DrawRow(1, "アイテム", select == SELECT::Item, player == nullptr, font);
	DrawRow(2, "戻る", select == SELECT::Back, false, font);
}

#pragma endregion

#pragma region 召喚

void CommandScene::UpdateSummon(void)
{
	Input& input = Input::GetIns();

	//行の数（お友達の数＋「戻る」）
	const int friendCount = GetFriendCount();
	MoveSelect(summonSelect, friendCount + 1);

	//戻る：メインの項目へ
	if (input.GetInfo(KEY_TYPE::Cancel).down)
	{ 
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");
		mode = MODE::Main; 
		resultMessage.clear(); 

		return; 
	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」ならメインの項目へ
	if (summonSelect >= friendCount)
	{
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");
		mode = MODE::Main;
		resultMessage.clear();
		return;
	}

	//決定SE
	Snd::GetIns().Play("GameCommand_Decision");

	const FriendManager::FriendData& data = friendManager->GetFriends()[summonSelect];

	//いなくなったお友達は呼べない
	if (data.isLost_)
	{
		resultMessage = "いなくなったお友達は呼べません";
		return;
	}

	//召喚中なら帰還させる
	if (data.body >= 0)
	{
		friendManager->ClearSlot(data.body);
		resultMessage = "お友達を帰還させました";
		return;
	}

	//空いている枠があればそこに呼んで、そのまま戦闘再開
	if (HasEmptySlot())
	{
		if (friendManager->Summon(summonSelect))
		{ 
			Snd::GetIns().Play("GameCommand_Close");
			SceneManager::GetIns().PopScene();

		}
		else { resultMessage = "このお友達は呼べません"; }
		return;
	}

	//枠が埋まっていれば、入れ替える枠を選ぶ
	mode = MODE::Slot;
	slotSelect = 0;
	resultMessage.clear();
}

void CommandScene::DrawSummon(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand24);

	DrawHeader("召喚");

	const int friendCount = GetFriendCount();
	for (int i = 0; i < friendCount; ++i)
	{
		char friendText[96];
		MakeFriendText(i, friendText, sizeof(friendText));

		bool isDisable_ = false;
		const char* state = GetFriendState(i, isDisable_);

		char text[160];
		snprintf(text, sizeof(text), "%s  %s", friendText, state);

		DrawRow(i, text, i == summonSelect, isDisable_, font);
	}

	//戻る
	DrawRow(friendCount, "戻る", summonSelect == friendCount, false, font);
}

void CommandScene::UpdateSlot(void)
{
	Input& input = Input::GetIns();

	//行の数（枠の数＋「戻る」）
	constexpr int lineMax = FriendManager::GetSlotMax() + 1;
	MoveSelect(slotSelect, lineMax);

	//戻る：お友達の一覧へ
	if (input.GetInfo(KEY_TYPE::Cancel).down) 
	{
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");

		mode = MODE::Summon;
		resultMessage.clear();

		return; 
	}

	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」ならお友達の一覧へ
	if (slotSelect >= FriendManager::GetSlotMax())
	{
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");
		mode = MODE::Summon;
		resultMessage.clear();
		return;
	}

	//決定SE
	Snd::GetIns().Play("GameCommand_Decision");

	//選んだ枠のお友達と入れ替えて、そのまま戦闘再開
	if (friendManager->SummonToSlot(slotSelect, summonSelect)) 
	{ 
		Snd::GetIns().Play("GameCommand_Close");
		SceneManager::GetIns().PopScene();
	}
	else { resultMessage = "このお友達は呼べません"; }
}

void CommandScene::DrawSlot(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand24);

	DrawHeader("召喚：入れ替える枠を選ぶ");

	//枠（いるお友達の名前・HP）
	for (int slot = 0; slot < FriendManager::GetSlotMax(); ++slot)
	{
		char text[128];
		const int index = friendManager->GetSlotFriend(slot);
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

		DrawRow(slot, text, slot == slotSelect, false, font);
	}

	//戻る
	constexpr int backLine = FriendManager::GetSlotMax();
	DrawRow(backLine, "戻る", slotSelect == backLine, false, font);
}

int CommandScene::GetFriendCount(void) const
{
	return friendManager ? (int)friendManager->GetFriends().size() : 0;
}

bool CommandScene::HasEmptySlot(void) const
{
	for (int slot = 0; slot < FriendManager::GetSlotMax(); ++slot)
	{
		if (friendManager->GetSlotFriend(slot) < 0) { return true; }
	}
	return false;
}

void CommandScene::MakeFriendText(int index, char* text, int size) const
{
	const FriendManager::FriendData& data = friendManager->GetFriends()[index];
	const int maxHp = friendManager->GetFriendMaxHp(index);
	const int hp = (data.hp < 0) ? maxHp : data.hp;

	snprintf(text, size, "%s  HP %d / %d", FriendManager::GetDisplayName(data.name), hp, maxHp);
}

const char* CommandScene::GetFriendState(int index, bool& isDisable_) const
{
	const FriendManager::FriendData& data = friendManager->GetFriends()[index];

	isDisable_ = false;
	if (data.isLost_) { isDisable_ = true; return "いなくなった"; }
	if (data.body == 0) { return "枠1で召喚中"; }
	if (data.body == 1) { return "枠2で召喚中"; }
	if (data.body >= 0) { return "召喚中"; }
	return "待機";
}

#pragma endregion

#pragma region アイテム

void CommandScene::UpdateItem(void)
{
	Input& input = Input::GetIns();

	//行の数（アイテムの数＋「戻る」）
	MoveSelect(itemSelect, ITEM_MAX + 1);

	//戻る：メインの項目へ
	if (input.GetInfo(KEY_TYPE::Cancel).down) 
	{ 
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");

		mode = MODE::Main;
		resultMessage.clear(); 

		return; 
	}

	//決定
	if (!input.GetInfo(KEY_TYPE::Enter).down) { return; }

	//「戻る」ならメインの項目へ
	if (itemSelect >= ITEM_MAX)
	{
		//戻るSE
		Snd::GetIns().Play("GameCommand_Back");
		mode = MODE::Main;
		resultMessage.clear();
		return;
	}

	//決定SE
	Snd::GetIns().Play("GameCommand_Decision");

	const Player::ITEM_TYPE type = (Player::ITEM_TYPE)itemSelect;

	//持っていない
	if (player->GetItemCount(type) <= 0)
	{
		resultMessage = "もう持っていません";
		return;
	}

	

	//使う（満タンなら使わない）
	char text[96];
	if (player->UseItem(type))
	{
		const char* stat = (type == Player::ITEM_TYPE::HpPotion) ? "HP" : "MP";
		Snd::GetIns().Play("Recovery");
		snprintf(text, sizeof(text), "%sを使った　%sが%d回復した", Player::GetItemName(type), stat, Player::GetItemRecovery(type));
	}
	else
	{
		const char* stat = (type == Player::ITEM_TYPE::HpPotion) ? "HP" : "MP";
		snprintf(text, sizeof(text), "%sは満タンです", stat);
	}
	resultMessage = text;
}

void CommandScene::DrawItem(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand24);

	DrawHeader("アイテム");

	for (int i = 0; i < ITEM_MAX; ++i)
	{
		const Player::ITEM_TYPE type = (Player::ITEM_TYPE)i;
		const int count = player->GetItemCount(type);
		const char* stat = (type == Player::ITEM_TYPE::HpPotion) ? "HP" : "MP";

		char text[96];
		snprintf(text, sizeof(text), "%s　×%d　（%s＋%d）", Player::GetItemName(type), count, stat, Player::GetItemRecovery(type));

		//持っていないアイテムは灰色
		DrawRow(i, text, i == itemSelect, count <= 0, font);
	}

	//戻る
	DrawRow(ITEM_MAX, "戻る", itemSelect == ITEM_MAX, false, font);
}

#pragma endregion

#pragma region 描画

void CommandScene::SubUiDraw(void)
{
	//後ろのゲーム画面を少し暗くする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	switch (mode)
	{
	case MODE::Summon:	DrawSummon();	break;
	case MODE::Slot:	DrawSlot();		break;
	case MODE::Item:	DrawItem();		break;
	default:			DrawMain();		break;
	}

	DrawFooter();
}

void CommandScene::DrawRow(int row, const char* text, bool isSelect_, bool isDisable_, int font) const
{
	const int x0 = App::SCREEN_SIZE_X - PANEL_WIDTH;
	const int y0 = PANEL_TOP + (ROW_HEIGHT + ROW_SPACE) * row;

	//コマンド枠の画像（選択中・非選択）
	const Img::ImageData& frame = Img::GetIns().GetImage(isSelect_ ? "Command_Frame_Select" : "Command_Frame_Normal");

	if (frame.handle != -1)
	{
		//枠（帯の大きさに合わせて描く）
		DrawExtendGraph(x0, y0, App::SCREEN_SIZE_X, y0 + ROW_HEIGHT, frame.handle, true);
	}
	else
	{
		//画像が読み込めなかったときは今までの帯で描く
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, ROW_ALPHA);
		DrawBox(x0, y0, App::SCREEN_SIZE_X, y0 + ROW_HEIGHT, isSelect_ ? COLOR_ROW_SELECT : COLOR_ROW_NORMAL, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		//選択中は左端に線
		if (isSelect_) { DrawBox(x0, y0, x0 + SELECT_MARK_WIDTH, y0 + ROW_HEIGHT, COLOR_TEXT_SELECT, true); }
	}

	//文字（帯の高さの真ん中）
	unsigned int color = isSelect_ ? COLOR_TEXT_SELECT : COLOR_TEXT_NORMAL;
	if (isDisable_ && !isSelect_) { color = COLOR_TEXT_DISABLE; }

	const int textY = y0 + (ROW_HEIGHT - GetFontSizeToHandle(font)) / 2;
	DrawStringToHandle(x0 + TEXT_OFFSET_X, textY, text, color, font);
}

void CommandScene::DrawHeader(const char* text) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);
	const int x0 = App::SCREEN_SIZE_X - PANEL_WIDTH;
	DrawStringToHandle(x0 + TEXT_OFFSET_X, PANEL_TOP - HEADER_SPACE, text, COLOR_TEXT_NORMAL, font);
}

void CommandScene::DrawFooter(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand24);
	const int y0 = App::SCREEN_SIZE_Y - FOOTER_HEIGHT;
	const int textY = y0 + (FOOTER_HEIGHT - GetFontSizeToHandle(font)) / 2;

	//帯
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ROW_ALPHA);
	DrawBox(0, y0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, COLOR_FOOTER, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//説明（決定した結果があればそちらを出す）
	const char* message = resultMessage.empty() ? GetHelpText() : resultMessage.c_str();
	DrawStringToHandle(FOOTER_TEXT_X, textY, message, COLOR_TEXT_NORMAL, font);

	//操作
	const char* guide = "Tab：戦闘再開　Space/B：決定　Esc/A：戻る";
	const int guideWidth = GetDrawStringWidthToHandle(guide, (int)strlen(guide), font);
	DrawStringToHandle(App::SCREEN_SIZE_X - guideWidth - FOOTER_TEXT_X, textY, guide, COLOR_TEXT_NORMAL, font);
}

const char* CommandScene::GetHelpText(void) const
{
	switch (mode)
	{
	case MODE::Summon:
	{
		const int friendCount = GetFriendCount();
		if (friendCount == 0) { return "まだお友達がいません"; }
		if (summonSelect >= friendCount) { return "コマンドに戻ります"; }

		const FriendManager::FriendData& data = friendManager->GetFriends()[summonSelect];
		if (data.isLost_) { return "いなくなったお友達です"; }
		if (data.body >= 0) { return "決定で帰還させます"; }
		if (HasEmptySlot()) { return "決定で空いている枠に呼びます"; }
		return "決定で入れ替える枠を選びます";
	}
	case MODE::Slot:
	{
		if (slotSelect >= FriendManager::GetSlotMax()) { return "お友達の一覧に戻ります"; }
		return "選んだ枠のお友達と入れ替えて呼びます";
	}
	case MODE::Item:
	{
		if (itemSelect >= ITEM_MAX) { return "コマンドに戻ります"; }
		if (itemSelect == (int)Player::ITEM_TYPE::HpPotion) { return "HPを回復します"; }
		return "MPを回復します(プレイヤー専用）";
	}
	default:
	{
		if (select == SELECT::Summon) { return "お友達を呼ぶ・帰還させます"; }
		if (select == SELECT::Back) { return "戦闘に戻ります"; }
		return "アイテムを使います";
	}
	}
}

#pragma endregion

void CommandScene::SubPreRelease(void)
{
	//止めていたものを再開
	Snd::GetIns().PausePlay();
	Eff::GetIns().Resume();
	Input::GetIns().SetMouseFixed(true);
}
