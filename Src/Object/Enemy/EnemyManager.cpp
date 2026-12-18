#include <algorithm>

#include "EnemyManager.h"

#include "Chilbi/Chilbi.h"
#include "Chilbi/Chilbi_Boss.h"
#include "Dragon/Dragon.h"



EnemyManager::EnemyManager()
{
}

void EnemyManager::Load(void)
{
	//通常の敵：最初はチルビーとドラゴンの2体
	CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi, Vector3(-900, 50, 1300));
	CreateEnemy(EnemyBase::ENEMY_TYPE::Dragon, Vector3(-300, 50, 1300));

	//出番待ちの通常の敵：どちらかが倒れたら1体ずつ出す（通常の敵は全部で3体）
	//（あとから作ると当たり判定に登録されないので、最初に作って隠しておく）
	if (EnemyBase* reserve = CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi, Vector3(300, 50, 1300)))
	{
		reserve->SetWaiting();
		reserveEnemies.push_back(reserve);
	}

	//ボス
	boss = CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi_Boss, Vector3(0, 50, 1300));
	if (boss) { boss->SetWaiting(); boss->SetBoss(BOSS_NAME); }

}

EnemyBase* EnemyManager::CreateEnemy(EnemyBase::ENEMY_TYPE type, const Vector3& pos)
{
	//最大数を超えては生成しない
	if (static_cast<int>(enemies.size()) >= ENEMY_MAX) { return nullptr; }

	EnemyBase* enemy = nullptr;

	switch (type)
	{
	case EnemyBase::ENEMY_TYPE::Chilbi:
	{
		enemy = new Chilbi(pos);
		break;
	}
	case EnemyBase::ENEMY_TYPE::Chilbi_Boss:
	{
		enemy = new Chilbi_Boss(pos);
		break;
	}
	case EnemyBase::ENEMY_TYPE::Dragon:
	{
		enemy = new Dragon(pos);
		break;
	}
	default:
		return nullptr;
	}

	//番号を振る
	enemy->id = nextId++;

	//敵の生成
	AddChildActor(enemy);
	enemies.push_back(enemy);

	enemy->SetTargetPos(targetPos);
	return enemy;
}


const EnemyBase* EnemyManager::FindEnemy(int id) const
{
	//敵がいない場合はnullptr
	if (id == EnemyBase::INVALID_ID) { return nullptr; }

	for (const EnemyBase* enemy : enemies)
	{
		//番号と合致する敵の取得
		if (enemy && enemy->GetId() == id) { return enemy; }
	}

	return nullptr;
}

EnemyBase* EnemyManager::FindEnemy(int id)
{
	//敵がいない場合はnullptr
	if (id == EnemyBase::INVALID_ID) { return nullptr; }

	for (EnemyBase* enemy : enemies)
	{
		//番号と合致する敵の取得
		if (enemy && enemy->GetId() == id) { return enemy; }
	}
	return nullptr;
}

int EnemyManager::GetNearestEnemyId(const Vector3& from) const
{
	const EnemyBase* nearest = nullptr;
	float minDistSq = FLT_MAX;

	for (const EnemyBase* enemy : enemies)
	{
		//敵が死亡・出番待ちの場合は次へ
		if (enemy->IsDead() || enemy->IsWaiting()) { continue; }

		Vector3 d = enemy->GetTrans().pos - from;
		float distSq = d.x * d.x + d.y * d.y + d.z * d.z;

		if (distSq < minDistSq)
		{
			minDistSq = distSq;
			nearest = enemy;
		}
	}

	return nearest ? nearest->GetId() : EnemyBase::INVALID_ID;
}

int EnemyManager::GetNextNearestEnemyId(const Vector3& from, int currentId) const
{
	// 生存中の敵を集める
	std::vector<const EnemyBase*> alive;
	for (const EnemyBase* enemy : enemies)
	{
		if (!enemy->IsDead() && !enemy->IsWaiting()) { alive.push_back(enemy); }
	}
	
	if (alive.empty()) { return EnemyBase::INVALID_ID; }

	// 距離の近い順に並べる
	auto distSq = [&from](const EnemyBase* enemy)
	{
		Vector3 d = enemy->GetTrans().pos - from;
		return d.x * d.x + d.y * d.y + d.z * d.z;
	};

	std::sort(alive.begin(), alive.end(),
		[&distSq](const EnemyBase* a, const EnemyBase* b) { return distSq(a) < distSq(b); });

	// current の次を返す(最後なら先頭へ戻る)
	for (size_t i = 0; i < alive.size(); ++i)
	{
		if (alive[i]->GetId() == currentId) { return alive[(i + 1) % alive.size()]->GetId(); }
	}

	// current が見つからなければ最寄り
	return alive[0]->GetId();
}

void EnemyManager::SetTargetPos(const Vector3* pos)
{
	targetPos = pos;

	for (EnemyBase* enemy : enemies)
	{
		if (enemy) { enemy->SetTargetPos(targetPos); }
	}
}


void EnemyManager::SubUpdate(void)
{
	//出番待ちの通常の敵の出現判定
	UpdateReserveAppear();

	//ボスの出現判定
	UpdateBossAppear();

	if (targetPos == nullptr) { return; }

	//召喚中のお友達
	const std::vector<const EnemyBase*> friends = findFriends ? findFriends() : std::vector<const EnemyBase*>();

	//水平の距離の2乗
	auto distSq = [](const Vector3& a, const Vector3& b)
	{
		const float dx = a.x - b.x;
		const float dz = a.z - b.z;
		return dx * dx + dz * dz;
	};

	for (EnemyBase* enemy : enemies)
	{
		if (enemy == nullptr || enemy->IsDead()) { continue; }

		//プレイヤーとお友達のうち近いほうを狙う
		const Vector3& pos = enemy->GetTrans().pos;
		const Vector3* nearest = targetPos;
		float minDistSq = distSq(pos, *targetPos);

		for (const EnemyBase* f : friends)
		{
			const float d = distSq(pos, f->GetTrans().pos);
			if (d < minDistSq) { minDistSq = d; nearest = &f->GetTrans().pos; }
		}

		enemy->SetTargetPos(nearest);
	}
}

void EnemyManager::UpdateReserveAppear(void)
{
	//出番待ちがもういない
	if (reserveEnemies.empty()) { return; }

	//説得の途中などは出さない
	if (isBossAppearHold_) { return; }

	//今出ている通常の敵（出番待ち・ボス・倒れた敵は数えない）
	int fieldCount = 0;
	for (const EnemyBase* enemy : enemies)
	{
		if (enemy == nullptr || enemy == boss) { continue; }
		if (enemy->IsWaiting() || enemy->IsDead()) { continue; }
		++fieldCount;
	}

	//減っていなければ出さない
	if (fieldCount >= FIELD_ENEMY_MAX) { return; }

	//1体だけ出す（1フレームに1体）
	EnemyBase* next = reserveEnemies.front();
	reserveEnemies.erase(reserveEnemies.begin());
	if (next) { next->AppearFromWait(); }
}

void EnemyManager::UpdateBossAppear(void)
{
	//ボスがいない・もう出現している
	if (boss == nullptr || !boss->IsWaiting()) { return; }

	//説得の途中などは出さない
	if (isBossAppearHold_) { return; }

	//ボス以外の敵が全員消え切るまで（倒れる・説得されて消える演出の途中）は出さない
	for (const EnemyBase* enemy : enemies)
	{
		if (enemy == nullptr || enemy == boss) { continue; }
		if (!enemy->IsDieEnd()) { return; }
	}

	//出現
	boss->AppearFromWait();
}

void EnemyManager::SetAllSummonHold(bool isHold)
{
	for (EnemyBase* enemy : enemies)
	{
		if (enemy) { enemy->SetSummonHold(isHold); }
	}
}

void EnemyManager::SetAllFinishFreeze(bool isStop)
{
	for (EnemyBase* enemy : enemies)
	{
		if (!enemy) { continue; }

		//止める：行動・アニメーションを止めてその場で固める
		if (isStop) { enemy->StartBreakFinished(); }
		//再開する
		else { enemy->EndBreakFinished(); }
	}
}

bool EnemyManager::IsAllDead(void)
{
	for (const EnemyBase* enemy : enemies)
	{
		//敵が生存している場合
		if (!enemy->IsDead())
		{
			return false;
		}
	}

	//生存している敵がいない場合
	return true;
}

bool EnemyManager::IsAllDieAnimEnd(void) const
{
	for (const EnemyBase* enemy : enemies)
	{
		//まだ消えていない敵がいる場合
		if (!enemy->IsDieEnd()) { return false; }
	}

	return true;
}

