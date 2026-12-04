#pragma once

#include <vector>
#include <string>
#include <functional>

#include "../Common/ActorBase/ActorBase.h"

class EnemyBase;
class EnemyManager;

//捕まえたお友達の一覧と、召喚中のお友達を管理する
class FriendManager : public ActorBase
{
public:

	//捕まえたお友達1体分
	struct FriendData
	{
		std::string name;		//種類名（"Chilbi"など）
		int hp = -1;			//今のHP（-1は満タン）
		bool isLost_ = false;	//HPが0になっていなくなったか
		int body = -1;			//召喚中の枠（＝本体）の番号（-1は召喚していない）
	};

	FriendManager(void);
	~FriendManager(void) override = default;

	//読み込み（お友達の本体を事前に作っておく）
	void Load(void) override;

	//お友達を一覧に追加（説得成功時）
	void AddFriend(const std::string& name);

	//召喚（空いている枠に呼ぶ。成功したらtrue）
	bool Summon(int index);
	//指定の枠に召喚（枠に別のお友達がいれば戻してから呼ぶ。成功したらtrue）
	bool SummonToSlot(int slot, int index);
	//指定の枠を空ける（いたお友達のHPは一覧に残す）
	bool ClearSlot(int slot);
	//指定の枠にいるお友達の番号（いなければ-1）
	int GetSlotFriend(int slot) const;
	//召喚の取り消し（HPは一覧に残す）
	bool Dismiss(int index);
	//召喚中か
	bool IsSummoned(int index) const;
	//召喚演出中か（出現が終わるまで、召喚したお友達以外を止める）
	bool IsSummoning(void) const { return summoningSlot >= 0; }
	//お友達の最大HP（一覧の表示用）
	int GetFriendMaxHp(void) const;
	//枠の数（同時に出せる数）
	static constexpr int GetSlotMax(void) { return BODY_MAX; }

	//表示用の名前（種類名 "Chilbi" → "チルビー"）
	static const char* GetDisplayName(const std::string& name);

	//捕まえたお友達の一覧
	const std::vector<FriendData>& GetFriends(void) const { return friends; }
	//召喚中のお友達の本体
	std::vector<const EnemyBase*> GetActiveFriends(void) const;

	//必殺技・説得の演出中、召喚中のお友達を止める（true）・再開する（false）
	void SetAllFreeze(bool isStop);

#pragma region 外から受け取る情報

	//プレイヤーの座標（敵がいないときはついていく）
	void SetPlayerPos(const Vector3* pos) { playerPos = pos; }
	//敵の管理（狙う敵を探す）
	void SetEnemyManager(const EnemyManager* manager) { enemyManager = manager; }
	//プレイヤーがロックオン中の敵の番号を取得する関数
	void SetLockOnFinder(std::function<int(void)> finder) { findLockOnId = finder; }
	//プレイヤーのMPを払う関数（お友達のスキル用）
	void SetUseMp(std::function<bool(int)> func);

#pragma endregion

private:

#pragma region 定数

	//枠の数（事前に作っておく本体の数・同時に出せる数。枠iには本体iを使う）
	static constexpr int BODY_MAX = 2;
	//プレイヤーの横に出す距離（枠1は右、枠2は左）
	static constexpr float SUMMON_SIDE = 150.0f;

#pragma endregion

	//捕まえたお友達の一覧
	std::vector<FriendData> friends;
	//出現演出中の枠（-1はなし）
	int summoningSlot = -1;
	//お友達の本体（召喚まで隠しておく）
	EnemyBase* bodies[BODY_MAX];

	//プレイヤーの座標
	const Vector3* playerPos;
	//敵の管理
	const EnemyManager* enemyManager;
	//ロックオン中の敵の番号を取得する関数
	std::function<int(void)> findLockOnId;

	//更新（狙う敵を決める・HPが0になったお友達を外す）
	void SubUpdate(void) override;

	//お友達が狙う敵（ロックオン中の敵、いなければ近い敵）
	const EnemyBase* FindTarget(const EnemyBase& body) const;
};
