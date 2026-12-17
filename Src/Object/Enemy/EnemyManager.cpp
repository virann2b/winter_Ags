#include <algorithm>

#include "EnemyManager.h"

#include "Chilbi/Chilbi.h"
#include "Chilbi/Chilbi_2.h"
#include "Chilbi/Chilbi_Boss.h"
#include "Dragon/Dragon.h"



EnemyManager::EnemyManager()
{
}

void EnemyManager::Load(void)
{
	//’Êí‚Ì“Gi4‘Ìj
	CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi, Vector3(-900, 50, 1300));
	CreateEnemy(EnemyBase::ENEMY_TYPE::Dragon, Vector3(-300, 50, 1300));
	//CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi, Vector3(300, 50, 1300));
	//CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi_2, Vector3(900, 50, 1300));

	//ƒ{ƒX
	boss = CreateEnemy(EnemyBase::ENEMY_TYPE::Chilbi_Boss, Vector3(0, 50, 1300));
	if (boss) { boss->SetWaiting(); boss->SetBoss(BOSS_NAME); }

}

EnemyBase* EnemyManager::CreateEnemy(EnemyBase::ENEMY_TYPE type, const Vector3& pos)
{
	//Å‘å”‚ğ’´‚¦‚Ä‚Í¶¬‚µ‚È‚¢
	if (static_cast<int>(enemies.size()) >= ENEMY_MAX) { return nullptr; }

	EnemyBase* enemy = nullptr;

	switch (type)
	{
	case EnemyBase::ENEMY_TYPE::Chilbi:
	{
		enemy = new Chilbi(pos);
		break;
	}
	case EnemyBase::ENEMY_TYPE::Chilbi_2:
	{
		enemy = new Chilbi_2(pos);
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

	//”Ô†‚ğU‚é
	enemy->id = nextId++;

	//“G‚Ì¶¬
	AddChildActor(enemy);
	enemies.push_back(enemy);

	enemy->SetTargetPos(targetPos);
	return enemy;
}


const EnemyBase* EnemyManager::FindEnemy(int id) const
{
	//“G‚ª‚¢‚È‚¢ê‡‚Ínullptr
	if (id == EnemyBase::INVALID_ID) { return nullptr; }

	for (const EnemyBase* enemy : enemies)
	{
		//”Ô†‚Æ‡’v‚·‚é“G‚Ìæ“¾
		if (enemy && enemy->GetId() == id) { return enemy; }
	}

	return nullptr;
}

EnemyBase* EnemyManager::FindEnemy(int id)
{
	//“G‚ª‚¢‚È‚¢ê‡‚Ínullptr
	if (id == EnemyBase::INVALID_ID) { return nullptr; }

	for (EnemyBase* enemy : enemies)
	{
		//”Ô†‚Æ‡’v‚·‚é“G‚Ìæ“¾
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
		//“G‚ª€–SEo”Ô‘Ò‚¿‚Ìê‡‚ÍŸ‚Ö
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
	// ¶‘¶’†‚Ì“G‚ğW‚ß‚é
	std::vector<const EnemyBase*> alive;
	for (const EnemyBase* enemy : enemies)
	{
		if (!enemy->IsDead() && !enemy->IsWaiting()) { alive.push_back(enemy); }
	}
	
	if (alive.empty()) { return EnemyBase::INVALID_ID; }

	// ‹——£‚Ì‹ß‚¢‡‚É•À‚×‚é
	auto distSq = [&from](const EnemyBase* enemy)
	{
		Vector3 d = enemy->GetTrans().pos - from;
		return d.x * d.x + d.y * d.y + d.z * d.z;
	};

	std::sort(alive.begin(), alive.end(),
		[&distSq](const EnemyBase* a, const EnemyBase* b) { return distSq(a) < distSq(b); });

	// current ‚ÌŸ‚ğ•Ô‚·(ÅŒã‚È‚çæ“ª‚Ö–ß‚é)
	for (size_t i = 0; i < alive.size(); ++i)
	{
		if (alive[i]->GetId() == currentId) { return alive[(i + 1) % alive.size()]->GetId(); }
	}

	// current ‚ªŒ©‚Â‚©‚ç‚È‚¯‚ê‚ÎÅŠñ‚è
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
	//ƒ{ƒX‚ÌoŒ»”»’è
	UpdateBossAppear();

	if (targetPos == nullptr) { return; }

	//¢Š«’†‚Ì‚¨—F’B
	const std::vector<const EnemyBase*> friends = findFriends ? findFriends() : std::vector<const EnemyBase*>();

	//…•½‚Ì‹——£‚Ì2æ
	auto distSq = [](const Vector3& a, const Vector3& b)
	{
		const float dx = a.x - b.x;
		const float dz = a.z - b.z;
		return dx * dx + dz * dz;
	};

	for (EnemyBase* enemy : enemies)
	{
		if (enemy == nullptr || enemy->IsDead()) { continue; }

		//ƒvƒŒƒCƒ„[‚Æ‚¨—F’B‚Ì‚¤‚¿‹ß‚¢‚Ù‚¤‚ğ‘_‚¤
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

void EnemyManager::UpdateBossAppear(void)
{
	//ƒ{ƒX‚ª‚¢‚È‚¢E‚à‚¤oŒ»‚µ‚Ä‚¢‚é
	if (boss == nullptr || !boss->IsWaiting()) { return; }

	//à“¾‚Ì“r’†‚È‚Ç‚Ío‚³‚È‚¢
	if (isBossAppearHold_) { return; }

	//ƒ{ƒXˆÈŠO‚Ì“G‚ª‘SˆõÁ‚¦Ø‚é‚Ü‚Åi“|‚ê‚éEà“¾‚³‚ê‚ÄÁ‚¦‚é‰‰o‚Ì“r’†j‚Ío‚³‚È‚¢
	for (const EnemyBase* enemy : enemies)
	{
		if (enemy == nullptr || enemy == boss) { continue; }
		if (!enemy->IsDieEnd()) { return; }
	}

	//oŒ»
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

		//~‚ß‚éFs“®EƒAƒjƒ[ƒVƒ‡ƒ“‚ğ~‚ß‚Ä‚»‚Ìê‚ÅŒÅ‚ß‚é
		if (isStop) { enemy->StartBreakFinished(); }
		//ÄŠJ‚·‚é
		else { enemy->EndBreakFinished(); }
	}
}

bool EnemyManager::IsAllDead(void)
{
	for (const EnemyBase* enemy : enemies)
	{
		//“G‚ª¶‘¶‚µ‚Ä‚¢‚éê‡
		if (!enemy->IsDead())
		{
			return false;
		}
	}

	//¶‘¶‚µ‚Ä‚¢‚é“G‚ª‚¢‚È‚¢ê‡
	return true;
}

bool EnemyManager::IsAllDieAnimEnd(void) const
{
	for (const EnemyBase* enemy : enemies)
	{
		//‚Ü‚¾Á‚¦‚Ä‚¢‚È‚¢“G‚ª‚¢‚éê‡
		if (!enemy->IsDieEnd()) { return false; }
	}

	return true;
}

