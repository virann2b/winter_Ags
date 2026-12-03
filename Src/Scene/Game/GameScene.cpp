#include "GameScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Manager/Camera/Game/GameCamera.h"

#include "../SceneManager.h"

#include "../Pause/PauseScene.h"

#include "../ActorUseDefine.h"

#include "../Common/PostEffect/CRTPostEffect/CRTPostEffect.h"

#include "../../Object/Common/DebugObject/BoxDebugObject.h"
#include "../../Object/Common/DebugObject/SphereDebugObject.h"
#include "../../Object/Common/DebugObject/CapsuleDebugObject.h"
#include "../../Object/Common/DebugObject/MeshDebugObject.h"

#include "../../Object/Player/Player.h"

#include "../../Object/Enemy/EnemyManager.h"
#include "../../Object/Enemy/EnemyBase.h"

#include "../../Object/Friend/FriendManager.h"
#include "../../Object/UI/Friend/FriendStatusUI.h"

#include "../../Object/Stage/Stage.h"

#include "../../Object/UI/UIManager.h"
#include "../../Object/UI/Player/PlayerStatusUI.h"
#include "../../Object/UI/Player/PlayerOperationUI.h"

#include "../../Object/UI/Gun/GunBulletUI.h"
#include "../../Object/UI/Player/RecruitUI.h"

#include "../../Object/UI/Enemy/EnemyStatusUI.h"
#include "../../Object/UI/Player/LockOnUI.h"


GameScene::GameScene()
	: SceneBase(),
	elapsedSec(0.0f),
	deadSlowCount(0.0f),
	isChanging(false),
	isClearSlow(false),
	isDeadSlow(false),
	gameCamera(nullptr),
	lockedEnemyId(EnemyBase::INVALID_ID),
	blackoutCounter(0),
	recruitUI(nullptr)
{
}

void GameScene::SubPostLoad(void)
{
	Snd::GetIns().ChangeScene("Game");

	//ステージ
	AddActor(new Stage);

	//敵
	AddActor(new EnemyManager);

	//お友達
	AddActor(new FriendManager);

	//プレイヤー
	AddActor(new Player);

	//UI
	AddActor(new UIManager);

}

void GameScene::SubPostInit(void)
{
	
	elapsedSec = 0.0f;
	deadSlowCount = 0.0f;

	isChanging = false;
	isClearSlow = false;
	lockedEnemyId = EnemyBase::INVALID_ID;
	blackoutCounter = 0;

	// 前のシーンのスローが残っていても通常速度から始める
	TimeScale::GetIns().ChangeDefaultTimeScale();

	Player* player = ActorSerch<Player>(actors);
	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);
	FriendManager* friendManager = ActorSerch<FriendManager>(actors);

	if (player && enemyManager)
	{
		enemyManager->SetTargetPos(&player->GetTrans().pos);

		// 番号から敵を探す関数をプレイヤーに渡す
		player->SetEnemyFinder([enemyManager](int id) { return enemyManager->FindEnemy(id); });

		// 必殺技の演出中にすべての敵を止める・再開する関数をプレイヤーに渡す
		// （召喚中のお友達も一緒に止める）
		player->SetEnemyFreeze([enemyManager, friendManager](bool isStop)
			{
				enemyManager->SetAllFinishFreeze(isStop);
				if (friendManager) { friendManager->SetAllFreeze(isStop); }
			});

		// カメラ切り替え時の暗転を開始する関数をプレイヤーに渡す
		player->SetBlackout([this]() { blackoutCounter = BLACKOUT_HOLD_FRAME + BLACKOUT_FADE_FRAME; });

		// 開始時に敵の出現が見えるよう、プレイヤーとカメラを敵の方向へ向ける
		FaceToEnemies(player, enemyManager);

		// お友達
		if (friendManager)
		{
			friendManager->SetPlayerPos(&player->GetTrans().pos);
			friendManager->SetEnemyManager(enemyManager);

			// プレイヤーがロックオン中の敵（フリーモード中はなし）
			friendManager->SetLockOnFinder([this]()
				{
					const bool isLock = gameCamera && gameCamera->GetMode() != GameCamera::Mode::Remote;
					return isLock ? lockedEnemyId : EnemyBase::INVALID_ID;
				});

			// お友達のスキルはプレイヤーのMPを使う
			friendManager->SetUseMp([player](int cost) { return player->UseMp(cost); });

			// 説得に成功したらお友達の一覧に追加
			player->SetOnRecruited([friendManager](const std::string& name) { friendManager->AddFriend(name); });

			// 敵はプレイヤーとお友達の近いほうを狙う
			enemyManager->SetFriendFinder([friendManager]() { return friendManager->GetActiveFriends(); });
		}
	}


#pragma region 描画

	UIManager* uiManager = ActorSerch<UIManager>(actors);


	if (uiManager && enemyManager)
	{
		//敵ステータス関連UI
		uiManager->AddUI(new EnemyStatusUI(enemyManager->GetEnemies()));

		//ロックオンUI（ロックオン中の敵にマーカーを表示）
		uiManager->AddUI(new LockOnUI([this, enemyManager]() -> const EnemyBase*
			{
				//フリーモード中はロックオンしていない
				if (gameCamera == nullptr || gameCamera->GetMode() == GameCamera::Mode::Remote) { return nullptr; }

				return enemyManager->FindEnemy(lockedEnemyId);
			}));
	}

	if (player && uiManager)
	{
		//操作方法UI
		uiManager->AddUI(new PlayerOperationUI(*player));

		//銃弾UI
		uiManager->AddUI(new GunBulletUI(*player));

		//プレイヤーステータス関連UI
		uiManager->AddUI(new PlayerStatusUI(player->GetStatus()));

		//お友達のHP
		if (FriendManager* friends = ActorSerch<FriendManager>(actors)) { uiManager->AddUI(new FriendStatusUI(*friends)); }
	}

	//説得のUI（演出中も表示するため、UIManagerには入れない）
	if (player && recruitUI == nullptr) { recruitUI = new RecruitUI(*player); }

#pragma endregion

}

void GameScene::SubPostUpdate(void)
{
	// 暗転を進める（スロー・ヒットストップに関係なく実フレームで進める）
	if (blackoutCounter > 0) { --blackoutCounter; }

#ifdef _DEBUG
	// デバッグ：1キーで1番目のお友達を召喚・取り消し（ポーズメニューができるまでの仮）
	const bool isDebugSummonKey_ = CheckHitKey(KEY_INPUT_1) != 0;
	if (isDebugSummonKey_ && !wasDebugSummonKey_)
	{
		if (FriendManager* friendManager = ActorSerch<FriendManager>(actors))
		{
			if (friendManager->IsSummoned(0)) { friendManager->Dismiss(0); }
			else { friendManager->Summon(0); }
		}
	}
	wasDebugSummonKey_ = isDebugSummonKey_;
#endif

	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);
	Player* player = ActorSerch<Player>(actors);


	// 敵が絶滅していない・プレイヤーが死亡していない場合のみ
	if(!enemyManager->IsAllDead() && !player->IsDead())
	{
		//ポーズ画面
		if (Input::GetIns().GetInfo(KEY_TYPE::End).down)
		{
			//お友達の召喚・取り消しができるように、お友達の管理を渡す
			SceneManager::GetIns().PushScene(std::make_unique<PauseScene>(ActorSerch<FriendManager>(actors)));
		}
	}


	//全ての絶滅判定
	if (enemyManager->IsAllDead())
	{
		// 最後の敵を倒した瞬間にスローにする
		if(!isClearSlow)
		{
			isClearSlow = true;
			TimeScale::GetIns().ChangeTimeScale(CLEAR_SLOW_SCALE, CLEAR_SLOW_CHANGE_TIME);
		}

		// 死亡アニメーションが終わって敵が消えたら、元の速さに戻してクリアへ
		if (enemyManager->IsAllDieAnimEnd() && !isChanging)
		{
			isChanging = true;
			TimeScale::GetIns().ChangeDefaultTimeScale();
			SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameClear);
		}
	}

	//プレイヤーが死亡した場合
	if (player->IsDead())
	{
		if (!isDeadSlow)
		{
			isDeadSlow = true;
			TimeScale::GetIns().ChangeTimeScale(CLEAR_SLOW_SCALE, CLEAR_SLOW_CHANGE_TIME);
		}

		deadSlowCount += 1.0f / 60.0f * TimeScale::Get();

		if (deadSlowCount >= 1.0f && !isChanging)
		{
			isChanging = true;
			TimeScale::GetIns().ChangeDefaultTimeScale();
			SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameOver);
		}

	}


	// 制限時間の更新
	if (!isChanging)
	{
		elapsedSec += 1.0f / 60.0f * TimeScale::Get();

		if (elapsedSec >= TIME_LIMIT_SEC)
		{
			isChanging = true;
			SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameOver);
			return;
		}
	}

	

	// ロックオン中の敵（このフレームの中だけで使う）
	const EnemyBase* lockedEnemy = enemyManager->FindEnemy(lockedEnemyId);

	// 銃モード中は、ロックオン中の敵の方向にプレイヤーを向ける
	if (gameCamera && gameCamera->IsGunMode() && lockedEnemy && !lockedEnemy->IsDead())
	{
		Player* player = ActorSerch<Player>(actors);
		if (player)
		{
			Vector3 dir = lockedEnemy->GetTrans().pos - player->GetTrans().pos;
			dir.y = 0.0f;   // 水平方向のみ
			if (dir.LengthSq() > 0.000001f) { player->TargetDirection(dir); }
		}
	}

	// ロックオン中に切り替えキーが押されたら、次に近い敵へ
	if (gameCamera && gameCamera->GetMode() != GameCamera::Mode::Remote &&
		Input::GetIns().GetInfo(KEY_TYPE::PlayerNextLockOn).down)
	{
		Player* player = ActorSerch<Player>(actors);

		if (player && enemyManager)
		{
			lockedEnemyId = enemyManager->GetNextNearestEnemyId(player->GetTrans().pos, lockedEnemyId);
			lockedEnemy = enemyManager->FindEnemy(lockedEnemyId);
		}
	}

	// ロックオン中の敵の番号をプレイヤーに伝える（スキル発動時の向き・銃の照準用）
	if (Player* player = ActorSerch<Player>(actors))
	{
		const bool isLock =
			gameCamera && gameCamera->GetMode() != GameCamera::Mode::Remote &&
			lockedEnemy && !lockedEnemy->IsDead();

		player->SetLockOnTarget(isLock ? lockedEnemyId : EnemyBase::INVALID_ID);

		// 構えているかをカメラに伝える（モードの切り替えはカメラが判断する）
		if (gameCamera) { gameCamera->SetAiming(player->IsAiming()); }
	}
}

void GameScene::SubUiDraw(void)
{
	DrawStringToHandle(0, 0, "ゲームシーンってやつ", 0xffffff, Font::GetIns().GetFont(FontKinds::Gokusyou32));

	int remain = (int)(TIME_LIMIT_SEC - elapsedSec);
	if (remain < 0) { remain = 0; }
	DrawFormatString(0, 50, 0xffffff, "残り %d:%02d", remain / 60, remain % 60);

#pragma region 操作デバッグ表示

	/*DrawString(0, 120, "操作：WASD・左スティック", 0xffffff);
	DrawString(0, 140, "ジャンプ：スペース・Aボタン【最大２回】", 0xffffff);
	DrawString(0, 160, "回避：Rキー・Bボタン", 0xffffff);
	DrawString(0, 180, "ロックオン：Eキー・右スティック押し込み", 0xffffff);
	DrawString(0, 200, "通常攻撃：左クリック・Xボタン", 0xffffff);
	DrawString(0, 220, "スキル：Shift + Qキー・LB + Y", 0xffffff);
	DrawString(0, 240, "【 銃モード 】構え：右クリック・LT　長押し(ロックオンしている時のみ)", 0xffffff);
	DrawString(0, 260, "【 銃モード 】発射：左クリック・RT (弾に当たり判定はないです）", 0xffffff);
	DrawString(0, 340, "強攻撃：Fキー ・ Yボタン　長押し【タメ】離すと【攻撃】", 0xffffff);
	DrawString(0, 360, "空中攻撃：ジャンプ２回目中に【 強攻撃 】　", 0xffffff);*/

#pragma endregion

	// 説得のUI
	if (recruitUI) { recruitUI->Draw(); }

	// カメラ切り替え時の暗転
	if (blackoutCounter > 0)
	{
		// 最初は真っ黒、残りがFADE_FRAME以下になったら少しずつ明ける
		const int alpha = (blackoutCounter > BLACKOUT_FADE_FRAME)
			? 255
			: 255 * blackoutCounter / BLACKOUT_FADE_FRAME;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}


void GameScene::SubPreRelease(void)
{
	//途中で抜けた場合も、描画の限定を解除する
	ActorBase::ClearDrawFocus();

	//スロー・ヒットストップ中に抜けた場合も、時間の速さを戻す
	TimeScale::GetIns().ChangeDefaultTimeScale();

	//説得のUIの解放
	if (recruitUI) { delete recruitUI; recruitUI = nullptr; }
}

void GameScene::FaceToEnemies(Player* player, EnemyManager* enemyManager)
{
	const std::vector<EnemyBase*>& enemies = enemyManager->GetEnemies();
	if (enemies.empty()) { return; }

	// 全ての敵の中心位置
	Vector3 center;
	for (const EnemyBase* enemy : enemies) { center += enemy->GetTrans().pos; }
	center = center * (1.0f / static_cast<float>(enemies.size()));

	// プレイヤーから見た敵の方向（水平のみ）
	Vector3 dir = center - player->GetTrans().pos;
	dir.y = 0.0f;
	if (dir.LengthSq() <= 0.000001f) { return; }

	// プレイヤーを敵の方へ向ける
	player->TargetDirection(dir);

	// カメラもプレイヤーの後ろから敵の方を見る角度にする
	if (gameCamera) { gameCamera->SetRemoteAngleY(atan2f(dir.x, dir.z)); }
}

void GameScene::CreateCamera(void)
{
	Player* player = ActorSerch<Player>(actors);
	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);

	auto* cam = new GameCamera(
		&player->GetTrans().pos,
		nullptr,
		Vector3::Zonly(-400),
		Vector3(0.0f, 150.0f, 0.0f),
		3.0f * (DX_PI_F / 180.0f),
		Vector3(Deg2Rad(15.0f),0.0f,0.0f),
		350.0f, 400.0f,
		80.0f * (DX_PI_F / 180.0f),
		true,							// フリーモードで開始
		KEY_TYPE::PlayerLockOn,			// ターゲットキー
		KEY_TYPE::PlayerGunMode			// 銃キー
		);

	gameCamera = cam;

	// 毎フレーム最寄りの敵を問い合わせる
	cam->SetFocusProvider([this, player, enemyManager](Vector3& out)
		{
			if (!enemyManager) { return false; }

			bool locking = gameCamera->GetMode() != GameCamera::Mode::Remote;
			const EnemyBase* locked = enemyManager->FindEnemy(lockedEnemyId);
			if (!locking || locked == nullptr || locked->IsDead())
			{
				lockedEnemyId = enemyManager->GetNearestEnemyId(player->GetTrans().pos);
				locked = enemyManager->FindEnemy(lockedEnemyId);
			}

			if (!locked) { return false; }
			out = locked->GetTrans().pos;
			return true;
		});

	camera = cam;

}