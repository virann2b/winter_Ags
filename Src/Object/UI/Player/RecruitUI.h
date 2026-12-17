#pragma once
#include "../UIBase.h"

class Player;

//説得のUI（連打ゲージ・質問と3択・「MPが足りない」）
//演出中は描画がプレイヤーと敵に限定されるため、UIManagerではなくGameSceneが直接描画する
class RecruitUI : public UIBase
{
public:

	RecruitUI(const Player& player);
	~RecruitUI(void) override = default;

	//描画
	void Draw(void) override;

private:

#pragma region 定数

	//連打ゲージ
	static constexpr int MASH_GAUGE_WIDTH = 600;		//幅
	static constexpr int MASH_GAUGE_HEIGHT = 36;		//高さ
	static constexpr int MASH_GAUGE_Y = 600;			//上端
	static constexpr int MASH_TIME_HEIGHT = 8;			//残り時間のバーの高さ
	static constexpr int MASH_LABEL_Y = 520;			//「連打！」の上端

	//会話の枠
	static constexpr int TALK_LEFT = 200;
	static constexpr int TALK_TOP = 560;
	static constexpr int TALK_RIGHT = 1240;
	static constexpr int TALK_BOTTOM = 790;
	static constexpr int TALK_PADDING = 30;				//枠の内側の余白
	static constexpr int CHOICE_TOP = 620;				//1つ目の選択肢の上端
	static constexpr int CHOICE_SPACE = 44;				//選択肢の間隔
	static constexpr int CHOICE_INDENT = 40;			//カーソルの分だけ右にずらす

	//「MPが足りない」の上端
	static constexpr int MP_SHORT_Y = 640;

	//説得成功のログ
	static constexpr int LOG_WIDTH = 640;				//枠の幅
	static constexpr int LOG_TOP = 600;					//枠の上端
	static constexpr int LOG_PADDING = 16;				//枠の内側の余白（上下）
	static constexpr int LOG_LINE_SPACE = 48;			//行の間隔
	static constexpr int LOG_PROMPT_SPACE = 36;			//「決定ボタンで閉じる」の行の高さ
	static constexpr unsigned int LOG_PROMPT_COLOR = 0xcccccc;	//「決定ボタンで閉じる」の色
	static constexpr int LOG_TEXT_SIZE = 128;			//文字列の最大の長さ

	//会話中の上下の黒い帯の高さ
	static constexpr int LETTERBOX_HEIGHT = 80;

	//背景の濃さ（0～255）
	static constexpr int BACK_ALPHA = 180;

	//色
	static constexpr unsigned int COLOR_WHITE = 0xffffff;
	static constexpr unsigned int COLOR_SELECT = 0xffd040;	//選んでいる選択肢・ゲージ
	static constexpr unsigned int COLOR_TIME = 0x80c8ff;	//残り時間
	static constexpr unsigned int COLOR_WARN = 0xff6060;	//「MPが足りない」

#pragma endregion

	//説得の状態を読むプレイヤー
	const Player& player;

	//連打ゲージの描画
	void DrawMash(void) const;
	//質問と3択の描画
	void DrawTalk(void) const;
	//「MPが足りない」の描画
	void DrawMpShort(void) const;
	//「説得に成功した」「〇〇が仲間になった」のログの描画
	void DrawSuccessLog(void) const;

	//文字列を横中央にそろえて描く
	static void DrawStringCenter(int centerX, int y, const char* str, unsigned int color, int font);
};
