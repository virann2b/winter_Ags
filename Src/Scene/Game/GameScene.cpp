#include "GameScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"
#include "../../Manager/Hit/HitNotifier.h"
#include "../../Manager/Hit/HitObservers.h"

#include "../../Manager/Camera/Game/GameCamera.h"

#include "../SceneManager.h"

#include "../Pause/PauseScene.h"
#include "../Command/CommandScene.h"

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
#include "../../Object/Stage/SkyBox.h"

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

	//攻撃が当たったときの演出係（オブザーバー）を登録
	HitNotifier::GetIns().ClearObservers();
	HitNotifier::GetIns().AddObserver(std::make_unique<HitSoundObserver>());
	HitNotifier::GetIns().AddObserver(std::make_unique<HitEffectObserver>());
	Snd::GetIns().AddScene("All");
	// スカイボックス
	skyBox = new SkyBox();
	skyBox->Load();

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

	//マウスの固定
	Input::GetIns().SetMouseFixed(true);

	Player* player = ActorSerch<Player>(actors);
	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);
	FriendManager* friendManager = ActorSerch<FriendManager>(actors);

	Snd::GetIns().Play("GameBgm");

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
	// 空の雲を流す
	if (skyBox) { skyBox->Update(); }

	// 暗転を進める（スロー・ヒットストップに関係なく実フレームで進める）
	if (blackoutCounter > 0) { --blackoutCounter; }


	// お友達の召喚演出中は、召喚したお友達以外（プレイヤー・敵）を止める
	if (FriendManager* friendManager = ActorSerch<FriendManager>(actors))
	{
		const bool isSummoning_ = friendManager->IsSummoning();
		if (isSummoning_ != wasSummoning_)
		{
			if (EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors)) { enemyManager->SetAllSummonHold(isSummoning_); }
			if (Player* player = ActorSerch<Player>(actors)) { player->SetSummonHold(isSummoning_); }
			wasSummoning_ = isSummoning_;
		}
	}

	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);
	Player* player = ActorSerch<Player>(actors);


	// 敵が絶滅していない・プレイヤーが死亡していない場合のみ
	if(!enemyManager->IsAllDead() && !player->IsDead())
	{
		//ポーズ画面（ゲームに戻る・操作説明・ゲーム終了）
		if (Input::GetIns().GetInfo(KEY_TYPE::End).down)
		{
			SceneManager::GetIns().PushScene(std::make_unique<PauseScene>());
		}
		//コマンド（召喚・アイテム)
		else if (Input::GetIns().GetInfo(KEY_TYPE::GameCommand).down)
		{
			//BGM一時停止
			Snd::GetIns().Pause(true);
			Snd::GetIns().Play("GameCommand_Open");
			SceneManager::GetIns().PushScene(std::make_unique<CommandScene>(ActorSerch<FriendManager>(actors), player));
		}
		//上：アイテム / 下：お友達召喚
		else if (player->GetRecruitStep() == Player::RECRUIT_STEP::None &&
			(Input::GetIns().GetInfo(KEY_TYPE::ItemKey).down || Input::GetIns().GetInfo(KEY_TYPE::SummonKey).down))
		{
			const CommandScene::OPEN_TYPE openType = Input::GetIns().GetInfo(KEY_TYPE::ItemKey).down ?
				CommandScene::OPEN_TYPE::Item : CommandScene::OPEN_TYPE::Summon;

			//BGMは止めずに、効果音だけ一時停止する
			Snd::GetIns().Pause(true);
			Snd::GetIns().Play("GameCommand_Open");
			SceneManager::GetIns().PushScene(std::make_unique<CommandScene>(ActorSerch<FriendManager>(actors), player, openType));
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

void GameScene::SubPreDraw(void)
{
	// 空は一番最初に描く（深度は最奥なので他の物がすべて手前に来る）
	if (skyBox) { skyBox->Draw(); }
}

void GameScene::SubUiDraw(void)
{
	DrawStringToHandle(0, 0, "ゲームシーン", 0xffffff, Font::GetIns().GetFont(FontKinds::Comand36));

	DrawStringToHandle(0, 50, "操作方法はポーズから見れます", 0xffffff, Font::GetIns().GetFont(FontKinds::Comand24));
	DrawStringToHandle(0, 80, "召喚ははポーズから可能です", 0xffffff, Font::GetIns().GetFont(FontKinds::Comand24));


	int remain = (int)(TIME_LIMIT_SEC - elapsedSec);
	if (remain < 0) { remain = 0; }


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

	//スカイボックスの解放
	if (skyBox)
	{
		skyBox->Release();
		delete skyBox;
		skyBox = nullptr;
	}

	//攻撃が当たったときの演出係（オブザーバー）を解除
	HitNotifier::GetIns().ClearObservers();
}

void GameScene::FaceToEnemies(Player* player, EnemyManager* enemyManager)
{
	const std::vector<EnemyBase*>& enemies = enemyManager->GetEnemies();
	if (enemies.empty()) { return; }

	// 全ての敵の中心位置（出番待ちのボスは除く）
	Vector3 center;
	int count = 0;
	for (const EnemyBase* enemy : enemies)
	{
		if (enemy->IsWaiting()) { continue; }
		center += enemy->GetTrans().pos;
		count++;
	}
	if (count == 0) { return; }
	center = center * (1.0f / static_cast<float>(count));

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
			out = locked->GetLockOnPos();
			return true;
		});

	camera = cam;

}