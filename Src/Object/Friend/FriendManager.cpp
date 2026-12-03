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
	if (index < 0 || index >= (int)friends.size() || playerPos == nullptr) { return false; }

	FriendData& data = friends[index];

	//いなくなった・召喚中・同時に出せる数に達しているなら呼べない
	if (data.isLost_ || data.body >= 0 || CountSummoned() >= SUMMON_MAX) { return false; }

	//空いている本体を探す
	for (int i = 0; i < BODY_MAX; ++i)
	{
		if (bodies[i] == nullptr || bodies[i]->IsFriendActive()) { continue; }

		//プレイヤーの横に出す
		const Vector3 pos = *playerPos + Vector3(SUMMON_SIDE, 0.0f, 0.0f);
		bodies[i]->FriendAppear(pos, data.hp);
		data.body = i;
		return true;
	}
	return false;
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
		if (enemy == nullptr || enemy->IsDead()) { continue; }

		const float dx = enemy->GetTrans().pos.x - body.GetTrans().pos.x;
		const float dz = enemy->GetTrans().pos.z - body.GetTrans().pos.z;
		const float d = dx * dx + dz * dz;

		if (nearest == nullptr || d < minDistSq) { nearest = enemy; minDistSq = d; }
	}
	return nearest;
}

int FriendManager::CountSummoned(void) const
{
	int count = 0;
	for (const FriendData& data : friends)
	{
		if (data.body >= 0) { ++count; }
	}
	return count;
}
