#include "RecruitTalkManager.h"

#include <fstream>
#include <stdexcept>

#include "../../Utility/Utility.h"

RecruitTalkManager* RecruitTalkManager::ins = nullptr;

void RecruitTalkManager::Init(void)
{
	//CSVファイルを開く
	std::ifstream ifs(FILE_PATH);

	//例外処理 : ファイルが開けなかった場合
	if (!ifs) { throw std::runtime_error("RecruitTalk.csv を開けませんでした"); }

	std::string line;

	//1行目は見出しなので飛ばす
	std::getline(ifs, line);

	while (std::getline(ifs, line))
	{
		//改行コードの残り・空行は飛ばす
		if (!line.empty() && line.back() == '\r') { line.pop_back(); }
		if (line.empty()) { continue; }

		//カンマごとに分けて文字列として配列格納
		std::vector<std::string> cols = Split(line, ',');

		//答えの列まで無い行は飛ばす（Cost列は空欄だと切り捨てられるので必須にしない）
		if (cols.size() <= ANSWER) { continue; }

		//敵の種類名・答えが空の行（下の方の空行）は飛ばす
		if (cols.at(ENEMY_TYPE).empty() || cols.at(ANSWER).empty()) { continue; }

		RecruitTalk talk;
		talk.question = cols.at(QUESTION);
		for (int i = 0; i < CHOICE_MAX; ++i) { talk.choices[i] = cols.at(CHOICE1 + i); }

		//選択ごとに必要なコスト（HP・MP）
		for (int i = 0; i < CHOICE_MAX; ++i)
		{
			const std::string& cost = (COST1 + i < (int)cols.size()) ? cols.at(COST1 + i) : "";
			if (cost.size() <= 2) { continue; }
			const int value = std::stoi(cost.substr(2));

			//HP・MPの判定後格納
			if (cost.rfind("HP", 0) == 0) { talk.hpCost[i] = value; }
			else if (cost.rfind("MP", 0) == 0) { talk.mpCost[i] = value; }
		}

		//CSVは1～3で書くので0～2に直す
		talk.answer = std::stoi(cols.at(ANSWER)) - 1;

		//敵の種類名ごとに格納
		talks[cols.at(ENEMY_TYPE)].push_back(talk);
	}
}

const std::vector<RecruitTalk>& RecruitTalkManager::Get(const std::string& enemyName) const
{
	//登録がない敵用の空の一覧
	static const std::vector<RecruitTalk> EMPTY;

	auto it = talks.find(enemyName);
	return (it != talks.end()) ? it->second : EMPTY;
}
