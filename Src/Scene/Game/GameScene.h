#pragma once

#include"../SceneBase.h"
#include "../../Common/Vector3.h"

class Player;
class EnemyManager;
class EnemyBase;
class GameCamera;
class RecruitUI;
class PlayerOperationUI;
class LockOnUI;
class SkyBox;

class GameScene : public SceneBase
{
public:
	GameScene();
	~GameScene()override = default;

private:

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 初期化
	void SubPostInit(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// 描画（Actorより前）
	void SubPreDraw(void)override;

	// UI描画
	void SubUiDraw(void)override;

	//解放
	void SubPreRelease(void)override;

#pragma endregion

#pragma region 定数

	// ゲームオーバーまでの制限時間(秒)
	static constexpr float TIME_LIMIT_SEC = 120.0f;

	// 最後の敵を倒したときのスロー演出
	static constexpr float CLEAR_SLOW_SCALE = 0.2f;					// スロー中の時間倍率
	static constexpr unsigned short CLEAR_SLOW_CHANGE_TIME = 5;		// スローに入るのにかける時間（フレーム）

	// カメラ切り替え時の暗転
	static constexpr int BLACKOUT_HOLD_FRAME = 4;	// 真っ黒のままのフレーム数
	static constexpr int BLACKOUT_FADE_FRAME = 12;	// 明けるまでのフレーム数

	static constexpr int FRIEND_WEIGHT = 50;

	// 戦闘終了の演出（納刀）
	static constexpr int   CLEAR_SLOW_WAIT_FRAME = 45;				// 最後の敵を倒してからスローを見せる長さ（実フレーム）
	static constexpr float CLEAR_CAM_FRONT = 320.0f;				// プレイヤーの正面への距離
	static constexpr float CLEAR_CAM_SIDE = 80.0f;					// 横へのずらし
	static constexpr float CLEAR_CAM_HEIGHT = 110.0f;				// カメラの高さ
	static constexpr float CLEAR_LOOK_HEIGHT = 80.0f;				// プレイヤーのどの高さを見るか
	static constexpr float CLEAR_CAM_FOV = 45.0f;					// 視野角（度）

	// 戦闘終了の演出：プレイヤーを置く位置（XZ。高さは今のまま）と向き
	static constexpr float CLEAR_PLAYER_X = 0.0f;
	static constexpr float CLEAR_PLAYER_Z = 0.0f;
	static constexpr float CLEAR_PLAYER_DIR_DEG = 180.0f;			// 0度＝+Z方向を向く、180度＝-Z方向を向く
	static constexpr int   CLEAR_FLASH_FRAME = 20;					// 鞘に収まった瞬間の白いフラッシュ
	static constexpr int   CLEAR_END_WAIT_FRAME = 90;				// 鞘に収まってからクリア画面へ移るまで
	static constexpr int   CLEAR_LETTERBOX_HEIGHT = 80;				// 上下の黒い帯の高さ
	static constexpr float   CLEAR_INPUT_WAIT_FRAME = 120.0f;		// 入力を受け付けない時間

	// ボス登場の演出
	static constexpr float BOSS_CAM_FRONT = 650.0;					// ボスの正面（プレイヤー側）への距離
	static constexpr float BOSS_INTRO_PLAYER_DIST = 900.0f;			// 演出開始時にプレイヤーを置く、ボスの正面からの距離
	static constexpr float BOSS_CAM_HEIGHT = 80.0f;					// カメラの高さ
	static constexpr float BOSS_LOOK_HEIGHT = 200.0f;				// ボスのどの高さを見るか
	static constexpr float BOSS_CAM_FOV = 50.0f;					// 視野角
	static constexpr float BOSS_SPAWN_EFFECT_SCALE = 3.0f;			// 足元の召喚エフェクトの大きさ
	static constexpr int   BOSS_NAME_FRAME = 110;					// 名前を見せる時間
	static constexpr int   BOSS_NAME_FADE_FRAME = 15;				// 名前が浮かび上がるまで
	static constexpr int   BOSS_SHAKE_FRAME = 30;					// 画面が揺れる長さ
	static constexpr float BOSS_SHAKE_POWER = 20.0f;				// 揺れの大きさ
	static constexpr float BOSS_FOCUS_INTENSITY = 1.0f;				// 集中線の強さ
	static constexpr float BOSS_FOCUS_SPEED = 8.0f;					// 集中線の変化の速さ
	static constexpr float BOSS_FOCUS_LINE_COUNT = 60.0f;			// 集中線の本数

	// お友達を召喚したときに、少しカメラを寄せる
	static constexpr float SUMMON_CAM_PUSH_RATE = 0.35f;			// 今のカメラからお友達へ近づける割合（0～1）
	static constexpr int   SUMMON_CAM_BLEND_FRAME = 12;				// 寄る・戻るのにかけるフレーム
	static constexpr int   SUMMON_CAM_BACK_FRAME = 35;				// 寄ってから戻り始めるまで
	

#pragma endregion

	//カメラ
	GameCamera* gameCamera;

	//操作方法UI
	PlayerOperationUI* operationUI = nullptr;

	//ロックオンUI（銃を構えている間は隠す）
	LockOnUI* lockOnUI = nullptr;

	//ロックオン中の敵の番号
	int lockedEnemyId;

	// 経過時間(秒)
	float elapsedSec;

	// 経過時間(秒)
	float deadSlowCount;

	// 遷移済みフラグ
	bool isChanging;

	// クリア時のスロー演出を開始フラグ
	bool isClearSlow;

	//プレイヤーが死亡時のフラグ
	bool isDeadSlow;

	bool isClearInputReleased_;

	// 暗転の残りフレーム（0で暗転なし）
	int blackoutCounter;

	// 戦闘終了の演出の段階
	enum class CLEAR_STEP
	{
		None,		// 戦闘中
		Slow,		// 最後の敵を倒してスロー
		WaitDie,	// 敵が倒れて消え切るのを待つ
		Sheathe,	// 納刀中
		Sheathed,	// 鞘に収まった（「討伐完了」を見せる）
		End,		// クリア画面へ移った
	};
	CLEAR_STEP clearStep = CLEAR_STEP::None;

	// ボスが向く場所（ステージの中央。ボスはここを向いて、プレイヤーはボスの正面に置く）
	const Vector3 BOSS_INTRO_FACE_POS = Vector3(0.0f, 0.0f, 0.0f);

	// ボス登場の演出の段階
	enum class BOSS_STEP
	{
		None,		// まだボスが出ていない
		Appear,		// ボスが現れている（召喚の演出が終わるまで）
		Name,		// 集中線・揺れ・名前を見せる
		End,		// 演出が終わって戦闘中
	};
	BOSS_STEP bossStep = BOSS_STEP::None;
	// 段階ごとの経過フレーム
	int bossCounter = 0;
	// ボスを映すカメラの位置・注視点（揺れの基準）
	Vector3 bossCamPos;
	Vector3 bossLookPos;
	// 段階ごとの経過フレーム
	int clearCounter = 0;
	// 白いフラッシュの残りフレーム
	int flashCounter = 0;

	// 説得のUI（演出中も表示するため、UIManagerではなくここで描画する）
	RecruitUI* recruitUI;

	// スカイボックス
	SkyBox* skyBox = nullptr;

	// デバッグ：お友達の召喚キーを前のフレームで押していたか
	bool wasDebugSummonKey_ = false;

	// 前のフレームでお友達の召喚演出中だったか
	bool wasSummoning_ = false;

	// 召喚カメラの経過フレーム（-1は使っていない）
	int summonCamCounter = -1;
	// 召喚カメラを始める前のカメラ（戻る先）
	Vector3 summonCamOrigPos;
	Vector3 summonCamOrigLook;
	float summonCamOrigFov = 0.0f;

	void CreateCamera(void)override;

	// 戦闘終了の演出（最後の敵を倒してからクリア画面へ移るまで）
	void UpdateClear(EnemyManager* enemyManager, Player* player);
	// 戦闘終了のカメラ（プレイヤーの正面から映す）
	void StartClearCamera(Player* player);

	// 開始時に敵の出現が見えるよう、プレイヤーとカメラを敵の方向へ向ける
	void FaceToEnemies(Player* player, EnemyManager* enemyManager);

	// ボス登場の演出（ボスが出現してから戦闘に戻るまで）
	void UpdateBossIntro(EnemyManager* enemyManager, Player* player);
	// ボス登場の演出中か（操作・コマンドを止める）
	bool IsBossIntro(void) const { return bossStep == BOSS_STEP::Appear || bossStep == BOSS_STEP::Name; }
	// 演出中はプレイヤー・敵・お友達を止める（true）・再開する（false）
	void SetBossIntroHold(EnemyManager* enemyManager, Player* player, bool isHold);
	// ボスを下からあおるカメラ（offsetは揺れのずれ）
	void ApplyBossCamera(const Vector3& offset);

	// お友達を召喚した瞬間に、少しカメラを寄せる
	void StartSummonCamera(const EnemyBase* body);
	// 召喚カメラの更新（寄る → 戻る → 普段のカメラへ）
	void UpdateSummonCamera(void);


};