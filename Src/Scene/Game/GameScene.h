#pragma once

#include"../SceneBase.h"

class EnemyManager;
class EnemyBase;
class GameCamera;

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

	// 一閃中の集中線
	static constexpr float FOCUS_LINES_INTENSITY = 1.0f;	// 強さ
	static constexpr float FOCUS_LINES_SPEED = 1.0f;		// 変化の速さ
	static constexpr float FOCUS_LINES_COUNT = 60.0f;		// 本数

#pragma endregion

	GameCamera* gameCamera;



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

	void CreateCamera(void)override;


};