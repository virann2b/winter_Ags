#include "Loading.h"

#include <cstring>

#include "../../pch.h"

#include "../../Manager/Font/FontManager.h"

#include"../../Application/Application.h"
#include"../../Utility/Utility.h"

Loading* Loading::ins = nullptr;

// コンストラクタ
Loading::Loading()
	: isLoading(false)
	, isShowMission_(false)
	, loadTimer(0)
	, animInterval()
	, animCounter()
{}

// デストラクタ
Loading::~Loading()
{}

// 初期化
void Loading::Init(void)
{
	loadTimer = 0;
	isLoading = false;
	isShowMission_ = false;

	animCounter = 0;
	animInterval = 0;
}

// 読み込み
void Loading::Load(void)
{
}

// 更新
void Loading::Update(void)
{
	loadTimer++;

	// 任務を表示するときは、読めるように少し長めに表示する
	const int minLoadTime = isShowMission_ ? MISSION_MIN_LOAD_TIME : MIN_LOAD_TIME;

	// 読込中のものがなくなったら or 最低ロード時間経過
	if (GetASyncLoadNum() == 0 && loadTimer >= minLoadTime)
	{
		// ロード終了
		Init();
	}
	// 読み込み中
	else
	{
		// ロード画面を動作させるならここに記述
		if (++animInterval >= 10) {
			animInterval = 0;
			if (++animCounter >= 4) {
				animCounter = 0;
			}
		}
	}
}

// 描画
void Loading::Draw(void)
{
	using app = Application;
	int xx = app::SCREEN_SIZE_X;
	int yy = app::SCREEN_SIZE_Y;
	int x = xx / 2;
	int y = yy / 2;

	DrawBox(0, 0, xx, yy, 0x000000, true);
	const int font = Font::GetIns().GetFont(FontKinds::Comand48);
	std::string st = "読み込み中";
	for (int i = 0; i < animCounter; i++) { st += "."; }

	// 点が増えても位置がずれないよう、点が最大のときの幅で右下にそろえる
	const std::string maxSt = "読み込み中...";
	const int width = GetDrawStringWidthToHandle(maxSt.c_str(), (int)maxSt.size(), font);
	const int fontSize = GetFontSizeToHandle(font);
	constexpr int MARGIN = 20;

	DrawStringToHandle(xx - width - MARGIN, yy - fontSize - MARGIN, st.c_str(), 0xffffff, font);

	// 任務（ゲーム本編を読み込むときだけ）
	if (isShowMission_) { DrawMission(); }
}

void Loading::DrawMission(void) const
{
	const int font = Font::GetIns().GetFont(FontKinds::Comand48);
	const int fontSize = GetFontSizeToHandle(font);

	// 「任務：」と本文の幅
	const int labelWidth = GetDrawStringWidthToHandle(MISSION_LABEL, (int)strlen(MISSION_LABEL), font);
	const int textWidth = GetDrawStringWidthToHandle(MISSION_TEXT, (int)strlen(MISSION_TEXT), font);

	// 2つ合わせて画面の中央にそろえる
	const int left = Application::SCREEN_SIZE_X_HALF - (labelWidth + textWidth) / 2;
	const int top = Application::SCREEN_SIZE_Y_HALF - fontSize / 2;

	DrawStringToHandle(left, top, MISSION_LABEL, MISSION_LABEL_COLOR, font);
	DrawStringToHandle(left + labelWidth, top, MISSION_TEXT, MISSION_TEXT_COLOR, font);
}

// 解放
void Loading::Release(void)
{
}

// 非同期読み込みに切り替える
void Loading::StartAsyncLoad(void)
{
	isLoading = true;
	// 非同期読み込み開始
	SetUseASyncLoadFlag(true);
}

// 同期読み込みに切り替える
void Loading::EndAsyncLoad(void)
{
	// 非同期読み込み終了
	SetUseASyncLoadFlag(false);
}
