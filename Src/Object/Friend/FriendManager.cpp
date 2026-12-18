#include "FriendManager.h"

#include <cmath>

#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/Sound/SoundManager.h"

#include "../Enemy/EnemyBase.h"
#include "../Enemy/EnemyManager.h"

#include "../Enemy/Chilbi/Chilbi.h"
#include "../Enemy/Dragon/Dragon.h"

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
	//枠ごとに、仲間にできる種類の数だけ作る
	for (int i = 0; i < BODY_MAX; ++i)
	{
		EnemyBase* chilbi = new Chilbi(Vector3(), true);
		AddChildActor(chilbi);
		bodies[i]["Chilbi"] = chilbi;

		EnemyBase* dragon = new Dragon(Vector3(), true);
		AddChildActor(dragon);
		bodies[i]["Dragon"] = dragon;
	}
}

EnemyBase* FriendManager::GetBody(int slot, const std::string& name) const
{
	if (slot < 0 || slot >= BODY_MAX) { return nullptr; }

	auto it = bodies[slot].find(name);
	return (it != bodies[slot].end()) ? it->second : nullptr;
}

EnemyBase* FriendManager::GetSlotBody(int slot) const
{
	//その枠にいるお友達の種類の体
	const int index = GetSlotFriend(slot);
	if (index < 0) { return nullptr; }

	return GetBody(slot, friends[index].name);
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
	if (slot < 0 || slot >= BODY_MAX) { return false; }
	if (index < 0 || index >= (int)friends.size() || playerPos == nullptr) { return false; }

	FriendData& data = friends[index];

	//いなくなったお友達は呼べない
	if (data.isLost_) { return false; }

	//すでにこの枠にいるなら何もしない
	if (data.body == slot) { return true; }

	//ほかの枠で召喚中なら呼べない
	if (data.body >= 0) { return false; }

	//お友達の種類の体（用意していない種類なら呼べない）
	EnemyBase* body = GetBody(slot, data.name);
	if (body == nullptr) { return false; }

	//枠に別のお友達がいれば戻してから呼ぶ（HPは引き継ぐ）
	ClearSlot(slot);

	//カメラから見て、プレイヤーの右前・左前に出す（どこで呼んでも画面に入るように。枠1は右、枠2は左）
	Vector3 camFront = Vector3(GetCameraFrontVector());
	camFront.y = 0.0f;
	if (camFront.LengthSq() <= 0.000001f) { camFront = Vector3(0.0f, 0.0f, 1.0f); }
	camFront.Normalize();
	const Vector3 camRight(camFront.z, 0.0f, -camFront.x);

	const float side = (slot == 0) ? SUMMON_SIDE : -SUMMON_SIDE;
	const Vector3 pos = *playerPos + camFront * SUMMON_FRONT + camRight * side;

	body->FriendAppear(pos, data.hp);
	data.body = slot;

	//召喚エフェクト
	const Vector3 footPos = body->GetTrans().pos + Vector3::Yonly(body->GetShadowFootY());
	const float effScale = body->GetShadowSize() / SPAWN_AREA_BASE_SIZE;
	Eff::GetIns().Play("SpawnArea", footPos, Vector3(), effScale);

	//召喚SE
	Snd::GetIns().Play("Summon");

	//出現が終わるまで、ほかの召喚中のお友達を止める
	summoningSlot = slot;
	for (int i = 0; i < BODY_MAX; ++i)
	{
		if (i == slot) { continue; }
		EnemyBase* other = GetSlotBody(i);
		if (other && other->IsFriendActive()) { other->SetSummonHold(true); }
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
	if (name == "Dragon") { return "ドラゴン"; }

	return name.c_str();
}

bool FriendManager::Dismiss(int index)
{
	if (!IsSummoned(index)) { return false; }

	FriendData& data = friends[index];
	EnemyBase* body = GetBody(data.body, data.name);

	//HPを引き継ぐために残してから隠す
	if (body)
	{
		data.hp = body->GetHp();
		body->FriendHide();
	}
	data.body = -1;
	return true;
}

bool FriendManager::IsSummoned(int index) const
{
	if (index < 0 || index >= (int)friends.size()) { return false; }
	return friends[index].body >= 0;
}

int FriendManager::GetFriendMaxHp(int index) const
{
	if (index < 0 || index >= (int)friends.size()) { return 0; }

	//お友達の種類の体の最大HP（どの枠の体も同じ種類なら同じ値なので、枠1の体を見る）
	const EnemyBase* body = GetBody(0, friends[index].name);
	return body ? body->GetStatus().maxHp : 0;
}

std::vector<const EnemyBase*> FriendManager::GetActiveFriends(void) const
{
	std::vector<const EnemyBase*> active;
	for (const FriendData& data : friends)
	{
		if (data.body < 0) { continue; }

		const EnemyBase* body = GetBody(data.body, data.name);
		//消えていく途中は狙われない
		if (body && !body->IsDead()) { active.push_back(body); }
	}
	return active;
}

void FriendManager::SetAllFreeze(bool isStop)
{
	for (int slot = 0; slot < BODY_MAX; ++slot)
	{
		for (auto& pair : bodies[slot])
		{
			EnemyBase* body = pair.second;
			if (body == nullptr || !body->IsFriendActive()) { continue; }

			if (isStop) { body->StartBreakFinished(); }
			else { body->EndBreakFinished(); }
		}
	}
}

void FriendManager::PlaceBehindPlayer(const Transform& playerTrans)
{
	//プレイヤーの正面の向き（水平）
	Vector3 front = playerTrans.rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f));
	front.y = 0.0f;
	if (front.LengthSq() <= 0.000001f) { front = Vector3(0.0f, 0.0f, 1.0f); }
	front.Normalize();
	const Vector3 right(front.z, 0.0f, -front.x);

	//お友達もプレイヤーと同じ向き（ボスの方）を向かせる
	const Quaternion rot = Quaternion::FromRotationY(atan2f(front.x, front.z));

	for (int slot = 0; slot < BODY_MAX; ++slot)
	{
		//召喚中で、消えていく途中でないお友達だけ
		EnemyBase* body = GetSlotBody(slot);
		if (body == nullptr || !body->IsFriendActive() || body->IsDead()) { continue; }

		//プレイヤーの後ろ（枠1は右後ろ、枠2は左後ろ）
		const float side = (slot == 0) ? VICTORY_SIDE : -VICTORY_SIDE;
		body->SetPose(playerTrans.pos - front * VICTORY_BACK + right * side, rot);
	}
}

void FriendManager::StartVictoryPose(const Transform& playerTrans)
{
	//プレイヤーの正面の向き（水平）
	Vector3 front = playerTrans.rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f));
	front.y = 0.0f;
	if (front.LengthSq() <= 0.000001f) { front = Vector3(0.0f, 0.0f, 1.0f); }
	front.Normalize();
	const Vector3 right(front.z, 0.0f, -front.x);

	//お友達もプレイヤーと同じ向き（カメラの方）を向かせる
	const Quaternion rot = Quaternion::FromRotationY(atan2f(front.x, front.z));

	for (int slot = 0; slot < BODY_MAX; ++slot)
	{
		//召喚中で、消えていく途中でないお友達だけ
		EnemyBase* body = GetSlotBody(slot);
		if (body == nullptr || !body->IsFriendActive() || body->IsDead()) { continue; }

		//プレイヤーの後ろ（枠1は右後ろ、枠2は左後ろ）
		const float side = (slot == 0) ? VICTORY_SIDE : -VICTORY_SIDE;
		const Vector3 pos = playerTrans.pos - front * VICTORY_BACK + right * side;

		body->StartVictoryPose(pos, rot);
	}
}

void FriendManager::ToggleSkillEnabled(int slot)
{
	if (slot < 0 || slot >= BODY_MAX) { return; }

	isSkillEnabled_[slot] = !isSkillEnabled_[slot];

	//その枠の体すべてに反映（あとで別のお友達を呼んでも同じ設定になる）
	for (auto& pair : bodies[slot])
	{
		if (pair.second) { pair.second->SetSkillEnabled(isSkillEnabled_[slot]); }
	}
}

bool FriendManager::IsSkillEnabled(int slot) const
{
	if (slot < 0 || slot >= BODY_MAX) { return false; }
	return isSkillEnabled_[slot];
}

void FriendManager::SetUseMp(std::function<bool(int)> func)
{
	for (int slot = 0; slot < BODY_MAX; ++slot)
	{
		for (auto& pair : bodies[slot])
		{
			if (pair.second) { pair.second->SetUseMpFunc(func); }
		}
	}
}

void FriendManager::SubUpdate(void)
{
	//召喚したお友達の出現演出が終わったら、ほかのお友達を再開
	if (summoningSlot >= 0)
	{
		const EnemyBase* summoning = GetSlotBody(summoningSlot);
		if (summoning == nullptr || !summoning->IsAppearing())
		{
			summoningSlot = -1;
			for (int slot = 0; slot < BODY_MAX; ++slot)
			{
				for (auto& pair : bodies[slot])
				{
					if (pair.second) { pair.second->SetSummonHold(false); }
				}
			}
		}
	}

	for (FriendData& data : friends)
	{
		if (data.body < 0) { continue; }

		EnemyBase* body = GetBody(data.body, data.name);
		if (body == nullptr) { data.body = -1; continue; }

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
