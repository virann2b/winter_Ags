#pragma once
#include "../Common/ActorBase/ActorBase.h"

#include "../../Manager/Image/ImageManager.h"
#include "../../Manager/Effect/EffectManager.h"

#include "ElementDefine.h"

class ColliderBase;

class SkillBase : public ActorBase
{
public:

	//発動条件の距離(敵.・友達のみ)
	enum class DISTANCE
	{
		None = -1,

		Short,		//短い

		Middle,		//中間

		Long,		//長い

		Max

	};

	//スキル使用者
	enum class SKILL_USER
	{
		None = -1,

		Player,			//プレイヤー

		PlayerFriend,	//お友達

		Enemy,			//敵

		Max
	};


	//スキルの名前
	enum class SKILL_NAME
	{
		None = -1,

		Fire,

		Max
	};

	SkillBase(const Transform& userTrans, SKILL_USER user);
	~SkillBase() override = default;

	/// <summary>
	/// スキルを発動する
	/// </summary>
	/// <returns>発動できたらtrue（すでに発動中ならfalse）</returns>
	bool Activate(void);

	//発動中かどうか
	bool IsActive(void) const { return step != STEP::None; }

	//スキル使用者の取得
	SKILL_USER GetUser(void) const { return user; }

	//消費MPの取得（プレイヤー・お友達のみ支払う。敵は支払わない）
	int GetMpCost(void) const { return mpCost; }

	//属性取得
	ELEMENT GetElement(void) const { return element; }

	// スキルアイコンのタグ
	std::string GetIconTag(void) const { return iconTag; }

	// 攻撃ID（AttackTableのID）
	const std::string& GetAttackId(void) const { return attackId; }

	//スキルを出す位置を設定（使う側の正面基準。ボスなど体の大きい敵用）
	void SetStartOffset(const Vector3& pos) { startOffset = pos; }

protected:

	enum class STEP
	{
		None = -1,	

		Start,		//スキル開始

		Active,		//発動中

		End,		//終了

		Max
	};

	//攻撃サイズ
	enum class SCALE
	{
		None = -1,

		Min,//小

		Normal,//中

		Big,//大

		Max
	};

#pragma region 派生先で書く処理

	//スキルの開始処理(位置合わせ・エフェクトなど）発動した瞬間に1回
	virtual void SkillStart(void) {}
	//スキル発動中の更新処理（移動など）毎フレーム
	virtual void SkillUpdate(void) {}
	//スキルの終了処理　終了時に1回
	virtual void SkillEnd(void) {}

#pragma endregion

	//スキル共有の初期設定（派生先のLoadで最初に呼ぶ）
	void SetUpSkillObject(void);

	//スキル用の球コライダーを追加（使用者に合わせてタグを自動で設定）
	//collRadius・element・damageを設定してから呼ぶ
	void AddSkillCollider(void);

	//発動中のスキルを途中で終了させる（命中時など）
	void Finish(void);

	//着弾処理
	void OnHitTarget(const ColliderBase& target);

	//このスキルが当たる相手かどうか
	bool IsTarget(COLLIDER_TAG otherTag) const;

#pragma region 定数

	//スキル使用発動位置(デフォルト）
	static constexpr float SKILL_OFFSET_POS_Y = -20.0f;
	static constexpr float SKILL_OFFSET_POS_Z = 100.0f;

#pragma endregion

	//スキルを出す位置（使う側の正面基準）
	Vector3 startOffset = Vector3(0.0f, SKILL_OFFSET_POS_Y, SKILL_OFFSET_POS_Z);

#pragma region 変数

	ELEMENT element;

	//スキル使用者
	SKILL_USER user;

	//スキルサイズ
	SCALE scale;
	//発動条件距離
	DISTANCE distance;
	//ステップ
	STEP step;

	// スキルアイコン
	std::string iconTag = "";

	std::string hitEffect;

	//スキルの進む向き
	Vector3 moveDir;

	//攻撃ID
	std::string attackId;

	//コライダー
	ColliderBase* SkillColl = nullptr;

	//------- 派生先のLoadで設定するパラメータ -------

	//消費MP
	int mpCost;

	//ダメージ量
	int damage;

	//攻撃範囲（当たり判定の球の半径）
	float collRadius;

	//移動の速さ（1フレームの移動量・動かないスキルは0）
	float moveSpeed;

	//スキルの生存時間（フレーム数）
	float skillAliveTime;

	//----------------------------------------------
	
	//スキルの経過時間（フレーム数）
	float skillAliveCount;

#pragma endregion

	//スキル使用者のトランスを参照
	const Transform& userTrans;

private:

	//ステップ管理（派生先では触らない）
	void SubUpdate(void) override;

	//当たった相手の体の中心（カプセルなら線分の真ん中）
	static Vector3 GetTargetFoot(const ColliderBase& target);
};
