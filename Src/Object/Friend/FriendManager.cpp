#include "FriendManager.h"

#include "../Enemy/EnemyBase.h"
#include "../Enemy/EnemyManager.h"
#include "../Enemy/Chilbi/Chilbi.h"

FriendManager::FriendManager(void)
	:
	ActorBase(),
	friends(),
	bodies(),
	playerPos(nullptr),
	enemyManager(nullptr)
{
}

void FriendManager::Load(void)
{
	//お友達の本体を事前に作っておく（召喚までは隠しておく。ゲーム中に生成・削除しない）
	//今はチルビーだけなので、チルビーで作る
	for (int i = 0; i < BODY_MAX; ++i)
	{
		Chilbi* body = new Chilbi(Vector3(), true);
		AddChildActor(body);
		bodies[i] = body;
	}
}

void FriendManager::AddFriend(const std::string& name)
{
	FriendData data;
	data.name = name;
	friends.push_back(data);
}

bool FriendManager::Summon(int index)
{
	//空いている枠に呼ぶ
	for (int slot = 0; slot < BODY_MAX; ++slot)
	{
		if (GetSlotFriend(slot) < 0) { return SummonToSlot(slot, index); }
	}
	return false;
}

bool FriendManager::SummonToSlot(int slot, int index)
{
	if (slot < 0 || slot >= BODY_MAX || bodies[slot] == nullptr) { return false; }
	if (index < 0 || index >= (int)friends.size() || playerPos == nullptr) { return false; }

	FriendData& data = friends[index];

	//いなくなったお友達は呼べない
	if (data.isLost_) { return false; }

	//すでにこの枠にいるなら何もしない
	if (data.body == slot) { return true; }

	//ほかの枠で召喚中なら呼べない（同じお友達が2つの枠に入らないように）
	if (data.body >= 0) { return false; }

	//枠に別のお友達がいれば戻してから呼ぶ（HPは引き継ぐ）
	ClearSlot(slot);

	//プレイヤーの横に出す（枠1は右、枠2は左）
	const float side = (slot == 0) ? SUMMON_SIDE : -SUMMON_SIDE;
	const Vector3 pos = *playerPos + Vector3(side, 0.0f, 0.0f);
	bodies[slot]->FriendAppear(pos, data.hp);
	data.body = slot;

	//出現が終わるまで、ほかの召喚中のお友達を止める
	summoningSlot = slot;
	for (int i = 0; i < BODY_MAX; ++i)
	{
		if (i != slot && bodies[i] && bodies[i]->IsFriendActive()) { bodies[i]->SetSummonHold(true); }
	}
	return true;
}

bool FriendManager::ClearSlot(int slot)
{
	const int index = GetSlotFriend(slot);
	if (index < 0) { return false; }

	return Dismiss(index);
}

int FriendManager::GetSlotFriend(int slot) const
{
	for (int i = 0; i < (int)friends.size(); ++i)
	{
		if (friends[i].body == slot) { return i; }
	}
	return -1;
}

const char* FriendManager::GetDisplayName(const std::string& name)
{
	//種類名と表示名の対応（敵が増えたらここに足す）
	if (name == "Chilbi") { return "チルビー"; }

	return name.c_str();
}

bool FriendManager::Dismiss(int index)
{
	if (!IsSummoned(index)) { return false; }

	FriendData& data = friends[index];
	EnemyBase* body = bodies[data.body];

	//HPを引き継ぐために残してから隠す
	data.hp = body->GetHp();
	body->FriendHide();
	data.body = -1;
	return true;
}

bool FriendManager::IsSummoned(int index) const
{
	if (index < 0 || index >= (int)friends.size()) { return false; }
	return friends[index].body >= 0;
}

int FriendManager::GetFriendMaxHp(void) const
{
	//本体はすべて同じ種類（チルビー）なので1体目の最大HP
	return bodies[0] ? bodies[0]->GetStatus().maxHp : 0;
}

std::vector<const EnemyBase*> FriendManager::GetActiveFriends(void) const
{
	std::vector<const EnemyBase*> active;
	for (const FriendData& data : friends)
	{
		if (data.body < 0) { continue; }

		const EnemyBase* body = bodies[data.body];
		//消えていく途中は狙われない
		if (body && !body->IsDead()) { active.push_back(body); }
	}
	return active;
}

void FriendManager::SetAllFreeze(bool isStop)
{
	for (EnemyBase* body : bodies)
	{
		if (body == nullptr || !body->IsFriendActive()) { continue; }

		if (isStop) { body->StartBreakFinished(); }
		else { body->EndBreakFinished(); }
	}
}

void FriendManager::SetUseMp(std::function<bool(int)> func)
{
	for (EnemyBase* body : bodies)
	{
		if (body) { body->SetUseMpFunc(func); }
	}
}

void FriendManager::SubUpdate(void)
{
	//召喚したお友達の出現演出が終わったら、ほかのお友達を再開
	if (summoningSlot >= 0 && (bodies[summoningSlot] == nullptr || !bodies[summoningSlot]->IsAppearing()))
	{
		summoningSlot = -1;
		for (EnemyBase* body : bodies)
		{
			if (body) { body->SetSummonHold(false); }
		}
	}

	for (FriendData& data : friends)
	{
		if (data.body < 0) { continue; }

		EnemyBase* body = bodies[data.body];

		//HPが0になって消え終わったら、もう呼べない
		if (body->IsFriendLost())
		{
			data.isLost_ = true;
			data.hp = 0;
			body->FriendHide();
			data.body = -1;
			continue;
		}

		//今のHPを覚えておく（一覧の表示用）
		data.hp = body->GetHp();

		//狙う敵（いなければプレイヤーについていく）
		const EnemyBase* target = FindTarget(*body);
		body->SetTargetPos(target ? &target->GetTrans().pos : playerPos);
	}
}

const EnemyBase* FriendManager::FindTarget(const EnemyBase& body) const
{
	if (enemyManager == nullptr) { return nullptr; }

	//プレイヤーがロックオン中の敵
	if (findLockOnId)
	{
		const EnemyBase* lockOn = enemyManager->FindEnemy(findLockOnId());
		if (lockOn && !lockOn->IsDead()) { return lockOn; }
	}

	//いなければお友達に一番近い敵
	const EnemyBase* nearest = nullptr;
	float minDistSq = 0.0f;
	for (const EnemyBase* enemy : enemyManager->GetEnemies())
	{
		if (enemy == nullptr || enemy->IsDead() || enemy->IsWaiting()) { continue; }

		const float dx = enemy->GetTrans().pos.x - body.GetTrans().pos.x;
		const float dz = enemy->GetTrans().pos.z - body.GetTrans().pos.z;
		const float d = dx * dx + dz * dz;

		if (nearest == nullptr || d < minDistSq) { nearest = enemy; minDistSq = d; }
	}
	return nearest;
}
