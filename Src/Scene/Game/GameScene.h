#pragma once

#include"../SceneBase.h"

class Player;
class EnemyManager;
class EnemyBase;
class GameCamera;
class RecruitUI;
class PlayerOperationUI;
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

#pragma endregion

	//カメラ
	GameCamera* gameCamera;

	//操作方法UI
	PlayerOperationUI* operationUI = nullptr;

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

	// 暗転の残りフレーム（0で暗転なし）
	int blackoutCounter;

	// 説得のUI（演出中も表示するため、UIManagerではなくここで描画する）
	RecruitUI* recruitUI;

	// スカイボックス
	SkyBox* skyBox = nullptr;

	// デバッグ：お友達の召喚キーを前のフレームで押していたか
	bool wasDebugSummonKey_ = false;

	// 前のフレームでお友達の召喚演出中だったか
	bool wasSummoning_ = false;

	void CreateCamera(void)override;

	// 開始時に敵の出現が見えるよう、プレイヤーとカメラを敵の方向へ向ける
	void FaceToEnemies(Player* player, EnemyManager* enemyManager);


};