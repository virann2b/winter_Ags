#pragma once
#include <vector>
#include <functional>

#include "../Common/ActorBase/ActorBase.h"

#include "EnemyBase.h"

class EnemyManager: public ActorBase
{
public:

	EnemyManager();
	~EnemyManager()override = default;

	//読み込み
	void Load(void) override;

	//敵の生成番号取得用
	const EnemyBase* FindEnemy(int id) const;

	//情報書き換え用
	EnemyBase* FindEnemy(int id);

	//指定の対象から最も近い生存中の敵の番号を取得する
	int GetNearestEnemyId(const Vector3& from) const;
	//次に近い敵の番号に切り替え
	int GetNextNearestEnemyId(const Vector3& from, int currentId) const;

	//敵座標取得
	void SetTargetPos(const Vector3* targetPos);

	//全ての敵の死亡判定
	bool IsAllDead(void);
	//全ての敵の死亡アニメーション判定
	bool IsAllDieAnimEnd(void) const;

	//敵一覧
	const std::vector<EnemyBase*>& GetEnemies(void) const { return enemies; }

	//必殺技の演出中、すべての敵を止める（true）・再開する（false）
	void SetAllFinishFreeze(bool isStop);

	//召喚中のお友達を取得する関数を設定（敵はプレイヤーとお友達の近いほうを狙う）
	void SetFriendFinder(std::function<std::vector<const EnemyBase*>(void)> finder) { findFriends = finder; }

private:

	//敵の種類・座標を指定して敵を生成する
	EnemyBase* CreateEnemy(EnemyBase::ENEMY_TYPE type, const Vector3& pos);

	std::vector<EnemyBase*> enemies;

	//次に振る敵の番号
	int nextId = 0;

	const Vector3* targetPos = nullptr;

	//召喚中のお友達を取得する関数
	std::function<std::vector<const EnemyBase*>(void)> findFriends;

	//毎フレーム、敵ごとに狙う相手（プレイヤーかお友達の近いほう）を決める
	void SubUpdate(void) override;
};

