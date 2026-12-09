#pragma once

#include <string>
#include <vector>
#include <unordered_map>

//説得の会話1問分
struct RecruitTalk
{
	std::string question;		//質問
	std::string choices[3];		//選択肢
	int answer = 0;				//正解の番号（0～2）
	int hpCost[3] = {};		//選んだら減るHP
	int mpCost[3] = {};		//選んだら減るMP
};

class RecruitTalkManager
{
public:

	//選択肢の数
	static constexpr int CHOICE_MAX = 3;

	//インスタンスの生成・初期化
	static void CreateIns(void) { if (ins == nullptr) { ins = new RecruitTalkManager(); ins->Init(); } }
	//取得
	static RecruitTalkManager& GetIns(void) { return *ins; }
	//削除
	static void DeleteIns(void) { if (ins != nullptr) { delete ins; ins = nullptr; } }

	//敵の種類名から会話の一覧を取得（登録がなければ空）
	const std::vector<RecruitTalk>& Get(const std::string& enemyName) const;

private:

	static RecruitTalkManager* ins;

	RecruitTalkManager(void) = default;
	~RecruitTalkManager(void) = default;

	//CSVの読み込み
	void Init(void);

	//CSVの列番号
	enum COLUMN { ENEMY_TYPE, NO, QUESTION, CHOICE1, CHOICE2, CHOICE3, ANSWER, COST1, COST2, COST3, COLUMN_MAX };

	//CSVのパス
	static constexpr const char* FILE_PATH = "Data/Parameter/Recruit/RecruitTalk.csv";

	//敵の種類名ごとの会話（CSVに書いた順）
	std::unordered_map<std::string, std::vector<RecruitTalk>> talks;
};

using RecruitTalkMng = RecruitTalkManager;
