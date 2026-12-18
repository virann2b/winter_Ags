#pragma once

#include <vector>
#include <string>
#include <functional>
#include <map>

#include "../Common/ActorBase/ActorBase.h"

class EnemyBase;
class EnemyManager;

//お友達を管理
class FriendManager : public ActorBase
{
public:

	//捕まえたお友達1体分
	struct FriendData
	{
		std::string name;		//種類名
		int hp = -1;			//今のHP
		bool isLost_ = false;	//気絶しているか
		int body = -1;			//召喚中の枠番号
	};

	FriendManager(void);
	~FriendManager(void) override = default;

	//読み込み
	void Load(void) override;

	//お友達を一覧に追加
	void AddFriend(const std::string& name);

	//召喚
	bool Summon(int index);
	//指定の枠に召喚（枠に別のお友達がいれば戻してから呼ぶ）
	bool SummonToSlot(int slot, int index);
	//指定の枠を空ける
	bool ClearSlot(int slot);
	//指定の枠にいるお友達の番号
	int GetSlotFriend(int slot) const;
	//召喚の取り消し
	bool Dismiss(int index);
	//召喚中フラグ
	bool IsSummoned(int index) const;
	//召喚演出中フラグ
	bool IsSummoning(void) const { return summoningSlot >= 0; }
	//召喚演出中のお友達の体（いなければ nullptr）
	const EnemyBase* GetSummoningBody(void) const { return summoningSlot >= 0 ? GetSlotBody(summoningSlot) : nullptr; }
	//お友達の最大HP（お友達ごと：種類で変わる）
	int GetFriendMaxHp(int index) const;
	//枠の数（同時に出せる数）
	static constexpr int GetSlotMax(void) { return BODY_MAX; }

	//表示用の名前
	static const char* GetDisplayName(const std::string& name);

	//捕まえたお友達の一覧
	const std::vector<FriendData>& GetFriends(void) const { return friends; }
	//召喚中のお友達の本体
	std::vector<const EnemyBase*> GetActiveFriends(void) const;

	//必殺技・説得の演出中、召喚中のお友達を止める
	void SetAllFreeze(bool isStop);

	//戦闘終了の演出：召喚中のお友達をプレイヤーの後ろに並べて止める
	void StartVictoryPose(const Transform& playerTrans);

	//召喚中のお友達をプレイヤーの後ろに並べる（止めない。ボス登場の演出で立ち位置をそろえる）
	void PlaceBehindPlayer(const Transform& playerTrans);

	//指定の枠のお友達のスキル（プレイヤーのMPを使う）の使用・不使用を切り替える
	void ToggleSkillEnabled(int slot);
	//指定の枠のお友達がスキルを使うか
	bool IsSkillEnabled(int slot) const;

#pragma region 外から受け取る情報

	//プレイヤーの座標
	void SetPlayerPos(const Vector3* pos) { playerPos = pos; }
	//敵の管理
	void SetEnemyManager(const EnemyManager* manager) { enemyManager = manager; }
	//プレイヤーがロックオン中の敵の番号を取得する関数
	void SetLockOnFinder(std::function<int(void)> finder) { findLockOnId = finder; }
	//プレイヤーのMPを払う関数
	void SetUseMp(std::function<bool(int)> func);

#pragma endregion

private:

#pragma region 定数

	//召喚枠の数
	static constexpr int BODY_MAX = 2;
	//プレイヤーの横に出す距離
	static constexpr float SUMMON_SIDE = 200.0f;
	//プレイヤーより画面の奥に出す距離（カメラの向き基準）
	static constexpr float SUMMON_FRONT = 150.0f;
	//召喚エフェクトの基準の大きさ
	static constexpr float SPAWN_AREA_BASE_SIZE = 150.0f;

	//戦闘終了の演出：プレイヤーの後ろに置く距離
	static constexpr float VICTORY_BACK = 250.0f;
	//戦闘終了の演出：横にずらす距離（枠1は右、枠2は左）
	static constexpr float VICTORY_SIDE = 180.0f;

#pragma endregion

	//捕まえたお友達の一覧
	std::vector<FriendData> friends;
	//出現演出中の枠（-1はなし）
	int summoningSlot = -1;
	//枠ごとのスキルを使うか（呼び直しても設定は残る）
	bool isSkillEnabled_[BODY_MAX] = { true, true };
	//お友達の本体
	std::map<std::string, EnemyBase*> bodies[BODY_MAX];

	//指定の枠・種類の体（なければ nullptr）
	EnemyBase* GetBody(int slot, const std::string& name) const;
	//指定の枠で今使っている体（いなければ nullptr）
	EnemyBase* GetSlotBody(int slot) const;

	//プレイヤーの座標
	const Vector3* playerPos;
	//敵の管理
	const EnemyManager* enemyManager;
	//ロックオン中の敵の番号を取得する関数
	std::function<int(void)> findLockOnId;

	//更新
	void SubUpdate(void) override;

	//お友達が狙う敵（ロックオン中の敵、いなければ近い敵）
	const EnemyBase* FindTarget(const EnemyBase& body) const;
};
