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

	//ボス（いなければnullptr）
	EnemyBase* GetBoss(void) const { return boss; }

	//ボスの出現を止める（説得の途中などはtrue）
	void SetBossAppearHold(bool isHold) { isBossAppearHold_ = isHold; }

	//必殺技の演出中、すべての敵を止める
	void SetAllFinishFreeze(bool isStop);

	//お友達の召喚演出中、すべての敵を止める
	void SetAllSummonHold(bool isHold);

	//召喚中のお友達を取得する関数を設定
	void SetFriendFinder(std::function<std::vector<const EnemyBase*>(void)> finder) { findFriends = finder; }

private:

	//生成できる敵の最大数（5体目がボス）
	static constexpr int ENEMY_MAX = 5;

	//ボス（残りの敵を全て倒すと出現する）
	EnemyBase* boss = nullptr;

	//ボスの出現を止めているか（説得の途中など）
	bool isBossAppearHold_ = false;

	//ボスの表示名（画面の上のHPバーに出す）
	static constexpr const char* BOSS_NAME = "ボス チルビー";

	//ボス以外の敵が全て倒されたらボスを出現させる
	void UpdateBossAppear(void);

	//同時に出ている通常の敵が減ったら、出番待ちの敵を1体ずつ出す
	void UpdateReserveAppear(void);

	//同時に出す通常の敵の数（どちらかが倒れたら次を1体出す）
	static constexpr int FIELD_ENEMY_MAX = 2;

	//出番待ちの通常の敵（前から順に出す。通常の敵は最初の2体と合わせて全部で3体）
	std::vector<EnemyBase*> reserveEnemies;

	//敵の種類・座標を指定して敵を生成する
	EnemyBase* CreateEnemy(EnemyBase::ENEMY_TYPE type, const Vector3& pos);

	std::vector<EnemyBase*> enemies;

	//次に振る敵の番号
	int nextId = 0;

	const Vector3* targetPos = nullptr;

	//召喚中のお友達を取得する関数
	std::function<std::vector<const EnemyBase*>(void)> findFriends;

	//更新処理
	void SubUpdate(void) override;
};