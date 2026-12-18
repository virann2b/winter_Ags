#pragma once

#include "../Common/CharacterBase/CharacterBase.h"

#include <functional>

#include "../../Manager/Recruit/RecruitTalkManager.h"


#include "Wepon/Sword/Sword.h"

class Gun;
class RangeAttack;
class SkillBase;
class EnemyBase;

class Player : public CharacterBase
{
public:

	//武器切り替え用
	enum class  BATTLE_MODE
	{
		None = -1,

		Sword,	//剣
		Gun,	//銃

		Max
	};

	//アイテムの種類
	enum class ITEM_TYPE
	{
		HpPotion,	//回復薬（HP回復）
		MpPotion,	//魔力薬（MP回復）

		Max
	};

	Player();
	~Player()override = default;

	//アイテムを使う（使えたらtrue。所持数が0・回復するものが満タンなら使わない）
	bool UseItem(ITEM_TYPE type);
	//アイテムの所持数
	int GetItemCount(ITEM_TYPE type) const { return itemCounts[(int)type]; }
	//アイテムの表示名
	static const char* GetItemName(ITEM_TYPE type);
	//アイテムの回復量
	static int GetItemRecovery(ITEM_TYPE type);

	// 読み込み
	void Load(void)override;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;	
	// ロックオンしている敵の方向に向く
	void TargetDirection(const Vector3& targetPos);

	//ロックオン対象の番号を設定（GameSceneから毎フレーム設定。ロックオンしていなければ EnemyBase::INVALID_ID）
	void SetLockOnTarget(int enemyId) { lockOnEnemyId = enemyId; }

	//番号から敵を探す関数を設定
	void SetEnemyFinder(std::function< EnemyBase*(int)> finder) { findEnemy = finder; }

	//すべての敵を止める・再開する関数を設定
	void SetEnemyFreeze(std::function<void(bool)> freezer) { freezeAllEnemies = freezer; }

	//カメラ切り替え時の暗転を開始する関数を設定
	void SetBlackout(std::function<void(void)> func) { startBlackout = func; }

	//線がステージに当たるか調べる関数を設定（会話のカメラが壁の裏に入らないようにする）
	void SetStageLineCheck(std::function<bool(const Vector3&, const Vector3&, Vector3&)> func) { checkStageLine = func; }

	//説得に成功したときに呼ぶ関数を設定（お友達の一覧に追加する）
	void SetOnRecruited(std::function<void(const std::string&)> func) { onRecruited = func; }

	//お友達の召喚演出中は止める（true）・再開する（false）
	void SetSummonHold(bool isHold) { isSummonHold_ = isHold; if (isHold) { velocity = Vector3(); } }

	//指定の位置に置いて、指定の場所の方を向かせる（ボス登場の演出で立ち位置をそろえる）
	void SetPose(const Vector3& pos, const Vector3& lookPos);

	//戦闘終了の納刀を始められるか（一閃・説得の演出中でない）
	bool IsVictoryReady(void) const;
	//戦闘終了の納刀を始める（操作を止めて納刀のアニメーションを再生）
	void StartVictory(void);
	//納刀が終わったか（鞘に収まった瞬間）
	bool IsVictorySheathed(void) const;

	//銃を構えているか
	bool IsAiming(void) const;

	// スキルスロットの取得（読むだけ・空き枠はnullptr）
	const SkillBase* GetSkill(int slot) const;
	// スキルスロットの数
	static constexpr int GetSkillSlotMax(void) { return SKILL_SLOT_MAX; }
	// スキルのクールタイムの残り（0～1・0なら使える）UIで使う
	float GetSkillCoolRate(int slot) const;

	// 一閃の入力受付中か
	bool IsChance(void) const;

	// スキルメニューの開閉状態を取得
	bool IsSkillMenuOpen(void) const { return isSkillMenuOpen_; }

	//銃の情報取得
	const Gun& GetGun(void) const { return *gun; }

#pragma region 説得（UIからの参照用）

	//説得の段階
	enum class RECRUIT_STEP
	{
		None = -1,

		Mash,		//連打
		Talk,		//会話
		Vanish,		//成功：敵が消えるのを待つ
		Result,		//成功：ログを見せて決定ボタンを待つ

		Max
	};

	//説得の段階を取得
	RECRUIT_STEP GetRecruitStep(void) const { return recruitStep; }
	//連打ゲージの溜まり具合（0～1）
	float GetRecruitGaugeRate(void) const { return recruitGauge / RECRUIT_MASH_MAX; }
	//連打の残り時間の割合（1～0）
	float GetRecruitTimeRate(void) const { return 1.0f - recruitTimer / RECRUIT_MASH_TIME; }
	//今の質問（会話中でなければnullptr）
	const RecruitTalk* GetRecruitTalk(void) const;
	//選んでいる選択肢の番号（0～2）
	int GetRecruitChoice(void) const { return recruitChoice; }
	//「MPが足りない」を表示する間か
	bool IsRecruitMpShort(void) const { return recruitMpShortCounter > 0.0f; }
	//ロックオン中の敵を説得できるか（MP以外の条件。発動アイコンの表示用）
	bool CanRecruitLockOn(void) const;
	//説得成功のログを表示する間か（成功してから決定ボタンを押すまで）
	bool IsRecruitLog(void) const { return recruitStep == RECRUIT_STEP::Vanish || recruitStep == RECRUIT_STEP::Result; }
	//仲間になった敵の種類名（ログの表示用）
	const std::string& GetRecruitLogName(void) const { return recruitLogName; }

#pragma endregion

private:


	// 状態定義
	enum class STATE
	{
		None = -1,

		Idle,			//待機

		Move,			//移動

		Jump,			//ジャンプ

		Roll,			//回避

		Guard,			//ガード

		Hit,			//被ダメージ

		AttackNormal,	//通常攻撃
		AttackAir,		//空中攻撃
		AttackCharge,	//強攻撃

		Gun,			//銃

		BreakFinish,	//必殺技（一閃）

		Recruit,		//説得

		Max
	};

#pragma region アニメーション関係定義

	// アニメーションタイプ定義
	enum class ANIME_TYPE
	{
		None = -1,

		Idle,				//待機

		Run,				//移動

		Roll,				//回避

		Guard,				//ガード　

		Hit,				//被ダメージ

		JumpStart,			//ジャンプ開始
		JumpIdle,			//ジャンプ中
		JumpEnd,			//ジャンプ終了

		AttackNormal_1,		//通常攻撃1
		AttackNormal_2,		//通常攻撃2
		AttackNormal_3,		//通常攻撃3

		AttackAir_Start,	//空中攻撃開始
		AttackAir_End,		//空中攻撃終了

		AttackCharge_Start,	//強攻撃タメ開始
		AttackCharge_End,	//強攻撃タメ終了

		AttackCharge_1,
		AttackCharge_2,
		AttackCharge_3,

		Attack_Special_1,	//一閃用納刀

		Gun,				//銃構え

		Max
	};

	// アニメーション再生速度テーブル
	const float ANIME_SPEED_TABLE[(int)ANIME_TYPE::Max] =
	{
		1.0f,	// Idle

		0.8f,	// Run

		1.5f,   // Roll

		1.0f,	// Guard

		0.5f,	// Hit

		1.0f,	// JumpStart
		1.0f,	// JumpIdle
		1.0f,	// JumpEnd

		0.9f,	// AttackNormal_1
		0.9f,	// AttackNormal_2
		0.9f,	// AttackNormal_3

		1.0f,	// AttackAir_Start
		1.5f,	// AttackAir_End

		1.0f,	// AttackCharge_Start
		1.0f,	// AttackCharge_End

		1.3f,	//AttackCharge_1
		1.3f,	//AttackCharge_2
		1.3f,	//AttackCharge_3


		0.7f,	//Attack_Special_1

		1.5f,	// Gun

	};

	// アニメーションループ再生フラグテーブル
	const bool ANIME_LOOP_TABLE[(int)ANIME_TYPE::Max] =
	{
		true,	// Idle

		true,	// Run

		false,  // Roll

		false,	// Guard

		false,  // Hit

		false,  //JumpStart
		true,	//JumpIdle
		false,  //JumpEnd

		false,	// AttackNormal_1
		false,	// AttackNormal_2
		false,	// AttackNormal_3

		false,	// AttackCharge_Start
		false,	// AttackCharge_End

		false,	//AttackCharge_1
		false,	//AttackCharge_2
		false,	//AttackCharge_3

		false,	//Attack_Special_1

		false,	// Gun

	};

	// アニメーションパステーブル
	const char* ANIME_PATH_TABLE[(int)ANIME_TYPE::Max] =
	{
		"Data/Model/Player/Idle.mv1",	//Idle

		"Data/Model/Player/Run.mv1",	//Run

		"Data/Model/Player/Roll.mv1",	//Roll

		"Data/Model/Player/Guard.mv1",	//Guard

		"Data/Model/Player/Hit.mv1",	//Hit

		"Data/Model/Player/Jump_Start.mv1",		//JumpStart
		"Data/Model/Player/Jump_Idle.mv1",		//JumpIdle
		"Data/Model/Player/Jump_End.mv1",		//JumpEnd

		"Data/Model/Player/AttackNormal_1.mv1",	// AttackNormal_1
		"Data/Model/Player/AttackNormal_2.mv1",	// AttackNormal_2
		"Data/Model/Player/AttackNormal_3.mv1",	// AttackNormal_3

		"Data/Model/Player/AttackJump_1.mv1",	// AttackAir_Start
		"Data/Model/Player/AttackJump_2.mv1",	// AttackAir_End

		"Data/Model/Player/AttackCharge_1.mv1",	// AttackCharge_Start
		"Data/Model/Player/AttackCharge_2.mv1",	// AttackCharge_End

		"Data/Model/Player/ChargeAttack_Combo_1.mv1",	//AttackCharge_1
		"Data/Model/Player/ChargeAttack_Combo_2.mv1",	//AttackCharge_2
		"Data/Model/Player/ChargeAttack_Combo_3.mv1",	//AttackCharge_3

		"Data/Model/Player/SheathingSword.mv1",	//Attack_Special_1

		"Data/Model/Player/Gun.mv1",	//Gun

	};

#pragma endregion

#pragma region 定数

	//プレイヤーサイズ
	static constexpr float PLAYER_SCALE = 1.3f;

	//プレイヤーの中心のずれ調整
	const Vector3 PLAYER_CENTER_DIFF = { 0.0f, -82.775f, 0.0f };

	//移動加速度
	static constexpr float MOVE_ACCEL_POW = 15.0f;
	//ダッシュ速度倍率
	static constexpr float DASH_SPEED_RATE = 1.5f;
	//最大スタミナ
	static constexpr int  DASH_STAMINA_MAX = 300;

	//ジャンプ量
	static constexpr float JUMP_POW = 25.0f;

	//スキル枠の数
	static constexpr int SKILL_SLOT_MAX = 4;

	//スキルを撃った後のクールタイム
	static constexpr float SKILL_COOLTIME = 120.0f;

	//踏み込み時の最大移動速度
	static constexpr float ATTACK_STEP_ACCEL_MAX = 3.0f;

	//踏み込み判定距離
	static constexpr float ATTACK_STEP_STOP_DIST = 200.0f;

	//ガード時の最小ダメージ
	static constexpr int   GUARD_DAMAGE_MIN = 1;

	//ガードの消費MPコスト
	static constexpr int   GUARD_MP_COST = 3;

	//被弾後の無敵時間（フレーム）
	static constexpr float INVINCIBLE_FRAME = 60.0f;

	//ガード時のダメージ倍率
	static constexpr float GUARD_DAMAGE_RATE = 0.5f;	

	// 体勢崩れのスロー
	static constexpr float BREAK_SLOW_SCALE = 0.1f;			// 速さ
	static constexpr unsigned short BREAK_SLOW_TIME = 60;	// 長さ


#pragma region 必殺技（一閃)

	//一閃を始める位置
	static constexpr float FINISH_START_DIST = 600.0f;			//一閃を始める位置（敵からの距離）	
	static constexpr float FINISH_PASS_DIST = 400.0f;			//敵の背後に抜ける距離
	static constexpr int   FINISH_DAMAGE = 30;					//ダメージ
	static constexpr float FINISH_HITSTOP_SCALE = 0.1f;			//到着時のヒットストップの速さ
	static constexpr unsigned short FINISH_HITSTOP_TIME = 20;	//到着時のヒットストップの長さ
	static constexpr float FINISH_HIT_EFFECT_SCALE = 5.0f;		//一閃のヒットエフェクトの大きさ

	//一閃：プレイヤーが斬り込む向き（真上から見た角度。0度＝+Z方向、90度＝+X方向）
	//毎回同じ向きにして、立ち位置とカメラ（背景）を固定する
	static constexpr float FINISH_DIR_DEG = 0.0f;

	//一閃：背後に到着したときのカメラ（敵を手前に大きく、奥に残心のプレイヤー）
	//（距離・横・高さは敵の大きさの倍率を掛ける。大きい敵でも全身とプレイヤーが映るように）
	static constexpr float FINISH_HIT_CAM_BACK = 450.0f;		//敵の足元から手前（斬りに来た側）への距離
	static constexpr float FINISH_HIT_CAM_SIDE = 220.0f;		//横へのずれ（大きい敵の陰にプレイヤーが隠れないように）
	static constexpr float FINISH_HIT_CAM_HEIGHT = 160.0f;		//敵の足元からのカメラの高さ（低めにして見上げる）
	static constexpr float FINISH_HIT_LOOK_RATE = 0.45f;		//注視点：敵の中心からプレイヤーへどれだけ寄せるか（0＝敵、1＝プレイヤー）
	static constexpr float FINISH_HIT_CAM_FOV = 55.0f;			//視野角
	static constexpr float FINISH_BODY_RADIUS_BASE = 70.0f;		//通常のチルビーの体の半径（ヒットエフェクトの倍率から敵の横幅を出す）
	static constexpr float FINISH_HIT_CLEAR_RATE = 1.2f;		//プレイヤーへの視線を、敵の体からどれだけ余裕を持って外すか

	//一閃：構え中のカメラ（プレイヤーを敵側の斜め前から映す）
	static constexpr float FINISH_READY_CAM_FRONT = 300.0f;		//プレイヤーから前方への距離
	static constexpr float FINISH_READY_CAM_SIDE = 0.0f;		//横へのずらし
	static constexpr float FINISH_READY_CAM_HEIGHT = 80.0f;		//高さ
	static constexpr float FINISH_READY_LOOK_HEIGHT = 30.0f;	//プレイヤーのどの高さを見るか
	static constexpr float FINISH_READY_CAM_FOV = 50.0f;		//視野角（度）

	//一閃：カメラが元の位置に戻ったとみなす条件
	static constexpr float FINISH_RETURN_SETTLE_DIST = 1.0f;	//1フレームの移動量がこれ以下なら戻った
	static constexpr float FINISH_RETURN_MIN_FRAME = 10.0f;		//最低でも待つフレーム数
	static constexpr float FINISH_RETURN_MAX_FRAME = 90.0f;		//最大で待つフレーム数（保険）

	//一閃：移動中のカメラ
	static constexpr float FINISH_PASS_CAM_BACK = 550.0f;		//プレイヤーから後方への距離
	static constexpr float FINISH_PASS_CAM_SIDE = 260.0f;		//横へのずらし（プレイヤーが画面右に来る向き）
	static constexpr float FINISH_PASS_CAM_HEIGHT = 90.0f;		//高さ
	static constexpr float FINISH_PASS_LOOK_RATE = 0.8f;		//プレイヤー→敵のどのあたりを見るか
	static constexpr float FINISH_PASS_LOOK_HEIGHT = 180.0f;	//見る高さ
	static constexpr float FINISH_PASS_CAM_FOV = 65.0f;			//視野角（度）

	//一閃：演出を行う場所（ステージの中心）
	static constexpr float FINISH_ARENA_X = 0.0f;
	static constexpr float FINISH_ARENA_Z = 0.0f;
	//元の場所に戻すとき、ステージの外に出ないようにする範囲
	static constexpr float FINISH_STAGE_LIMIT = 9700.0f;

	//一閃：MP回復量
	static constexpr int  FINISH_MP_RECOVERY = 30.0f;


#pragma endregion

#pragma region 説得

	static constexpr int   RECRUIT_SKILL_SLOT = 1;			//説得に使うスキル枠（スキル2：Aボタンの位置）
	static constexpr int   RECRUIT_MP_COST = 20;			//消費MP
	static constexpr float RECRUIT_RANGE = 300.0f;			//説得できる距離
	static constexpr float RECRUIT_MASH_MAX = 15.0f;		//会話に進む連打数
	static constexpr float RECRUIT_MASH_DECAY = 0.04f;		//連打ゲージが1フレームで減る量
	static constexpr float RECRUIT_MASH_TIME = 300.0f;		//連打の制限時間（5秒）
	static constexpr int   RECRUIT_TALK_MAX = 2;			//質問の最大数
	static constexpr int   RECRUIT_NEED_CORRECT = 1;		//成功に必要な正解数（2問中）
	static constexpr float RECRUIT_COOL_TIME = 600.0f;		//失敗後に説得できない時間
	static constexpr float RECRUIT_MP_SHORT_FRAME = 90.0f;	//「MPが足りない」を表示する時間

	//説得中のカメラ
	static constexpr float RECRUIT_CAM_BACK = 300.0f;		//プレイヤーから後方への距離
	static constexpr float RECRUIT_CAM_SIDE = 150.0f;		//横へのずらし
	static constexpr float RECRUIT_CAM_HEIGHT = 150.0f;		//高さ
	static constexpr float RECRUIT_CAM_LOOK_RATE = 0.6f;	//プレイヤー→敵のどのあたりを見るか
	static constexpr float RECRUIT_CAM_LOOK_HEIGHT = 100.0f;//見る高さ
	static constexpr float RECRUIT_CAM_FOV = 60.0f;			//視野角（度）

	//説得：会話中のカメラ（敵の正面から敵だけを映す）
	static constexpr float RECRUIT_TALK_CAM_DIST_RATE = 2.0f;	//敵の大きさ（丸影の大きさ）×この倍率だけ離れる
	static constexpr float RECRUIT_TALK_CAM_HEIGHT = 150.0f;	//敵の足元からのカメラの高さ
	static constexpr float RECRUIT_TALK_LOOK_HEIGHT = 0.0f;		//敵の足元からの見る高さ（大きくすると敵が下に下がる）
	static constexpr float RECRUIT_TALK_CAM_FOV = 45.0f;		//視野角（度）
	static constexpr int   RECRUIT_TALK_CAM_TRY_MAX = 11;		//壁でふさがっていたときに試す向きの数（正面＋左右に5つずつ）
	static constexpr float RECRUIT_TALK_CAM_TRY_DEG = 30.0f;	//試す向きを何度ずつずらすか
	static constexpr float RECRUIT_TALK_CAM_WALL_MARGIN = 40.0f;//どこもふさがっていたとき、壁からどれだけ手前に置くか

#pragma endregion

#pragma region 空中攻撃

	//プレイヤーからの高さ
	static constexpr float AIR_CAM_HEIGHT = 600;
	//後ろへのずらし
	static constexpr float AIR_CAM_BACK = 150;
	//プレイヤーのどの高さを見るか
	static constexpr float AIR_CAM_LOOK_HEIGHT = 50;
	//視野角
	static constexpr float AIR_CAM_FOV = 60;
	//見下ろし位置へ移るフレーム数
	static constexpr float AIR_CAM_BLEND_FRAME = 10;

#pragma endregion



#pragma endregion

#pragma region 変数

	//剣
	Sword* sword;
	//銃
	Gun* gun;
	//範囲攻撃
	RangeAttack* rangeAttack;
	//スキル枠
	SkillBase* skillSlot[SKILL_SLOT_MAX];
	//スキル枠ごとのクールタイムの残り（0なら使える）
	float skillCoolCounter[SKILL_SLOT_MAX] = {};

	//ロックオン中の敵の番号
	int lockOnEnemyId;
	//番号から敵を探す関数
	std::function<EnemyBase*(int)> findEnemy;
	//すべての敵を止める・再開する関数
	std::function<void(bool)> freezeAllEnemies;
	//カメラ切り替え時の暗転を開始する関数ポインタ
	std::function<void(void)> startBlackout;
	//線がステージに当たるか調べる関数（引数：始点・終点・当たった位置）
	std::function<bool(const Vector3&, const Vector3&, Vector3&)> checkStageLine;
	//説得に成功したときに呼ぶ関数ポインタ（引数：敵の種類名）
	std::function<void(const std::string&)> onRecruited;

	//武器切り替え
	bool swordIsActive;

	//ジャンプ回数最大フラグ
	bool isMaxJump;

	//ロックオン中の敵の入力受付判定
	bool wasBreakChance_ = false;
	//スキルメニューの入力受付判定
	bool isSkillMenuOpen_ = false;

	//必殺技の対象の敵
	int finishEnemyId;
	// 一閃チャンス演出の再生ハンドル
	int breakChanceEffect = -1;   
	// 空中攻撃エフェクト再生ハンドル
	int airAttackEffect = -1;

	//一閃の開始点
	Vector3 finishStartPos;
	//一閃の到着点
	Vector3 finishTargetPos;
	//カメラが戻るのを待つ間の前フレームのカメラ座標
	Vector3 finishCamPrevPos;
	//カメラが戻るのを待った時間
	float finishReturnCounter;
	//一閃を受ける敵の元の位置（ステージ中心へ移す前）
	Vector3 finishEnemyOrigin;
	//一閃のためにステージ中心へ移しているか
	bool isFinishMoved_;

	//お友達の召喚演出で止まっているか
	bool isSummonHold_ = false;

	//戦闘終了の納刀中か（操作・ステートを止める）
	bool isVictory_ = false;

	//召喚演出中はステートとアニメを止める
	bool IsActionStop(void) const override { return isSummonHold_ || isVictory_; }
	bool IsAnimeStop(void) const override { return isSummonHold_; }

	//説得の対象の敵
	int recruitEnemyId = -1;
	//説得の段階
	RECRUIT_STEP recruitStep = RECRUIT_STEP::None;
	//連打ゲージ
	float recruitGauge = 0.0f;
	//連打の経過時間
	float recruitTimer = 0.0f;
	//今の質問の番号
	int recruitQuestion = 0;
	//選んでいる選択肢
	int recruitChoice = 0;
	//正解した数
	int recruitCorrect = 0;
	//今回聞く質問の番号（会話の一覧からランダムに選んだ順）
	std::vector<int> recruitOrder;
	//対象の敵の会話一覧
	const std::vector<RecruitTalk>* recruitTalks = nullptr;
	//失敗後に説得できない残り時間
	float recruitCoolTime = 0.0f;
	//「MPが足りない」の表示残り時間
	float recruitMpShortCounter = 0.0f;
	//仲間になった敵の種類名（ログの表示用）
	std::string recruitLogName;

#pragma endregion

#pragma region アイテム

	//回復量
	static constexpr int ITEM_HP_RECOVERY = 40;	//回復薬
	static constexpr int ITEM_MP_RECOVERY = 40;	//魔力薬

	//最初の所持数
	static constexpr int ITEM_HP_START = 3;		//回復薬
	static constexpr int ITEM_MP_START = 3;		//魔力薬

	//アイテムの所持数
	int itemCounts[(int)ITEM_TYPE::Max] = { ITEM_HP_START, ITEM_MP_START };

#pragma endregion

	// 初期化処理
	void SubInit(void)override 
	{
		// 待機状態に遷移
		ChangeState(STATE::Idle);
	}
	//更新
	void SubUpdate(void)override;
	//描画
	void SubDraw(void)override;

	//指定した枠のスキルを使う（ロックオン中は敵の方向を向く）
	void UseSkill(int slot);

	//ロックオン中の生存している敵を探す
	const EnemyBase* FindLockOnEnemy(void) const;

	//ロックオンしている敵に向く
	void FaceLockOnEnemy(void);

	//攻撃の踏み込み開始
	void AttackStepStart(void);
	//攻撃の踏み込み中の移動
	void AttackStepMove(void);

	//必殺技の入力チェック（敵が怯みチャンス中なら発動）
	void UpdateBreakFinishInput(void);
	//一閃、入力開始の検出
	void UpdateBreakChanceEffect(void);

	//一閃の後、ステージ中心から元の場所へ戻す
	void RestoreFinishPosition(void);

#pragma region 説得

	//説得の発動（条件を満たしていれば説得状態へ）
	void TryStartRecruit(void);
	//説得開始（敵を止める・描画を絞る・カメラ固定）
	void RecruitStart(void);
	//説得の更新（連打 → 会話 → 結果）
	void RecruitUpdate(void);
	//連打の更新
	void RecruitMashUpdate(void);
	//会話の更新
	void RecruitTalkUpdate(void);
	//会話の開始（敵だけを正面から映す）
	void RecruitTalkStart(void);
	//会話のカメラの位置を決める（壁でふさがっていたら角度をずらす）
	Vector3 FindTalkCameraPos(const Vector3& checkFrom, const Vector3& footPos, const Vector3& front, float dist) const;
	//説得成功
	void RecruitSuccess(void);
	//説得失敗
	void RecruitFail(void);
	//説得の後始末（途中で抜けた場合も）
	void RecruitRelease(void);
#pragma endregion

	// ステート切り替え時の処理
	void OnChangeState(int prevState, int nextState) override;

	// ステートに合わせた武器切り替え
	void ApplyWeaponState(STATE state);
	// 剣の位置・剣の判定・銃の表示をまとめて設定
	void SetWeapon(Sword::SWORD_POSITION pos, Sword::ACTIVE active, bool isGunActive);
	// 剣の判定ON/OFF
	void SwordJudge(bool isOn);



};