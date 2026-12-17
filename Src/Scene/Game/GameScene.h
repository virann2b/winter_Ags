#pragma once

#include"../SceneBase.h"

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
	static constexpr int   CLEAR_FLASH_FRAME = 20;					// 鞘に収まった瞬間の白いフラッシュ
	static constexpr int   CLEAR_END_WAIT_FRAME = 90;				// 鞘に収まってからクリア画面へ移るまで
	static constexpr int   CLEAR_LETTERBOX_HEIGHT = 80;				// 上下の黒い帯の高さ
	static constexpr float   CLEAR_INPUT_WAIT_FRAME = 120.0f;		// 入力を受け付けない時間
	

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

	void CreateCamera(void)override;

	// 戦闘終了の演出（最後の敵を倒してからクリア画面へ移るまで）
	void UpdateClear(EnemyManager* enemyManager, Player* player);
	// 戦闘終了のカメラ（プレイヤーの正面から映す）
	void StartClearCamera(Player* player);

	// 開始時に敵の出現が見えるよう、プレイヤーとカメラを敵の方向へ向ける
	void FaceToEnemies(Player* player, EnemyManager* enemyManager);


};