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

		//列が足りない行は飛ばす
		if (cols.size() < COLUMN_MAX) { continue; }

		RecruitTalk talk;
		talk.question = cols.at(QUESTION);
		for (int i = 0; i < CHOICE_MAX; ++i) { talk.choices[i] = cols.at(CHOICE1 + i); }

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
