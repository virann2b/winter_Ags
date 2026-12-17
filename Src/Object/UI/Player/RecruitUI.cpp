#include "RecruitUI.h"

#include <cstring>
#include <cstdio>
#include <algorithm>

#include "../../Player/Player.h"
#include "../../Friend/FriendManager.h"
#include "../../../Application/Application.h"
#include "../../../Manager/Font/FontManager.h"
#include "../../../Manager/Recruit/RecruitTalkManager.h"

RecruitUI::RecruitUI(const Player& player)
	:
	UIBase(),
	player(player)
{
}

void RecruitUI::Draw(void)
{
	//MPが足りなくて発動できなかったとき
	if (player.IsRecruitMpShort()) { DrawMpShort(); }

	//説得に成功したとき
	if (player.IsRecruitLog()) { DrawSuccessLog(); }

	switch (player.GetRecruitStep())
	{
	case Player::RECRUIT_STEP::Mash:	DrawMash();	break;
	case Player::RECRUIT_STEP::Talk:	DrawTalk();	break;
	default:	break;
	}
}

void RecruitUI::DrawMash(void) const
{
	const int centerX = Application::SCREEN_SIZE_X_HALF;
	const int left = centerX - MASH_GAUGE_WIDTH / 2;
	const int right = centerX + MASH_GAUGE_WIDTH / 2;
	const int bottom = MASH_GAUGE_Y + MASH_GAUGE_HEIGHT;

	//「連打！」と操作
	DrawStringCenter(centerX, MASH_LABEL_Y, "連打！", COLOR_WHITE, Font::GetIns().GetFont(FontKinds::Comand48));

	//ゲージの背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
	DrawBox(left, MASH_GAUGE_Y, right, bottom, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//溜まった分
	const float gauge = GetRate(player.GetRecruitGaugeRate(), 1.0f);
	DrawBox(left, MASH_GAUGE_Y, left + (int)(MASH_GAUGE_WIDTH * gauge), bottom, COLOR_SELECT, true);

	//枠
	DrawBox(left, MASH_GAUGE_Y, right, bottom, COLOR_WHITE, false);

	//残り時間（ゲージの下に細く）
	const float time = GetRate(player.GetRecruitTimeRate(), 1.0f);
	const int timeTop = bottom + 6;
	DrawBox(left, timeTop, left + (int)(MASH_GAUGE_WIDTH * time), timeTop + MASH_TIME_HEIGHT, COLOR_TIME, true);

	//操作
	DrawStringCenter(centerX, timeTop + MASH_TIME_HEIGHT + 14, "A / Space / 左クリック", COLOR_WHITE, Font::GetIns().GetFont(FontKinds::Comand48));
}

void RecruitUI::DrawTalk(void) const
{
	const RecruitTalk* talk = player.GetRecruitTalk();
	if (talk == nullptr) { return; }

	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//映画のような上下の黒い帯
	DrawBox(0, 0, Application::SCREEN_SIZE_X, LETTERBOX_HEIGHT, 0x000000, true);
	DrawBox(0, Application::SCREEN_SIZE_Y - LETTERBOX_HEIGHT,
		Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, 0x000000, true);

	//枠の背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
	DrawBox(TALK_LEFT, TALK_TOP, TALK_RIGHT, TALK_BOTTOM, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawBox(TALK_LEFT, TALK_TOP, TALK_RIGHT, TALK_BOTTOM, COLOR_WHITE, false);

	//質問
	DrawStringToHandle(TALK_LEFT + TALK_PADDING, TALK_TOP + TALK_PADDING / 2, talk->question.c_str(), COLOR_WHITE, font);

	//選択肢（選んでいるものは色を変えてカーソルを付ける）
	const int choiceLeft = TALK_LEFT + TALK_PADDING;
	for (int i = 0; i < RecruitTalkManager::CHOICE_MAX; ++i)
	{
		const int y = CHOICE_TOP + CHOICE_SPACE * i;
		const bool isSelect_ = (i == player.GetRecruitChoice());
		const unsigned int color = isSelect_ ? COLOR_SELECT : COLOR_WHITE;

		if (isSelect_) { DrawStringToHandle(choiceLeft, y, "→", color, font); }
		DrawStringToHandle(choiceLeft + CHOICE_INDENT, y, talk->choices[i].c_str(), color, font);
	}

	//操作
	DrawStringToHandle(TALK_RIGHT - 300, TALK_BOTTOM - 30, "上下：選択　B / Space：決定", COLOR_WHITE, Font::GetIns().GetFont(FontKinds::Comand24));
}

void RecruitUI::DrawMpShort(void) const
{
	DrawStringCenter(Application::SCREEN_SIZE_X_HALF, MP_SHORT_Y, "MPが足りない", COLOR_WARN, Font::GetIns().GetFont(FontKinds::Comand48));
}

void RecruitUI::DrawSuccessLog(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand36);

	//敵が消え終わって、決定ボタンを待っている間か
	const bool isWaitInput_ = (player.GetRecruitStep() == Player::RECRUIT_STEP::Result);

	//2行目：「〇〇が仲間になった」（種類名を表示用の名前に変える）
	char nameLine[LOG_TEXT_SIZE];
	snprintf(nameLine, sizeof(nameLine), "%sが仲間になった", FriendManager::GetDisplayName(player.GetRecruitLogName()));

	//枠の位置
	const int centerX = Application::SCREEN_SIZE_X_HALF;
	const int left = centerX - LOG_WIDTH / 2;
	const int right = centerX + LOG_WIDTH / 2;
	const int bottom = LOG_TOP + LOG_PADDING * 2 + LOG_LINE_SPACE * 2 + (isWaitInput_ ? LOG_PROMPT_SPACE : 0);

	//枠の背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
	DrawBox(left, LOG_TOP, right, bottom, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//枠と文字
	DrawBox(left, LOG_TOP, right, bottom, COLOR_WHITE, false);
	DrawStringCenter(centerX, LOG_TOP + LOG_PADDING, "説得に成功した", COLOR_SELECT, font);
	DrawStringCenter(centerX, LOG_TOP + LOG_PADDING + LOG_LINE_SPACE, nameLine, COLOR_WHITE, font);

	//決定ボタンを待っている間
	if (isWaitInput_)
	{
		const int smallFont = Font::GetIns().GetFont(FontKinds::Comand24);
		DrawStringCenter(centerX, LOG_TOP + LOG_PADDING + LOG_LINE_SPACE * 2, "決定ボタンで閉じる", LOG_PROMPT_COLOR, smallFont);
	}
}

void RecruitUI::DrawStringCenter(int centerX, int y, const char* str, unsigned int color, int font)
{
	const int width = GetDrawStringWidthToHandle(str, (int)strlen(str), font);
	DrawStringToHandle(centerX - width / 2, y, str, color, font);
}
