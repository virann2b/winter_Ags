#pragma once
#include "../Common/CharacterBase/CharacterBase.h"
#include "../Skill/ElementDefine.h"

#include <vector>
#include <functional>

class SkillBase;
class WeakGlowShader;

class EnemyBase : public CharacterBase
{
public:

	//敵の種類
	enum class ENEMY_TYPE
	{
		None = -1,

		Chilbi,			//チルビー

		Chilbi_Boss,	//ボスチルビー

		Dragon,			//ドラゴン

		Max
	};

	//距離の種類
	enum class DISTANCE
	{
		None = -1,

		Near,		//近距離
		Middle,		//中距離
		Long,		//遠距離

		Out,		//範囲外	

		Max
	};


	// 敵がいない場合
	static constexpr int INVALID_ID = -1;

	//isFriend：お友達（味方）として生成するならtrue
	EnemyBase(const Vector3& initPos, bool isFriend = false);

	~EnemyBase()override = default;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;
	//銃専陽ダメージ処理
	void TakeGunDamege(int damage);


#pragma region 硬直関連

	// 硬直
	void Stun(float frame);
	// 弱点硬直
	void WeakStun(void);

	// 硬直中判定
	bool IsStunned(void) const { return isStunned_; }
	//　弱点硬直判定
	bool IsWeakStun(void) const { return isWeakStun_; }

	//硬直時間の残り割合
	float GetWeakStunRate(void) const;

	//弱点硬直を起こした
	ELEMENT GetWeakStunElement(void) const { return weakStunElement; }

	// 今の怯み値（確認用）
	float GetStagger(void) const { return stagger; }

#pragma endregion

	// 攻撃対象の座標を設定
	void SetTargetPos(const Vector3* targetPos) { this->targetPos = targetPos; }

	// 死亡アニメーションまで終わったか（画面から消えたか）
	bool IsDieEnd(void) const { return isDieEnd_; }

	// 敵の番号（EnemyManagerが生成時に振る。同じ番号は二度と使われない）
	int GetId(void) const { return id; }

	//頭上にUIを出す位置
	Vector3 GetUIPos(void) const { return trans.pos + Vector3::Yonly(uiOffsetY); }

	//ロックオンのマーカーを出す位置（体の中心からのずれ）
	Vector3 GetLockOnPos(void) const { return trans.pos + Vector3::Yonly(lockOnOffsetY); }

	//HITエフェクトの位置（攻撃してきた方向に hitEffectFront だけ前に出す。体の大きい敵用）
	Vector3 GetHitEffectPos(const Vector3& attackerPos) const
	{
		Vector3 dir = attackerPos - trans.pos;
		dir.y = 0.0f;
		if (dir != 0.0f) { dir.Normalize(); }
		return trans.pos + hitEffectPos + dir * hitEffectFront;
	}

	//HITエフェクトの大きさ（体の大きい敵は大きくする）
	float GetHitEffectScale(void) const { return hitEffectScale; }

	//一閃のカメラを離す倍率（見た目の大きさに合わせる）
	float GetFinishCamScale(void) const { return finishCamScale; }

	//必殺技を発動できるか
	bool IsBreakChance(void) const { return breakChanceCounter > 0.0f; }

	//受付終了
	void EndBreakChance(void) { breakChanceCounter = 0.0f; }

	//必殺技の開始（行動・アニメーションを止めてその場で固める）
	void StartBreakFinished(void) { isBreakFinished_ = true; isFinishHold_ = true; velocity = Vector3(); OnBreakFinished(); }
	//斬られた瞬間：アニメーションだけ動かす（のけぞり・死亡を見せる。行動はまだ止めたまま）
	void ReleaseFinishFreeze(void) { isBreakFinished_ = false; }
	//必殺技の終了（演出が終わったら行動再開）
	void EndBreakFinished(void) { isBreakFinished_ = false; isFinishHold_ = false; }

	//会話のときなどに、今の行動をやめて強制的に待機にする
	void ForceIdle(void);

	//指定した位置のほうを向く（水平のみ）
	void FaceToPos(const Vector3& pos);

	//シールドを持つ敵か
	bool HasShield(void) const { return shieldMax > 0.0f; }
	//シールドが残っているか（ダメージ軽減・弱点無効）
	bool IsShieldActive(void) const { return shield > 0.0f; }
	//シールドの残り（0～1）
	float GetShieldRate(void) const { return HasShield() ? shield / shieldMax : 0.0f; }
	//ブレイク後の復活までの進み具合（0～1）
	float GetShieldRegenRate(void) const { return 1.0f - shieldRegenCounter / SHIELD_REGEN_FRAME; }

	//お友達の召喚演出中は止める（true）・再開する（false）（一閃の停止とは別に持つ）
	void SetSummonHold(bool isHold) { isSummonHold_ = isHold; if (isHold) { velocity = Vector3(); } }

	//戦闘終了の演出：指定の位置・向きに置いて、待機のまま止める
	void StartVictoryPose(const Vector3& pos, const Quaternion& rot);

	//指定の位置・向きに置くだけ（止めない。ボス登場の演出で立ち位置をそろえる）
	void SetPose(const Vector3& pos, const Quaternion& rot);

	//出現演出中か（お友達の召喚が終わるのを待つ用）
	bool IsAppearing(void) const { return IsSpawning(); }

	//出番待ち中か（ボスなど、条件を満たすまで隠れている）
	bool IsWaiting(void) const { return isWaiting_; }
	//出番待ちにする（Initより前に呼ぶ。出現するまで隠して行動・当たり判定を止める）
	void SetWaiting(void) { isWaiting_ = true; }
	//出番待ちから出現させる（出現演出つき）
	void AppearFromWait(void);
	//必殺技の演出用に位置を移す（ステージ中心への移動・元の場所への復帰）
	void WarpTo(const Vector3& pos) { trans.pos = pos; }

	//必殺技のダメージを受ける
	void TakeFinishDamage(int damage);

#pragma region 説得

	//説得可能か
	bool CanRecruit(void) const;
	//説得成功
	void RecruitSuccess(void);
	//説得失敗：怯み値を全回復する
	void RecruitFail(void);
	//仲間になったか
	bool IsRecruited(void) const { return isRecruited_; }

	//敵の種類名（説得の会話・CSVの検索用）
	const std::string& GetEnemyName(void) const { return enemyName; }

	//ボスか（HPなどを画面の上に出す）
	bool IsBoss(void) const { return isBoss_; }
	//ボスの表示名
	const std::string& GetBossName(void) const { return bossName; }
	//ボスにする（表示名を一緒に設定）
	void SetBoss(const std::string& name) { isBoss_ = true; bossName = name; }

#pragma endregion

#pragma region お友達（味方として召喚されたとき）

	//お友達として生成されたか
	bool IsFriend(void) const { return isFriend_; }
	//お友達として召喚中か
	bool IsFriendActive(void) const { return isFriendActive_; }
	//HPが0になって消え終わったか
	bool IsFriendLost(void) const { return isFriend_ && IsDieEnd(); }

	//召喚：指定の位置に出現演出つきで現れる（hpが負なら満タン）
	void FriendAppear(const Vector3& pos, int hp);
	//取り消し：画面から隠して行動を止める
	void FriendHide(void);

	//スキルのMPを払う関数を設定（お友達はプレイヤーのMPを使う）
	void SetUseMpFunc(std::function<bool(int)> func) { useMpFunc = func; }

	//スキルを使うか（お友達のスキルをプレイヤーが止めるとき false）
	void SetSkillEnabled(bool isEnabled) { isSkillEnabled_ = isEnabled; }
	bool IsSkillEnabled(void) const { return isSkillEnabled_; }

	// 出現演出中か
	bool IsSpawning(void) const { return spawnCounter > 0.0f; }

#pragma endregion

#pragma region スキル名の表示

	//表示中のスキル名
	const std::string& GetSkillName(void) const { return skillNameText; }
	//スキル名を表示中か
	bool IsSkillNameShow(void) const { return skillNameCounter > 0.0f && !skillNameText.empty(); }
	//スキル名の濃さ（0.0～1.0。消える直前だけ薄くなる）
	float GetSkillNameAlpha(void) const
	{
		const float rate = skillNameCounter / SKILL_NAME_FADE_FRAME;
		return rate > 1.0f ? 1.0f : (rate < 0.0f ? 0.0f : rate);
	}

#pragma endregion

protected:

	//派生先で専用の状態へ
	virtual void OnBreakFinished(void) {}

	//この種類の敵を仲間にできるか
	//ボスなどの仲間にできない敵はfalseを返す
	virtual bool IsRecruitable(void) const { return true; }

	//必殺技・出現の演出中、仲間になった後は行動停止（ステートが止まる）
	bool IsActionStop(void) const override { return isFinishHold_ || isSummonHold_ || isVictoryHold_ || IsSpawning() || isRecruited_ || (isFriend_ && !isFriendActive_) || isWaiting_; }

	//敵の種類名を設定（派生先のLoadで呼ぶ）
	void SetEnemyName(const std::string& name) { enemyName = name; }
	//斬られるまではアニメーションも停止（その場で固まる）
	bool IsAnimeStop(void) const override { return isBreakFinished_ || isSummonHold_; }

#pragma region 定数

	// 無敵時間
	static constexpr float DEFAULT_INVINCIBLE_FRAME = 50.0f;

	// 攻撃クールタイム
	static constexpr float DEFAULT_ATTACK_COOLTIME = 120.0f;

	// 弱点硬直の時間
	static constexpr float WEAK_STUN_FRAME = 360.0f;

	// 弱点硬直中の被ダメージ倍率
	static constexpr float WEAK_DAMAGE_RATE = 1.5f;

	// 距離の区分
	static constexpr float NEAR_RANGE = 200.0f;
	static constexpr float MIDDLE_RANGE = 500.0f;
	static constexpr float LONG_RANGE = 900.0f;

	// 停止距離
	static constexpr float DEFAULT_STOP_RANGE = 200.0f;

	// 弱点の反動
	static constexpr float SHAKE_FRAME = 15.0f;		// 揺れる時間（フレーム）
	static constexpr float SHAKE_WIDTH = 20.0f;		// 最初の揺れ幅
	static constexpr float SHAKE_COUNT = 3.0f;		// 揺れる間の往復回数

	// 怯み値
	static constexpr float DEFAULT_STAGGER_MAX = 100.0f;	// 最大値

	// 体勢崩れ中は怯み値を削らない時間
	static constexpr float BREAK_GUARD_FRAME = 60.0f;

	// 体勢崩れのスロー
	static constexpr float BREAK_SLOW_SCALE = 0.1f;			// 速さ
	static constexpr unsigned short BREAK_SLOW_TIME = 60;	// 長さ

	// 怯み値が残っているときの反動の大きさ
	static constexpr float SMALL_SHAKE_RATE = 0.4f;

	//必殺技の入力受付時間（スロー時間と同じ）
	static constexpr float BREAK_CHANCE_FRAME = BREAK_SLOW_TIME;

	//当てた瞬間の強い光が消えるまでのフレーム数
	static constexpr float WEAK_GLOW_FLASH_FRAME = 20.0f;
	//弱点硬直中の光の強さ（基本）
	static constexpr float WEAK_GLOW_STUN_BASE = 0.35f;
	//弱点硬直中の明滅の幅
	static constexpr float WEAK_GLOW_STUN_PULSE = 0.15f;
	//弱点硬直中の明滅の速さ
	static constexpr float WEAK_GLOW_PULSE_SPEED = 0.15f;

	//出現演出の全体フレーム
	static constexpr float SPAWN_FRAME = 120.0f;
	//残りこのフレームでモデルを表示し始める
	static constexpr float SPAWN_SHOW_FRAME = 60.0f;

	//説得成功で消える演出の全体フレーム
	static constexpr float RECRUIT_VANISH_FRAME = 60.0f;
	//モデルを消すフレーム（残りのフレームで消える）
	static constexpr float RECRUIT_HIDE_FRAME = 20.0f;

	//死亡後に消えていく演出のフレーム
	static constexpr float DIE_DISSOLVE_FRAME = 60.0f;

	//待機状態の番号（各敵の STATE::Idle は0にそろえている）
	static constexpr int IDLE_STATE = 0;

	//シールドがある間のダメージ倍率
	static constexpr float SHIELD_DAMAGE_RATE = 0.3f;
	//弱点属性でシールドを削ったときの倍率
	static constexpr float SHIELD_WEAK_RATE = 2.0f;
	//シールドがブレイクしてから復活するまでのフレーム
	static constexpr float SHIELD_REGEN_FRAME = 800.0f;

#pragma endregion

#pragma region 変数

	// UIを出す高さ
	float uiOffsetY = 200.0f;

	//ロックオンのマーカーの高さ
	float lockOnOffsetY = 0.0f;

	//HITエフェクトを体の表面に出すために、攻撃側へ前に出す距離
	float hitEffectFront = 0.0f;

	//HITエフェクトの大きさ
	float hitEffectScale = 1.0f;

	//一閃のカメラを離す倍率（各敵のLoadで設定する。通常のチルビーが1）
	float finishCamScale = 1.0f;

	// カウント用攻撃クールタイム
	float attackCoolTime;

	//受付残り時間
	float breakChanceCounter = 0.0f;	
	//必殺技の演出中フラグ
	bool isBreakFinished_ = false;		
	//必殺技の演出が終わるまで行動を止めるか
	bool isFinishHold_ = false;

	//お友達の召喚演出で止まっているか
	bool isSummonHold_ = false;

	//戦闘終了の演出中で止めているか
	bool isVictoryHold_ = false;

	//最後に受けた攻撃属性
	ELEMENT lastHitElement = ELEMENT::None;

	// 弱点硬直を起こした属性
	ELEMENT weakStunElement = ELEMENT::None;

	//発光シェーダー
	WeakGlowShader* weakGlowShader = nullptr;
	//光らせる属性
	ELEMENT weakGlowElement = ELEMENT::None;

	//当てた瞬間の強い光
	float weakGlowFlash = 0.0f;

	//明滅用の時間
	float weakGlowTime = 0.0f;

	//死亡後演出カウンター
	float dieDissolveCounter = 0.0f;

	//シールド
	float shieldMax = 0.0f;				//最大値（0ならシールドなし）
	float shield = 0.0f;				//残り
	float shieldRegenCounter = 0.0f;	//復活までの残りフレーム


#pragma endregion

	// オブジェクト初期設定
	void SetupEnemyObject(int pushWeight);

	// 初期化
	virtual void EnemyInit(void) {}
	// 更新
	virtual void EnemyUpdate(void) {}
	// 描画
	virtual void EnemyDraw(void) {}

	// 被弾時
	virtual void OnHit(void) = 0;

	// 死亡時
	virtual void OnDie(void) = 0;

	// 硬直開始時
	virtual void OnStun(void) {}

	// 硬直させる時間
	float GetStunFrame(void) const { return stunFrame; }

	// 残り硬直時間
	float GetStunRemain(void) const { return stunRemain; }
	// 硬直時間減少
	void CountStun(float frame);
;
	//硬直終了
	void EndStun(void)
	{
		//弱点硬直が終わったら重さを元に戻す
		if (isWeakStun_) { SetPushWeight(normalPushWeight); }
		isStunned_ = false;
		isWeakStun_ = false;
	}

	//無敵中か
	bool IsInvincible(void) const { return invincibleCounter > 0.0f; }

	// 無敵開始
	void StartInvincible(float frame = DEFAULT_INVINCIBLE_FRAME) { invincibleCounter = frame; }

#pragma region シェーダー発光

	//発光シェーダーの生成
	void CreateWeakGlowShader(void);
	//弱点を突かれた時に光らせ始める
	void StartWeakGlow(ELEMENT element);
	//光の強さの更新
	void UpdateWeakGlow(void);
	//属性ごとの光の色
	static Vector3 GetElementGlowColor(ELEMENT element);

	//死亡アニメーション後、少しずつ消える演出を始める
	void StartDieDissolve(void);
	//HPが0になった瞬間の処理（当たり判定を消してから各敵の死亡処理へ）
	void StartDie(void);
	void UpdateDieDissolve(void);

	//シールドを削る（0になったらブレイク）
	void ReduceShield(float value);
	//ブレイク後のシールドの復活
	void UpdateShield(void);

#pragma endregion

	// 初期座標
	const Vector3& GetInitPos(void) const { return initPos; }

	// 死亡アニメーション終了時に呼ぶ（描画・当たり判定を消す）
	void DieEnd(void);

	//攻撃範囲外
	bool IsFar(float stopRange = DEFAULT_STOP_RANGE) const;

	//攻撃範囲
	bool IsNear(float stopRange = DEFAULT_STOP_RANGE) const;

	// プレイヤーへの単位ベクトル
	Vector3 GetDirectionToTarget(void) const;

	// 攻撃対象の方を向く（水平のみ）
	void FaceToTarget(void);

	//ヒットエフェクト位置設定
	void SetHitEffectPos(Vector3 setPos){ hitEffectPos = setPos; }


#pragma region スキル関連

	// 攻撃対象との距離の区分を取得
	DISTANCE GetTargetDistance(void) const;

	/// <summary>
	/// スキルを追加する（子アクターとして生成される）
	/// </summary>
	/// <param name="skill">スキル（SKILL_USER::Enemyで生成したもの）</param>
	/// <param name="minDistance">使える距離の下限</param>
	/// <param name="maxDistance">使える距離の上限</param>
	/// <param name="coolTime">使った後のクールタイム（フレーム）</param>
	void AddSkill(SkillBase* skill, DISTANCE minDistance, DISTANCE maxDistance, float coolTime);

	// 今の距離で使えるスキルからランダムに1つ選んで使う（使えたらtrue）
	bool TryUseSkill(void);

	// どれかのスキルが発動中か
	bool IsSkillActive(void) const;

	//スキル名を出して、撃つのを待っている間か
	bool IsSkillCasting(void) const { return castingSkill != nullptr; }

	/// <summary>
	/// 属性耐性テーブル読み込み
	/// </summary>
	/// <param name="enemyName">取得する敵の名前</param>
	void LoadResistTable(const std::string& enemyName);

	// 怯み値と最大HPをCSV（Stagger.csv）から読み込む（派生先のLoadで、InitStatus より前に呼ぶ）
	// 並び：怯み値の最大値, 最大HP
	void LoadStagger(const std::string& enemyName);


	/// <summary>
	/// 属性の弱点判定
	/// </summary>
	/// <param name="weakelememt">う</param>
	/// <returns></returns>
	bool IsWeak(ELEMENT element) const;

	//その場で止める（横の速さを0にする・落下はそのまま）
	void StopMove(void) { velocity.x = 0.0f; velocity.z = 0.0f; }

	//シールドを持たせる（ボスのEnemyInitで呼ぶ）
	void SetupShield(float max) { shieldMax = max; shield = max; shieldRegenCounter = 0.0f; }


#pragma endregion

private:


	// スキル枠
	struct SkillSlot
	{
		SkillBase* skill;		// スキル本体
		DISTANCE minDistance;	// 使える距離の下限
		DISTANCE maxDistance;	// 使える距離の上限
		float coolTime;			// クールタイム（フレーム）
		float coolCount;		// 残りクールタイム（フレーム）
	};
	//スキルスロット
	std::vector<SkillSlot> skillSlots;

	// 番号を振れるのはEnemyManagerだけ
	friend class EnemyManager;

#pragma region 変数

	//属性耐性テーブル
	ElementResistTable resistTable;

	//攻撃してきたコライダーごとに、最後に当たった通し番号を覚える
	std::unordered_map<const ColliderBase*, int> lastHitSerial;

	// 敵の番号
	int id = INVALID_ID;

	// 初期座標
	Vector3 initPos;

	// HITエフェクト調整位置
	Vector3 hitEffectPos;
	
	// 攻撃対象の座標
	const Vector3* targetPos = nullptr;

	// 死亡アニメーションフラグ
	bool isDieEnd_ = false;

	// 硬直中フラグ
	bool isStunned_ = false;

	//弱点硬直フラグ
	bool isWeakStun_ = false;
	//弱点硬直の前の押し出しの重さ（硬直が終わったら戻す）
	unsigned char normalPushWeight = 0;

	// 硬直させる時間
	float stunFrame = 0.0f;

	// 硬直の残り時間
	float stunRemain = 0.0f;

	// 反動の残り時間
	float shakeCounter = 0.0f;

	//出現演出の残りフレーム
	float spawnCounter = 0.0f;	
	//出現時の透明度
	float spawnAlpha = 1.0f;
	//出現時の発光の強さ
	float spawnGlow = 0.0f;		

	// 今の反動の大きさ
	float shakeRate = 1.0f;

	// 怯み値
	float stagger = DEFAULT_STAGGER_MAX;
	float staggerMax = DEFAULT_STAGGER_MAX;

	// 回復が始まるまでの残り時間
	float staggerWaitCounter = 0.0f;
	// 体勢崩れ中の残り時間（この間は怯み値を削らない）
	float breakCounter = 0.0f;

	// 出現エフェクトハンドル
	int spawnEffectHandle = -1;

	//敵の種類名
	std::string enemyName;
	//仲間に判定
	bool isRecruited_ = false;

	//お友達として生成されたか
	bool isFriend_ = false;
	//お友達として召喚中か
	bool isFriendActive_ = false;

	//出番待ち中か（ボスなど）
	bool isWaiting_ = false;

	//ボスか
	bool isBoss_ = false;
	//ボスの表示名
	std::string bossName;
	//スキルのMPを払う関数（お友達のみ。空なら払わない）
	std::function<bool(int)> useMpFunc;
	//スキルを使うか（false の間はスキルを使わない）
	bool isSkillEnabled_ = true;

	//スキル名を表示する時間（フレーム）
	static constexpr float SKILL_NAME_FRAME = 90.0f;
	//スキル名が消えるときに薄くなっていく時間（フレーム）
	static constexpr float SKILL_NAME_FADE_FRAME = 15.0f;
	//表示中のスキル名
	std::string skillNameText;
	//スキル名の残り表示フレーム
	float skillNameCounter = 0.0f;

	//スキル名を出してからスキルを撃つまでの時間（フレーム）
	static constexpr float SKILL_CAST_WAIT_FRAME = 40.0f;
	//発動待ちのスキル（nullptrなら待っていない）
	SkillSlot* castingSkill = nullptr;
	//発動までの残りフレーム
	float castWaitCounter = 0.0f;
	//消える演出の残りフレーム
	float recruitVanishCounter = 0.0f;

#pragma endregion


	// 初期読み込み
	void SubInit(void)override final;
	// 更新
	void SubUpdate(void)override final;
	// 描画
	void SubDraw(void)override final;

	// 怯み値を削る
	bool ReduceStagger(int damage);
	// 怯み値の回復
	void UpdateStagger(void);

	// 体勢崩れ
	void BreakStance(void);
	//崩れた時の共有処理
	void OnStaggerBreak(void);

	// 反動の更新
	void UpdateShake(void);

	// スキルのクールタイム更新
	void SkillCoolTimeUpdate(void);

	//発動待ちの更新
	void UpdateSkillCast(void);
	//選んだスキルを撃つ
	void FireSkill(SkillSlot& slot);

	// 硬直開始の共通処理
	void StartStun(float frame, bool isWeak);

	//弱点時のダメージ
	int WeakDamage(int damege) const;

	// 反動を開始する
	void StartShake(float rate = 1.0f) { shakeCounter = SHAKE_FRAME; shakeRate = rate; }

	// 出現開始
	void StartSpawn(void);
	// 出現演出の更新
	void UpdateSpawn(void);

	//スキル名の表示開始
	void ShowSkillName(const std::string& attackId);

	//説得成功で消える演出の更新
	void UpdateRecruitVanish(void);

	//光って消える演出を始める
	void StartVanish(void);

};

