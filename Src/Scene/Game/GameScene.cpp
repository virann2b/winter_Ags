#include "GameScene.h"

#include <cstring>

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"
#include "../../Manager/Hit/HitNotifier.h"
#include "../../Manager/Hit/HitObservers.h"
#include "../../Manager/Effect/EffectManager.h"

#include "../../Manager/Camera/Game/GameCamera.h"
#include "../../Manager/Camera/CurrentCamera.h"
#include "../../Manager/Camera/CameraEvent/FixedCameraEvent/FixedCameraEvent.h"

#include "../SceneManager.h"

#include "../Pause/PauseScene.h"
#include "../Command/CommandScene.h"

#include "../ActorUseDefine.h"

#include "../Common/PostEffect/CRTPostEffect/CRTPostEffect.h"
#include "../Common/PostEffect/FocusLinesPostEffect/FocusLinesPostEffect.h"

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
	clearStep = CLEAR_STEP::None;
	clearCounter = 0;
	bossStep = BOSS_STEP::None;
	bossCounter = 0;
	summonCamCounter = -1;
	flashCounter = 0;
	isClearInputReleased_ = false;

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

		// 線がステージに当たるか調べる関数をプレイヤーに渡す
		if (Stage* stage = ActorSerch<Stage>(actors))
		{
			player->SetStageLineCheck([stage](const Vector3& start, const Vector3& end, Vector3& hitPos)
				{ return stage->IsLineHit(start, end, hitPos); });
		}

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

	//操作方法UI
	operationUI = new PlayerOperationUI(*player);
	operationUI->SetFriendManager(friendManager);
	
	if (uiManager && enemyManager)
	{
		//敵ステータス関連UI
		uiManager->AddUI(new EnemyStatusUI(enemyManager->GetEnemies()));

		//ロックオンUI
		lockOnUI = new LockOnUI([this, enemyManager]() -> const EnemyBase*
			{
				//フリーモード中はロックオンしていない
				if (gameCamera == nullptr || gameCamera->GetMode() == GameCamera::Mode::Remote) { return nullptr; }

				return enemyManager->FindEnemy(lockedEnemyId);
			});
		uiManager->AddUI(lockOnUI);
	}

	if (player && uiManager)
	{
		//操作方法UI
		uiManager->AddUI(operationUI);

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
	//銃を構えている間は、メニューを開いた時と同じようにHP関連以外のUI（操作方法・ロックオン）を隠す
	const Player* aimPlayer = ActorSerch<Player>(actors);
	const bool isAiming_ = (aimPlayer != nullptr) && aimPlayer->IsAiming();

	//ゲームに戻ってきたら操作UIを表示する
	if (operationUI) { operationUI->SetIsDraw(clearStep == CLEAR_STEP::None && !isAiming_); }
	if (lockOnUI) { lockOnUI->SetIsDraw(!isAiming_); }

	// 空の雲を流す
	if (skyBox) { skyBox->Update(); }

	// 暗転を進める
	if (blackoutCounter > 0) { --blackoutCounter; }

	// 白いフラッシュを進める
	if (flashCounter > 0) { --flashCounter; }


	// お友達の召喚演出中は、召喚したお友達以外（プレイヤー・敵）を止める
	if (FriendManager* friendManager = ActorSerch<FriendManager>(actors))
	{
		const bool isSummoning_ = friendManager->IsSummoning();
		if (isSummoning_ != wasSummoning_)
		{
			// 召喚した瞬間に、お友達へ少しカメラを寄せる
			if (isSummoning_) { StartSummonCamera(friendManager->GetSummoningBody()); }

			if (EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors)) { enemyManager->SetAllSummonHold(isSummoning_); }
			if (Player* player = ActorSerch<Player>(actors)) { player->SetSummonHold(isSummoning_); }
			wasSummoning_ = isSummoning_;
		}
	}

	// 召喚カメラの更新
	UpdateSummonCamera();

	EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors);
	Player* player = ActorSerch<Player>(actors);

	// 説得の途中はボスを出さない
	enemyManager->SetBossAppearHold(player->GetRecruitStep() != Player::RECRUIT_STEP::None);

	// ボス登場の演出
	UpdateBossIntro(enemyManager, player);

	// 敵が絶滅していない・プレイヤーが死亡していない・ボス登場の演出中でない場合のみ
	if(!enemyManager->IsAllDead() && !player->IsDead() && !IsBossIntro())
	{
		//ポーズ画面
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

			//操作UIの描画OFF
			if (operationUI) { operationUI->SetIsDraw(false); }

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
		//左：1枠目 / 右：2枠目 のお友達のスキル（プレイヤーのMPを使う）の使用・不使用を切り替える
		else if (Input::GetIns().GetInfo(KEY_TYPE::FriendSkill1Key).down || Input::GetIns().GetInfo(KEY_TYPE::FriendSkill2Key).down)
		{
			if (FriendManager* friendManager = ActorSerch<FriendManager>(actors))
			{
				const int slot = Input::GetIns().GetInfo(KEY_TYPE::FriendSkill1Key).down ? 0 : 1;
				friendManager->ToggleSkillEnabled(slot);
				Snd::GetIns().Play("Comand_Select");
			}
		}
	}


	//全ての絶滅判定（戦闘終了の演出：スロー → 敵が消え切る → 納刀 → クリアへ）
	if (enemyManager->IsAllDead() && !isChanging)
	{
		UpdateClear(enemyManager, player);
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
		//ロックオンSE
		Snd::GetIns().Play("LockOn");

		Player* player = ActorSerch<Player>(actors);

		if (player && enemyManager)
		{
			lockedEnemyId = enemyManager->GetNextNearestEnemyId(player->GetTrans().pos, lockedEnemyId);
			lockedEnemy = enemyManager->FindEnemy(lockedEnemyId);
		}
	}

	// ロックオン中の敵の番号をプレイヤーに伝える
	if (Player* player = ActorSerch<Player>(actors))
	{
		const bool isLock =
			gameCamera && gameCamera->GetMode() != GameCamera::Mode::Remote &&
			lockedEnemy && !lockedEnemy->IsDead();

		player->SetLockOnTarget(isLock ? lockedEnemyId : EnemyBase::INVALID_ID);

		// 構えているかをカメラに伝える
		if (gameCamera) { gameCamera->SetAiming(player->IsAiming()); }
	}
}

void GameScene::UpdateClear(EnemyManager* enemyManager, Player* player)
{
	switch (clearStep)
	{
	case CLEAR_STEP::None:
		// 最後の敵を倒した瞬間：スローにする
		isClearSlow = true;
		TimeScale::GetIns().ChangeTimeScale(CLEAR_SLOW_SCALE, CLEAR_SLOW_CHANGE_TIME);
		clearCounter = 0;
		clearStep = CLEAR_STEP::Slow;
		break;

	case CLEAR_STEP::Slow:
		// スローを少し見せたら元の速さに戻す（敵の死亡演出は普通の速さで進める）
		if (++clearCounter < CLEAR_SLOW_WAIT_FRAME) { break; }
		TimeScale::GetIns().ChangeDefaultTimeScale();
		clearStep = CLEAR_STEP::WaitDie;
		break;

	case CLEAR_STEP::WaitDie:
		// 敵が全員消え切ったら、納刀を始める
		if (!enemyManager->IsAllDieAnimEnd() || !player->IsVictoryReady()) { break; }

		// HPなどのUIをまとめて隠す
		if (UIManager* uiManager = ActorSerch<UIManager>(actors)) { uiManager->SetVisible(false); }

		// 立ち位置をそろえる（暗転の間に動かす。カメラ・お友達もこの位置と向きを基準にする）
		{
			const float rad = Deg2Rad(CLEAR_PLAYER_DIR_DEG);
			Vector3 clearPos = player->GetTrans().pos;
			clearPos.x = CLEAR_PLAYER_X;
			clearPos.z = CLEAR_PLAYER_Z;
			player->SetPose(clearPos, clearPos + Vector3(sinf(rad), 0.0f, cosf(rad)));
		}

		// カメラを正面に切り替え、納刀を始める
		StartClearCamera(player);

		// 召喚中のお友達はプレイヤーの後ろに並べる（暗転中に動かす）
		if (FriendManager* friendManager = ActorSerch<FriendManager>(actors)) { friendManager->StartVictoryPose(player->GetTrans()); }

		player->StartVictory();
		blackoutCounter = BLACKOUT_HOLD_FRAME + BLACKOUT_FADE_FRAME;
		clearStep = CLEAR_STEP::Sheathe;
		break;

	case CLEAR_STEP::Sheathe:

		// 鞘に収まった瞬間：音と白いフラッシュ
		if (!player->IsVictorySheathed()) { break; }
		Snd::GetIns().Play("Special_Flash");
		flashCounter = CLEAR_FLASH_FRAME;
		clearCounter = 0;
		isClearInputReleased_ = false;
		clearStep = CLEAR_STEP::Sheathed;
		break;

	case CLEAR_STEP::Sheathed:
	{
		// 少しの間は入力を受け付けない
		if (++clearCounter < CLEAR_INPUT_WAIT_FRAME) { break; }

		// 何か押されているか（キーボード・パッド・マウス）
		const bool isAnyInput_ = CheckHitKeyAll(DX_CHECKINPUT_ALL) != 0;

		// いったん全部離されるのを待つ（押しっぱなしで飛ばさないように）
		if (!isAnyInput_) { isClearInputReleased_ = true; break; }
		if (!isClearInputReleased_) { break; }

		// 押されたらタイトル画面へ
		isChanging = true;
		clearStep = CLEAR_STEP::End;
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
		break;
	}

	default:
		break;
	}
}

void GameScene::UpdateBossIntro(EnemyManager* enemyManager, Player* player)
{
	if (enemyManager == nullptr || player == nullptr) { return; }

	EnemyBase* boss = enemyManager->GetBoss();
	if (boss == nullptr) { return; }

	switch (bossStep)
	{
	case BOSS_STEP::None:
	{
		// ボスが出番待ちから出てきた瞬間に始める
		if (boss->IsWaiting() || boss->IsDead() || clearStep != CLEAR_STEP::None) { break; }

		// プレイヤー・敵・お友達を止めて、HPなどのUIを隠す
		SetBossIntroHold(enemyManager, player, true);
		if (UIManager* uiManager = ActorSerch<UIManager>(actors)) { uiManager->SetVisible(false); }

		// ボス以外を描画しない
		ActorBase::SetDrawFocus({ boss });

		// ボスの足元
		const Vector3 bossPos = boss->GetTrans().pos;
		const Vector3 footPos = bossPos + Vector3::Yonly(boss->GetShadowFootY());

		// ボスの正面（ステージの中央の方）
		Vector3 dir = BOSS_INTRO_FACE_POS - bossPos;
		dir.y = 0.0f;
		if (dir.LengthSq() <= 0.000001f) { dir = Vector3(0.0f, 0.0f, -1.0f); }
		dir.Normalize();

		// 立ち位置をそろえる（暗転の間に動かす）
		// ボスは正面を向き、プレイヤーはボスの正面に、お友達はプレイヤーの後ろに並ぶ
		boss->SetPose(bossPos, Quaternion::FromRotationY(atan2f(dir.x, dir.z)));

		Vector3 playerPos = bossPos + dir * BOSS_INTRO_PLAYER_DIST;
		playerPos.y = player->GetTrans().pos.y;
		player->SetPose(playerPos, bossPos);

		if (FriendManager* friendManager = ActorSerch<FriendManager>(actors)) { friendManager->PlaceBehindPlayer(player->GetTrans()); }

		// 戦闘に戻ったときのカメラも、プレイヤーの後ろからボスを見る角度にする
		if (gameCamera) { gameCamera->SetRemoteAngleY(atan2f(-dir.x, -dir.z)); }

		// ボスの正面から、下からあおって映す（暗転で切り替えを隠す）

		bossCamPos = footPos + dir * BOSS_CAM_FRONT + Vector3::Yonly(BOSS_CAM_HEIGHT);
		bossLookPos = footPos + Vector3::Yonly(BOSS_LOOK_HEIGHT);
		ApplyBossCamera(Vector3());
		blackoutCounter = BLACKOUT_HOLD_FRAME + BLACKOUT_FADE_FRAME;

		// 演出に入ったら通常戦のBGMを止める
		Snd::GetIns().Stop("GameBgm");

		// 足元に大きな召喚エフェクト
		Eff::GetIns().Play("SpawnArea", footPos, Vector3(), BOSS_SPAWN_EFFECT_SCALE);

		//出現SE
		Snd::GetIns().Play("BossSpawn");

		bossCounter = 0;
		bossStep = BOSS_STEP::Appear;
		break;
	}

	case BOSS_STEP::Appear:
		// 演出中は止めたままにする（召喚の演出が終わって再開されても止め直す）
		SetBossIntroHold(enemyManager, player, true);

		// ボスが現れ切るまで待つ
		if (boss->IsSpawning()) { break; }

		// 現れ切った瞬間：集中線・揺れ・低い効果音
		AddPostEffect(new FocusLinesPostEffect(BOSS_FOCUS_INTENSITY, BOSS_FOCUS_SPEED, BOSS_FOCUS_LINE_COUNT));
		Snd::GetIns().Play("BossAppear");

		//衝撃SE
		Snd::GetIns().Play("BossImpact");

		// ボス戦のBGMを流す
		Snd::GetIns().Play("BossBgm");

		bossCounter = 0;
		bossStep = BOSS_STEP::Name;
		break;

	case BOSS_STEP::Name:
	{
		SetBossIntroHold(enemyManager, player, true);
		++bossCounter;

		// 画面の揺れ（だんだん小さく）
		if (bossCounter <= BOSS_SHAKE_FRAME)
		{
			const float power = BOSS_SHAKE_POWER * (1.0f - (float)bossCounter / (float)BOSS_SHAKE_FRAME);
			const Vector3 offset(
				(GetRand(200) - 100) / 100.0f * power,
				(GetRand(200) - 100) / 100.0f * power,
				0.0f);
			ApplyBossCamera(offset);
		}

		// 名前を見せ終わったら戦闘へ戻る
		if (bossCounter < BOSS_NAME_FRAME) { break; }

		// 集中線を消して、カメラをプレイヤーに戻す（暗転で切り替えを隠す）
		RemovePostEffect<FocusLinesPostEffect>();
		CurrentCamera::Get().EndEvent();

		// 描画の限定を解除
		ActorBase::ClearDrawFocus();
		blackoutCounter = BLACKOUT_HOLD_FRAME + BLACKOUT_FADE_FRAME;

		// 止めていたものを再開して、UIを戻す（上にボスのHPバーが出る）
		SetBossIntroHold(enemyManager, player, false);
		if (UIManager* uiManager = ActorSerch<UIManager>(actors)) { uiManager->SetVisible(true); }

		bossStep = BOSS_STEP::End;
		break;
	}

	default:
		break;
	}
}

void GameScene::SetBossIntroHold(EnemyManager* enemyManager, Player* player, bool isHold)
{
	if (enemyManager) { enemyManager->SetAllSummonHold(isHold); }
	if (player) { player->SetSummonHold(isHold); }
	if (FriendManager* friendManager = ActorSerch<FriendManager>(actors)) { friendManager->SetAllFreeze(isHold); }
}

void GameScene::StartSummonCamera(const EnemyBase* body)
{
	// ボス登場・戦闘終了の演出中は使わない
	if (body == nullptr || IsBossIntro() || clearStep != CLEAR_STEP::None) { return; }

	// 今のカメラを覚えておく（戻る先）
	summonCamOrigPos = Vector3(GetCameraPosition());
	summonCamOrigLook = Vector3(GetCameraTarget());
	summonCamOrigFov = GetCameraFov();

	// お友達を見ながら、今のカメラから少しお友達へ近づく
	const Vector3 look = body->GetTrans().pos;
	const Vector3 camPos = summonCamOrigPos + (look - summonCamOrigPos) * SUMMON_CAM_PUSH_RATE;
	CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, look, summonCamOrigFov, (float)SUMMON_CAM_BLEND_FRAME));

	summonCamCounter = 0;
}

void GameScene::UpdateSummonCamera(void)
{
	if (summonCamCounter < 0) { return; }

	// ボス登場の演出が始まったら、そちらのカメラに任せる
	if (IsBossIntro()) { summonCamCounter = -1; return; }

	++summonCamCounter;

	// 寄り終わって少し見せたら、元のカメラへ戻り始める
	if (summonCamCounter == SUMMON_CAM_BACK_FRAME)
	{
		CurrentCamera::Get().StartEvent(new FixedCameraEvent(summonCamOrigPos, summonCamOrigLook, summonCamOrigFov, (float)SUMMON_CAM_BLEND_FRAME));
	}
	// 戻り終わったら普段のカメラへ
	else if (summonCamCounter >= SUMMON_CAM_BACK_FRAME + SUMMON_CAM_BLEND_FRAME)
	{
		CurrentCamera::Get().EndEvent();
		summonCamCounter = -1;
	}
}

void GameScene::ApplyBossCamera(const Vector3& offset)
{
	// 位置と注視点を同じだけずらして揺らす
	CurrentCamera::Get().StartEvent(new FixedCameraEvent(bossCamPos + offset, bossLookPos + offset, Deg2Rad(BOSS_CAM_FOV)));
}

void GameScene::StartClearCamera(Player* player)
{
	const Vector3& pos = player->GetTrans().pos;

	// プレイヤーの正面の向き（水平）
	Vector3 front = player->GetTrans().rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f));
	front.y = 0.0f;
	if (front.LengthSq() <= 0.000001f) { front = Vector3(0.0f, 0.0f, 1.0f); }
	front.Normalize();
	const Vector3 right(front.z, 0.0f, -front.x);

	// 正面の少し横から、プレイヤーを映す
	const Vector3 camPos = pos
		+ front * CLEAR_CAM_FRONT
		+ right * CLEAR_CAM_SIDE
		+ Vector3::Yonly(CLEAR_CAM_HEIGHT);
	const Vector3 lookPos = pos + Vector3::Yonly(CLEAR_LOOK_HEIGHT);

	CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(CLEAR_CAM_FOV)));
}

void GameScene::SubPreDraw(void)
{
	// 空は一番最初に描く（深度は最奥なので他の物がすべて手前に来る）
	if (skyBox) { skyBox->Draw(); }
}

void GameScene::SubUiDraw(void)
{

	int remain = (int)(TIME_LIMIT_SEC - elapsedSec);
	if (remain < 0) { remain = 0; }


	// 説得のUI
	if (recruitUI) { recruitUI->Draw(); }

	// ボス登場の演出：上下の黒い帯と名前
	if (IsBossIntro())
	{
		DrawBox(0, 0, App::SCREEN_SIZE_X, CLEAR_LETTERBOX_HEIGHT, 0x000000, true);
		DrawBox(0, App::SCREEN_SIZE_Y - CLEAR_LETTERBOX_HEIGHT, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);

		const EnemyManager* bossManager = ActorSerch<EnemyManager>(actors);
		const EnemyBase* boss = bossManager ? bossManager->GetBoss() : nullptr;
		if (bossStep == BOSS_STEP::Name && boss)
		{
			// だんだん浮かび上がる
			const int alpha = (bossCounter >= BOSS_NAME_FADE_FRAME) ? 255 : 255 * bossCounter / BOSS_NAME_FADE_FRAME;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

			// 小さく「BOSS」、その下に名前を大きく
			const int smallFont = Font::GetIns().GetFont(FontKinds::Comand24);
			const int bigFont = Font::GetIns().GetFont(FontKinds::Comand72);
			const char* label = "― BOSS ―";
			const char* name = boss->GetBossName().c_str();
			const int labelWidth = GetDrawStringWidthToHandle(label, (int)strlen(label), smallFont);
			const int nameWidth = GetDrawStringWidthToHandle(name, (int)strlen(name), bigFont);
			const int nameY = App::SCREEN_SIZE_Y - CLEAR_LETTERBOX_HEIGHT - 160;

			DrawStringToHandle(App::SCREEN_SIZE_X / 2 - labelWidth / 2, nameY - 36, label, 0xff4040, smallFont);
			DrawStringToHandle(App::SCREEN_SIZE_X / 2 - nameWidth / 2, nameY, name, 0xffffff, bigFont);

			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}

	// 戦闘終了の演出：上下の黒い帯
	if (clearStep == CLEAR_STEP::Sheathe || clearStep == CLEAR_STEP::Sheathed || clearStep == CLEAR_STEP::End)
	{
		DrawBox(0, 0, App::SCREEN_SIZE_X, CLEAR_LETTERBOX_HEIGHT, 0x000000, true);
		DrawBox(0, App::SCREEN_SIZE_Y - CLEAR_LETTERBOX_HEIGHT, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0x000000, true);
	}

	// 鞘に収まったら「討伐完了」
	if (clearStep == CLEAR_STEP::Sheathed || clearStep == CLEAR_STEP::End)
	{
		const int font = Font::GetIns().GetFont(FontKinds::Comand72);
		const char* text = "【　任務完了　】";
		const int width = GetDrawStringWidthToHandle(text, (int)strlen(text), font);
		DrawStringToHandle(App::SCREEN_SIZE_X / 2 - width / 2, App::SCREEN_SIZE_Y_HALF - CLEAR_LETTERBOX_HEIGHT - 80, text, 0xffffff, font);
	}

	// 入力を受け付けたら「ボタンを押して次へ」を点滅
	if (clearStep == CLEAR_STEP::Sheathed && clearCounter >= CLEAR_INPUT_WAIT_FRAME )
	{
		const int smallFont = Font::GetIns().GetFont(FontKinds::Comand24);
		const char* prompt = "ボタンを押して次へ";
		const int promptWidth = GetDrawStringWidthToHandle(prompt, (int)strlen(prompt), smallFont);
		DrawStringToHandle(App::SCREEN_SIZE_X / 2 - promptWidth / 2,
			App::SCREEN_SIZE_Y - CLEAR_LETTERBOX_HEIGHT + 24, prompt, 0xcccccc, smallFont);
	}

	// 鞘に収まった瞬間の白いフラッシュ
	if (flashCounter > 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255 * flashCounter / CLEAR_FLASH_FRAME);
		DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, 0xffffff, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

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

	//操作UIの解放
	operationUI = nullptr;
	lockOnUI = nullptr;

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