#pragma once

#include <string>
#include <unordered_map>

#include "../../Object/Skill/ElementDefine.h"

class ColliderBase;

//攻撃パラメータ
struct AttackParam
{
	ELEMENT element = ELEMENT::None;	//属性

	int damage = 1;						//ダメージ量
	int stagger = 0;					//怯み値

	std::string hitSE;					//当たった時のサウンド

	float knockback_Pow = 0.0f;			//ノックバックの強さ

	std::string skillName;				//スキル名（プレイヤー以外が使ったときに表示する。空なら表示しない）
};

class AttackParamManager
{

public:

	//インスタンスの生成・初期化
	static void CreateInc(void) { if (ins == nullptr) { ins = new AttackParamManager(); ins->Init(); } }
	//取得
	static AttackParamManager& GetIns(void) {return *ins;}
	//削除
	static void DeleteIns(void) { if (ins != nullptr) { delete ins; ins = nullptr; } }

	//IDのパラメータを取得（無いIDは例外）
	const AttackParam& Get(const std::string& id) const;

	//IDのパラメータを取得（無いID・空のIDは初期値：ダメージ1など）
	//当たった側がコライダーの攻撃IDから値を引くときに使う
	const AttackParam& Find(const std::string& id) const;

	//コライダーに攻撃IDを渡す（値はコピーしない。当たった側がFindで引く）
	void Apply(ColliderBase& coll, const std::string& id) const;

	//IDのスキル名を取得（IDが無い・スキル名が空なら空文字）
	const std::string& GetSkillName(const std::string& id) const;

private:

	//読み込むCSV
	static constexpr const char* FILE_PATH = "Data/Parameter/Attack/AttackTable.csv";

	//CSVの列番号
	enum COLUMN { ID, ELEMENT_NAME,DAMAGE,STAGGER,HIT_SE,KNOCKBACK_POW,SKILL_NAME,COLUMN_MAX};


	static AttackParamManager* ins;

	std::unordered_map<std::string, AttackParam> params;

	AttackParamManager(void) = default;
	~AttackParamManager(void) = default;

	//初期化処理
	void Init(void);

	//属性名取得
	static ELEMENT ToElement(const std::string& name);

};

using AttackParamMng = AttackParamManager;

