#include "EnemyBase.h"

#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Effect/EffectManager.h"
#include "../../Manager/AttackParam/AttackParamManager.h"
#include "../../Manager/Hit/HitNotifier.h"

#include "../Common/Collider/ColliderBase.h"

#include "../Common/Shader/WeakGlowShader.h"

#include "../Skill/SkillBase.h"

#include <algorithm>
#include <cmath>

#include <DxLib.h>

EnemyBase::EnemyBase(const Vector3& initPos, bool isFriend)
	:
	CharacterBase("Data/Parameter/Enemy/"),
	initPos(initPos),
	attackCoolTime(0.0f)
{
	//お友達か（Loadでコライダーのタグなどを決める前に必要）
	isFriend_ = isFriend;

	//初期耐性
	resistTable.fill(ELEMENT_RESIST::Normal);
}

void EnemyBase::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{

	COLLIDER_TAG otherTag = other.GetTag();

	//お友達は敵の攻撃だけ、敵はプレイヤー側の攻撃だけ受ける
	const bool isAttack_ = isFriend_
		? (otherTag == COLLIDER_TAG::EnemyNormalAttack || otherTag == COLLIDER_TAG::EnemySkill)
		: (otherTag == COLLIDER_TAG::PlayerSword || otherTag == COLLIDER_TAG::PlayerLargeAttack ||
		   otherTag == COLLIDER_TAG::PlayerSkill || otherTag == COLLIDER_TAG::FriendNormalAttack);
	if (!isAttack_) { return; }

	//同じ攻撃は１回以上当たらない
	auto it = lastHitSerial.find(&other);
	if (it != lastHitSerial.end() && it->second == other.GetAttackSerial()) { return; }
	lastHitSerial[&other] = other.GetAttackSerial();

	//攻撃IDから攻撃の値を取得
	const AttackParam& param = AttackParamMng::GetIns().Find(other.GetAttackId());

	//当たったことの通知の準備
	HitEvent hitEvent;
	hitEvent.attackId = other.GetAttackId();
	hitEvent.param = &param;
	hitEvent.attackTag = otherTag;

	//剣などが実際に当たった点
	hitEvent.hitPos = (result.point != 0.0f) ? result.point : GetHitEffectPos(other.GetPos());
	//ヒットエフェクトの大きさ（体の大きさに合わせる）
	hitEvent.effectScale = hitEffectScale;
	hitEvent.isWeakHit_ = isWeakStun_;

	//シールド状態
	const bool isShield_ = IsShieldActive();

	//ダメージ処理
	int damage = WeakDamage(param.damage);
	if (isShield_)
	{
		damage = (int)std::round(damage * SHIELD_DAMAGE_RATE);
		ReduceShield(param.damage * (IsWeak(param.element) ? SHIELD_WEAK_RATE : 1.0f));
	}
	TakeDamage(damage);

	//無敵判定開始
	StartInvincible();

	//ノックバック（弱点硬直中は動かない）
	if (!IsDead() && !isWeakStun_) { StartKnockback(other.GetPos(), param.knockback_Pow); }

	// 最後に受けた攻撃の属性取得
	lastHitElement = param.element;

	//当たったことを知らせる（HIT SE・エフェクトは各オブザーバーが行う）
	hitEvent.isDead_ = IsDead();
	HitNotifier::GetIns().Notify(hitEvent);

	//お友達は怯み・弱点の処理をせず、倒れたら光って消える
	if (isFriend_)
	{
		if (IsDead()) { StartVanish(); }
		else { OnHit(); }
		return;
	}

	//攻撃被弾時の処理
	if (IsDead()) 
	{ StartDie(); }
	else
	{
		//弱点を突かれたら弱点硬直
		if (!isShield_ && IsWeak(param.element)) 
		{ 
			StartWeakGlow(param.element);
			WeakStun(); 
		}

		const bool isStagger =
			(breakCounter <= 0.0f) && ReduceStagger(param.stagger);


		//弱点硬直フラグ
		if (isWeakStun_)
		{
			//弱点硬直はそのまま、スローだけ
			if (isStagger) { OnStaggerBreak(); }
		}
		else if (isStagger)
		{
			//硬直を打ち切って体勢崩れ
			BreakStance();
		}
		else
		{
			//小さい反動だけ
			StartShake(SMALL_SHAKE_RATE);
		}
	}

	//攻撃反動
	if (!IsDead() && isWeakStun_) { StartShake(); }
}

void EnemyBase::Stun(float frame)
{
	//死亡中・すでに硬直中なら受け付けない
	if (IsDead() || isStunned_) { return; }

	StartStun(frame, false);
}

void EnemyBase::WeakStun(void)
{
	//死亡・すでに弱点を突かれている場合は受け付けない
	if (IsDead() || isWeakStun_) { return; }

	StartStun(WEAK_STUN_FRAME, true);

	//弱点硬直中は押されても動かない（元の重さは覚えておく）
	normalPushWeight = GetPushWeight();
	SetPushWeight(ColliderBase::PUSH_WEIGHT_IMMOVABLE);
	knockbackVel = Vector3();

	//弱点硬直時のダメージ音
	Snd::GetIns().Play("WeakPoint");

	//弱点硬直を起こした属性を保存
	weakStunElement = lastHitElement;
}

void EnemyBase::TakeGunDamege(int damage)
{
	// すでに倒れている敵には当てない
	if (IsDead()) { return; }

	//ダメージ処理
	TakeDamage(damage);

	// 倒したときだけ死亡処理
	if (IsDead()) { StartDie(); }
}

void EnemyBase::SetupEnemyObject(int pushWeight)
{
	// 動的オブジェクトとしての処理を有効
	SetDynamicFlg(true);

	// 重力を有効
	SetGravityFlg(true);

	// 押し出しによる重みを設定
	SetPushWeight(isFriend_ ? 50 : pushWeight);

	// 当たり判定による押し出しを有効
	SetPushFlg(true);

	// 当たり判定
	SetJudgeFlg(true);
}

void EnemyBase::DieEnd(void)
{
	isDieEnd_ = true;

	//画面から消す
	SetIsDraw(false);
	SetJudgeFlg(false);
}

bool EnemyBase::IsFar(float stopRange) const
{
	if (targetPos == nullptr) { return false; }

	return !IsNear(stopRange);
}

bool EnemyBase::IsNear(float stopRange) const
{
	if (targetPos == nullptr) { return false; }

	const float dx = targetPos->x - trans.pos.x;
	const float dz = targetPos->z - trans.pos.z;

	return std::sqrt(dx * dx + dz * dz) <= stopRange;
}

Vector3 EnemyBase::GetDirectionToTarget(void) const
{
	if (targetPos == nullptr) { return Vector3(); }

	const float dx = targetPos->x - trans.pos.x;
	const float dz = targetPos->z - trans.pos.z;
	const float len = std::sqrt(dx * dx + dz * dz);
	if (len <= 0.0001f) { return Vector3(); }

	return Vector3(dx / len, 0.0f, dz / len);
}

void EnemyBase::FaceToPos(const Vector3& pos)
{
	Vector3 dir = pos - trans.pos;
	dir.y = 0.0f;
	if (dir.LengthSq() > 0.000001f) { trans.SetRotation(Quaternion::FromRotationY(atan2f(dir.x, dir.z))); }
}

void EnemyBase::SetPose(const Vector3& pos, const Quaternion& rot)
{
	trans.pos = pos;
	trans.prevPos = pos;
	trans.SetRotation(rot);
	velocity = Vector3();
}

void EnemyBase::StartVictoryPose(const Vector3& pos, const Quaternion& rot)
{
	//指定の位置・向きに置く
	trans.pos = pos;
	trans.SetRotation(rot);
	velocity = Vector3();

	//待機状態にして（攻撃の判定なども消える）、そのまま止める
	ChangeState<int>(IDLE_STATE);
	isVictoryHold_ = true;
}

void EnemyBase::FaceToTarget(void)
{
	const Vector3 dir = GetDirectionToTarget();
	if (dir != 0.0f) { trans.SetRotation(Quaternion::FromRotationY(atan2f(dir.x, dir.z))); }
}

void EnemyBase::LoadResistTable(const std::string& enemyName)
{
	// その回のパラメータ
	std::string FileName = "ElementResist";

	// そのパラメータが存在するかどうか
	if (!IsParameterExist(FileName, enemyName)) { return; }
	
	//csvから値を取得
	const std::vector<float>& values = GetParameterArray(FileName, enemyName);

	//属性耐性テーブルに登録
	for (int i = 0; i < (int)ELEMENT::Max && i < (int)values.size(); ++i)
	{
		const int value = (int)values[i];

		//設定されていない場合はNormalを持たせる
		if (value < (int)ELEMENT_RESIST::Normal || value >= (int)ELEMENT_RESIST::Max)
		{
			resistTable[i] = ELEMENT_RESIST::Normal;
			continue;
		}

		resistTable[i] = static_cast<ELEMENT_RESIST>((int)values[i]);
	}
}

bool EnemyBase::IsWeak(ELEMENT element) const
{
	//属性なし
	if (element == ELEMENT::None || element == ELEMENT::Max)
	{
		return false;
	}

	//属性弱点を取得
	return resistTable[(int)element] == ELEMENT_RESIST::Weak;
}

void EnemyBase::SubInit(void)
{
	//弱点を突かれた時のリムライト
	CreateWeakGlowShader();
	weakGlowElement = ELEMENT::None;
	weakGlowFlash = 0.0f;
	weakGlowTime = 0.0f;

	//無敵時間リセット
	invincibleCounter = 0.0f;

	//攻撃クールタイム
	attackCoolTime = 0.0f;

	//弱点硬直
	isWeakStun_ = false;

	//必殺入力受付カウンター
	breakChanceCounter = 0.0f;

	//硬直
	isStunned_ = false;
	stunFrame = 0.0f;

	//死亡後演出カウンター
	dieDissolveCounter = 0.0f;

	//死亡終了フラグ
	isDieEnd_ = false;

	//敵専用初期化
	EnemyInit();

	//出現演出開始（お友達は召喚されるまで隠しておく）
	if (isFriend_) { FriendHide(); }
	else if (isWaiting_)
	{
		//出番待ちの敵は出現するまで隠しておく（当たり判定・重力も止める）
		SetIsDraw(false);
		SetJudgeFlg(false);
		SetGravityFlg(false);
		velocity = Vector3();
	}
	else { StartSpawn(); }
}


void EnemyBase::SubUpdate(void)
{
	//出現演出更新
	UpdateSpawn();

	//仲間になって消える演出の更新
	UpdateRecruitVanish();

	//死亡時の演出更新
	UpdateDieDissolve();

	//スキル名の表示時間の更新
	if (skillNameCounter > 0.0f) { skillNameCounter -= TimeScale::Get(); }

	//無敵時間の更新
	if (invincibleCounter > 0.0f)
	{ invincibleCounter -= TimeScale::Get(); }
	else 
	{ invincibleCounter = 0.0f; }

	//必殺技を受けていない間だけ行動の更新
	if (!IsActionStop())
	{
		//スキルのクールタイム更新
		SkillCoolTimeUpdate();

		//スキル名を出した後の発動待ち
		UpdateSkillCast();

		EnemyUpdate();

		//ブレイク後のシールドの復活
		UpdateShield();
	}

	//反動更新
	UpdateShake();

	//弱点の発光の更新
	UpdateWeakGlow();

	//怯み値の回復
	UpdateStagger();
}

#pragma region 弱点を突かれた時の発光

void EnemyBase::CreateWeakGlowShader(void)
{
	weakGlowShader = new WeakGlowShader(trans.model);
	CreateShader(weakGlowShader);
}

void EnemyBase::StartWeakGlow(ELEMENT element)
{
	weakGlowElement = element;

	//当てた瞬間は一番強く光る
	weakGlowFlash = 1.0f;
}

void EnemyBase::UpdateWeakGlow(void)
{
	if (weakGlowShader == nullptr) { return; }

	//死亡後に消えていく間は、進み具合をシェーダーに渡す
	if (dieDissolveCounter > 0.0f)
	{
		weakGlowShader->SetGlow(Vector3(), 0.0f);	//弱点の光は消す
		weakGlowShader->SetDissolve(1.0f - dieDissolveCounter / DIE_DISSOLVE_FRAME);
		return;
	}

	//仲間になって消えていく間は白く光らせながら透明にする（出現演出の逆）
	if (isRecruited_)
	{
		const float rate = (recruitVanishCounter - RECRUIT_HIDE_FRAME) / (RECRUIT_VANISH_FRAME - RECRUIT_HIDE_FRAME);
		const float alpha = std::clamp(rate, 0.0f, 1.0f);

		weakGlowShader->SetGlow(Vector3(1.0f, 1.0f, 1.0f), 1.0f - alpha);
		weakGlowShader->SetAlpha(alpha);
		return;
	}

	//当てた瞬間の強い光を少しずつ弱める
	if (weakGlowFlash > 0.0f)
	{
		weakGlowFlash -= TimeScale::Get() / WEAK_GLOW_FLASH_FRAME;
		if (weakGlowFlash < 0.0f) { weakGlowFlash = 0.0f; }
	}

	//弱点硬直中はゆっくり明滅させる
	float stunGlow = 0.0f;
	if (isWeakStun_ && !IsDead())
	{
		weakGlowTime += TimeScale::Get();
		stunGlow = WEAK_GLOW_STUN_BASE + WEAK_GLOW_STUN_PULSE * sinf(weakGlowTime * WEAK_GLOW_PULSE_SPEED);
	}
	else
	{
		weakGlowTime = 0.0f;
	}

	//強い方を採用（0なら通常の描画）
	const float strength = (std::max)(weakGlowFlash, stunGlow);
	weakGlowShader->SetGlow(GetElementGlowColor(weakGlowElement), strength);
}

Vector3 EnemyBase::GetElementGlowColor(ELEMENT element)
{
	switch (element)
	{
	case ELEMENT::Fire:		return Vector3(1.0f, 0.15f, 0.1f);	//火
	case ELEMENT::Wind:		return Vector3(0.2f, 1.0f, 0.3f);	//風
	case ELEMENT::Thunder:	return Vector3(1.0f, 0.9f, 0.1f);	//雷
	case ELEMENT::Ice:		return Vector3(0.4f, 0.85f, 1.0f);	//氷
	default:				return Vector3();				
	}
}

void EnemyBase::ReduceShield(float value)
{
	if (!IsShieldActive()) { return; }

	shield -= value;
	if (shield > 0.0f) { return; }

	//シールドブレイク
	shield = 0.0f;
	shieldRegenCounter = SHIELD_REGEN_FRAME;
	if (!IsDead()) { OnHit(); }
}

void EnemyBase::UpdateShield(void)
{
	if (!HasShield() || IsShieldActive()) { return; }

	//弱点硬直（怯み）中は回復しない
	if (isWeakStun_) { return; }

	shieldRegenCounter -= TimeScale::Get();
	if (shieldRegenCounter <= 0.0f)
	{
		//満タンで復活
		shieldRegenCounter = 0.0f;
		shield = shieldMax;
	}
}

void EnemyBase::ForceIdle(void)
{
	//攻撃の判定を消す（一閃で止めるときと同じ後始末）
	OnBreakFinished();

	//その場で止める
	velocity = Vector3();

	//待機状態へ（攻撃・怯みなどの途中でも抜ける）
	ChangeState<int>(IDLE_STATE);
}

void EnemyBase::StartDie(void)
{
	//HPが0になった瞬間に当たり判定を消す
	SetJudgeFlg(false);

	//床の判定もなくなるので、重力を切ってその場に止める
	SetGravityFlg(false);
	velocity = Vector3();

	//各敵の死亡処理
	OnDie();
}

void EnemyBase::StartDieDissolve(void)
{
	dieDissolveCounter = DIE_DISSOLVE_FRAME;

	//消えている間は当たらない
	SetJudgeFlg(false);

	//床の判定もなくなるので、重力を切ってその場に止める
	SetGravityFlg(false);
	velocity = Vector3();

	//消え始めたら影もなくす
	SetShadowHide(true);

	//撃破SE
	Snd::GetIns().Play("Enemy_Die");
}

void EnemyBase::UpdateDieDissolve(void)
{
	if (dieDissolveCounter <= 0.0f || isDieEnd_) { return; }

	dieDissolveCounter -= TimeScale::Get();

	//消え切ったら画面から消す
	if (dieDissolveCounter <= 0.0f)
	{
		dieDissolveCounter = 0.0f;
		DieEnd();
	}

}

#pragma endregion

void EnemyBase::SubDraw(void)
{
	EnemyDraw();
}

EnemyBase::DISTANCE EnemyBase::GetTargetDistance(void) const
{
	if (targetPos == nullptr) { return DISTANCE::Out; }

	const float dx = targetPos->x - trans.pos.x;
	const float dz = targetPos->z - trans.pos.z;
	const float dist = std::sqrt(dx * dx + dz * dz);

	if (dist <= NEAR_RANGE) { return DISTANCE::Near; }
	if (dist <= MIDDLE_RANGE) { return DISTANCE::Middle; }
	if (dist <= LONG_RANGE) { return DISTANCE::Long; }
	return DISTANCE::Out;
}

void EnemyBase::AddSkill(SkillBase* skill, DISTANCE minDistance, DISTANCE maxDistance, float coolTime)
{
	if (skill == nullptr) { return; }

	//子アクターとして登録（Loadもここで呼ばれる）
	AddChildActor(skill);

	skillSlots.push_back({ skill, minDistance, maxDistance, coolTime, 0.0f });
}

bool EnemyBase::TryUseSkill(void)
{
	//スキルを止められている（お友達のスキルをプレイヤーが止めた）なら使わない
	if (!isSkillEnabled_) { return false; }

	//攻撃対象がいない・すでにスキル発動中なら使わない
	if (targetPos == nullptr || IsSkillActive()) { return false; }

	const DISTANCE dist = GetTargetDistance();
	if (dist == DISTANCE::Out) { return false; }

	//今使えるスキルを集める
	std::vector<SkillSlot*> usable;
	for (SkillSlot& slot : skillSlots)
	{
		//クールタイム中
		if (slot.coolCount > 0.0f) { continue; }
		//距離が範囲外
		if ((int)dist < (int)slot.minDistance || (int)dist > (int)slot.maxDistance) { continue; }

		usable.push_back(&slot);
	}
	if (usable.empty()) { return false; }

	//ランダムに1つ選ぶ
	SkillSlot* use = usable[GetRand((int)usable.size() - 1)];

	//攻撃対象の方向を向いてから撃つ
	const Vector3 dir = GetDirectionToTarget();
	if (dir != 0.0f) { trans.SetRotation(Quaternion::FromRotationY(atan2f(dir.x, dir.z))); }

	//お友達のスキルはプレイヤーのMPを使う（足りなければ使わない）
	if (useMpFunc && !useMpFunc(use->skill->GetMpCost())) { return false; }

	//スキル名があるスキルは、名前を出してから少し待って撃つ
	const std::string& name = AttackParamMng::GetIns().GetSkillName(use->skill->GetAttackId());
	if (!name.empty())
	{
		ShowSkillName(use->skill->GetAttackId());
		castingSkill = use;
		castWaitCounter = SKILL_CAST_WAIT_FRAME;
		return true;
	}

	//スキル名が無いスキルはすぐ撃つ
	FireSkill(*use);
	return true;
}

void EnemyBase::FireSkill(SkillSlot& slot)
{
	//撃つ直前に攻撃対象の方向を向き直す
	const Vector3 dir = GetDirectionToTarget();
	if (dir != 0.0f) { trans.SetRotation(Quaternion::FromRotationY(atan2f(dir.x, dir.z))); }

	if (!slot.skill->Activate()) { return; }
	slot.coolCount = slot.coolTime;
}

void EnemyBase::UpdateSkillCast(void)
{
	if (castingSkill == nullptr) { return; }

	//倒されたら取り消し
	if (IsDead()) { castingSkill = nullptr; return; }

	castWaitCounter -= TimeScale::Get();
	if (castWaitCounter > 0.0f) { return; }

	FireSkill(*castingSkill);
	castingSkill = nullptr;
}

void EnemyBase::ShowSkillName(const std::string& attackId)
{
	const std::string& name = AttackParamMng::GetIns().GetSkillName(attackId);

	//スキル名が無いスキルは表示しない
	if (name.empty()) { return; }

	skillNameText = name;
	skillNameCounter = SKILL_NAME_FRAME;
}

bool EnemyBase::IsSkillActive(void) const
{
	//スキル名を出して発動を待っている間も使用中
	if (castingSkill != nullptr) { return true; }

	for (const SkillSlot& slot : skillSlots)
	{
		if (slot.skill->IsActive()) { return true; }
	}
	return false;
}

void EnemyBase::SkillCoolTimeUpdate(void)
{
	for (SkillSlot& slot : skillSlots)
	{
		if (slot.coolCount > 0.0f) { slot.coolCount -= TimeScale::Get(); }
		if (slot.coolCount < 0.0f) { slot.coolCount = 0.0f; }
	}
}

void EnemyBase::StartStun(float frame, bool isWeak)
{
	//硬直時間
	stunFrame = frame;
	//残り硬直時間
	stunRemain = frame;

	//敵ごとの硬直
	OnStun();

	isStunned_ = true;
	isWeakStun_ = isWeak;
}

int EnemyBase::WeakDamage(int damage) const
{
	//弱点硬直してない場合は何もしない
	if (!isWeakStun_) { return damage; }

	//ダメージ倍率
	return (int)std::round(damage * WEAK_DAMAGE_RATE);

}

void EnemyBase::StartSpawn(void)
{
	//出現演出カウントをリセット
	spawnCounter = SPAWN_FRAME;

	//出現した瞬間にターゲット
	FaceToTarget();

	//出現エフェクトを再生
	if (!Eff::GetIns().IsPlaying(spawnEffectHandle))
	{
		spawnEffectHandle = Eff::GetIns().Play(isFriend_ ? "FriendSpawn" : "EnemySpawn", trans.pos);
	}
}

void EnemyBase::UpdateSpawn(void)
{
	if (!IsSpawning()) { return; }

	//出現中に向き修正
	FaceToTarget();

	//残りフレームを減らす
	spawnCounter -= TimeScale::Get();
	if (spawnCounter < 0.0f) { spawnCounter = 0.0f; }
}

void EnemyBase::UpdateShake(void)
{

	//揺れていなければズレなし
	if (shakeCounter <= 0.0f)
	{
		shakeCounter = 0.0f;
		trans.drawOffset = Vector3();
		return;
	}

	shakeCounter -= TimeScale::Get();

	//経過の割合
	const float progress = 1.0f - (shakeCounter / SHAKE_FRAME);

	//揺れ幅はだんだん小さく
	const float width = SHAKE_WIDTH * shakeRate * (1.0f - progress);

	//左右に往復
	const float wave = sinf(progress * SHAKE_COUNT * DX_TWO_PI_F);

	//敵から見た右方向にずらす
	const Vector3 right = trans.VTrans(Vector3(1.0f, 0.0f, 0.0f));
	trans.drawOffset = right * (width * wave);

}

#pragma region 怯み値

bool EnemyBase::ReduceStagger(int damage)
{
	stagger -= (float)damage;
	if (stagger < 0.0f) { stagger = 0.0f; }
	return stagger <= 0.0f;
}

void EnemyBase::BreakStance(void)
{
	//のけぞり
	OnHit();

	//崩れた時の共通処理
	OnStaggerBreak();
}

void EnemyBase::OnStaggerBreak(void)
{
	//怯み値を最大に戻す
	breakCounter = BREAK_GUARD_FRAME;
	stagger = staggerMax;

	//受付開始
	breakChanceCounter = BREAK_CHANCE_FRAME;	
}

void EnemyBase::UpdateStagger(void)
{
	//体勢崩れの残り時間
	if (breakCounter > 0.0f) { breakCounter -= TimeScale::Get(); }
	//実時間で減らす
	if (breakChanceCounter > 0.0f) { breakChanceCounter -= 1.0f; }	

	if (stagger > staggerMax) { stagger = staggerMax; }
}

void EnemyBase::LoadStagger(const std::string& enemyName)
{
	//読み込むCSVのファイル名
	const std::string fileName = "Stagger";

	//書かれていなければ初期値のまま
	if (!IsParameterExist(fileName, enemyName)) { return; }

	//怯み値の最大値, 最大HP（書かれていない列は初期値のまま）
	const std::vector<float>& values = GetParameterArray(fileName, enemyName);
	if (values.size() >= 1) { staggerMax = values[0]; }
	if (values.size() >= 2) { MAX_HP = static_cast<int>(values[1]); }

	stagger = staggerMax;
}

#pragma endregion


void EnemyBase::CountStun(float frame)
{
	stunRemain -= frame;

	if (stunRemain < 0.0f) { stunRemain = 0.0f; }
}

float EnemyBase::GetWeakStunRate(void) const
{
	//弱点硬直でなければ0のまま
	if (!isWeakStun_ || stunFrame <= 0.0f) { return 0.0f; }

	//残り硬直時間の割合
	return stunRemain / stunFrame;
}

void EnemyBase::TakeFinishDamage(int damage)
{
	//ダメージ
	TakeDamage(damage);

	//ダメージ後の処理
	if (IsDead()) { StartDie(); }
	else
	{
		//のけぞり＋反動
		OnHit();
		StartShake();
	}
}

#pragma region 説得

bool EnemyBase::CanRecruit(void) const
{
	//仲間にできない種類（ボスなど）
	if (!IsRecruitable()) { return false; }

	if (IsDead() || isRecruited_ || IsSpawning()) { return false; }

	//HPが半分以下
	return status.hp * 2 <= status.maxHp;
}

void EnemyBase::RecruitSuccess(void)
{
	//死亡アニメーションなしで倒れた扱い
	status.hp = 0;

	//光って消える
	StartVanish();
}

void EnemyBase::StartVanish(void)
{
	//仲間フラグ
	isRecruited_ = true;

	//当たり判定・重力止める
	SetJudgeFlg(false);
	SetGravityFlg(false);
	velocity = Vector3();

	//光って消える演出開始
	recruitVanishCounter = RECRUIT_VANISH_FRAME;
	Eff::GetIns().Play(isFriend_ ? "FriendSpawn" : "EnemySpawn", trans.pos);
}

void EnemyBase::RecruitFail(void)
{
	//怯み値を全回復
	stagger = staggerMax;
	staggerWaitCounter = 0.0f;
}

void EnemyBase::UpdateRecruitVanish(void)
{
	if (!isRecruited_ || isDieEnd_) { return; }

	recruitVanishCounter -= TimeScale::Get();

	//演出が終わったら画面から消す
	if (recruitVanishCounter <= 0.0f)
	{
		recruitVanishCounter = 0.0f;
		DieEnd();
	}
}

#pragma endregion

#pragma region お友達

void EnemyBase::FriendAppear(const Vector3& pos, int hp)
{
	isFriendActive_ = true;

	//前に消えたときの状態を戻す
	isRecruited_ = false;
	isDieEnd_ = false;
	recruitVanishCounter = 0.0f;
	dieDissolveCounter = 0.0f;
	SetShadowHide(false);

	if (weakGlowShader) 
	{
		weakGlowShader->SetAlpha(1.0f);
		weakGlowShader->SetDissolve(0.0f);
	}

	//指定の位置に置く
	trans.pos = pos;
	velocity = Vector3();

	//初召喚の場合はHPはMAXの状態で、取り消した場合はそのHPを引き継ぐ
	status.hp = (hp < 0) ? status.maxHp : (std::min)(hp, status.maxHp);

	//表示・当たり判定・重力ON
	SetIsDraw(true);
	SetJudgeFlg(true);
	SetGravityFlg(true);

	//待機から始めて、出現演出（終わるまで行動しない）
	EnemyInit();
	StartSpawn();
}

void EnemyBase::AppearFromWait(void)
{
	if (!isWaiting_) { return; }
	isWaiting_ = false;

	//表示・当たり判定・重力ON
	SetIsDraw(true);
	SetJudgeFlg(true);
	SetGravityFlg(true);
	velocity = Vector3();

	//出現演出（終わるまで行動しない）
	StartSpawn();
}

void EnemyBase::FriendHide(void)
{
	isFriendActive_ = false;

	//画面から隠して当たり判定・重力も止める（隠れている間に落ち続けないように）
	SetIsDraw(false);
	SetJudgeFlg(false);
	SetGravityFlg(false);
	velocity = Vector3();
}

#pragma endregion
