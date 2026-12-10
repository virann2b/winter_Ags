#pragma once
#include "../../../Common/ActorBase/ActorBase.h"

#include "../../../../Utility/Utility.h"

#include <vector>

class EnemyBase;

class Gun :public ActorBase
{
public:

	Gun(const Transform& playerTrans);

	~Gun() override = default;

	//読み込み
	void Load(void) override;
	//初期化
	void SubInit(void) override;

	//弾情報の更新
	void UpdateRecover(void);
	//標準の更新
	void UpdateAim(int targetId);
	//着弾更新
	void UpdateHit(void);

	//照準の描画
	void DrawAimUI(void) const;
	
	//武器切り替え
	void SetActive(bool active) {isActive = active;	}

	//弾発射処理
	void UseBullet(int useBullet);

	//銃の位置調整
	void FollowHand(void);
	//照準のリセット
	void ResetAim(void);

	// MPを回復する関数を取得
	void SetAddMp(std::function<void(int)> func) { addMp = func; }

	//番号から敵を探す
	void SetEnemyFinder(std::function<EnemyBase* (int) > finder) { findEnemy = finder; }
	//射撃
	void Shot(void);

	//最大弾数の取得
	int GetMaxBullet(void) const { return params.MAX_AMMO; }

	//残弾数取得
	int GetBullet(void) const { return remainingBullet; }
	//照準しているの数取得
	int GetAim(void) const { return aimCount; }

private:

	//描画する標準位置
	enum class AIMING_POS
	{
		None = -1,
		
		Center,		//中心
		Up,			//上
		Left,		//左
		Right,		//右
		DownLeft,	//左下
		DownRight,	//右下

		Max
	};

	// 着弾予定
	struct Hit
	{
		int targetId;	// 敵の番号
		int index;		// 何発目か
		float timer;	// 着弾までの残りフレーム
		bool isLast;	// 最後の1発か（硬直させる）
	};

#pragma region 定数

	// モデル表示倍率
	const float MODEL_SCALE = 1.3f;
	//右手のフレーム番号
	static constexpr int RIGHT_HAND_FLAME_INDEX = 17;
	// ずらす最大幅
	static constexpr float SHOT_OFFSET_RANGE = 30.0f;  

	static constexpr float AIM_DRAW_RADIUS = 32.0f;

	//着弾エフェクトの大きさ（剣のHitエフェクトに対する倍率）
	static constexpr float GUN_HIT_EFFECT_SCALE = 0.5f;
	//着弾エフェクトを出す位置のばらつき（敵の中心からの最大のずれ）
	static constexpr int GUN_HIT_EFFECT_SPREAD = 30;

	// 着弾の時間差（フレーム）
	float HIT_INTERVAL = 3.0f;	

	int damage = 2;

	//1発目のMP回復量
	int firstRecoveryMp = 2;
	//一発ごとに加算されるMP回復量
	int hitAddMp = 1;

	//銃パラメータ
	struct GunParams
	{
		//数値を入れてるのは保険
		float MAX_AIMING_TIME = 10.0f;		//1発目の照準最大時間
		float RECOVER_TIME = 180.0f;		//弾回復時間
		int MAX_AMMO = 48;					//最大弾所持数
		int MAX_SHOT= 6;					//一度に打てる最大弾数
		float AIM_TIME_DECREASE = 1.0f;		//照準の減少時間
		float AIM_SPREAD = 60.0f;			//照準の広がり（画面上のピクセル。距離で変わらない）
		float STUN_TIME = 120.0f;			//最後の1発で敵を硬直させる時間（フレーム）
	};


#pragma endregion

	// プレイヤーのモデル制御情報の参照
	const Transform& playerTrans;

	// 番号から敵を探す関数
	std::function< EnemyBase*(int)> findEnemy;

	// MPを回復する関数
	std::function<void(int)> addMp;

	std::vector<Hit> hitBullet;

	// 手のボーンからの位置補正
	Vector3 gripOffset = Vector3(-5.0f, 20.0f, -5.0f);

	// 手のボーンからの回転補正(銃の回転の場合この数値を）
	Quaternion gripRotation =
		Quaternion::FromEulerXZY(Vector3(Deg2Rad(90.0f), Deg2Rad(180.0f), Deg2Rad(-10.0f)));

	//銃のパラメータ
	GunParams params;

	//武器切り替えフラグ
	bool isActive;

	//照準画像ハンドル
	int aimImage;

	//照準を置いている敵の番号
	int aimTargetId;

	//残弾数
	int remainingBullet;
	//照準の数
	int aimCount;

	//弾クールタイム
	float recoverTimer;
	//照準時間
	float aimingTimer;

	//照準の画像倍率
	float aimImageScale = 2.0f;

	int debugHitCount = 0;

	//1フレーム前のプレイヤー座標
	Vector3 prevPlayerPos;

	//派生クラス更新
	void SubUpdate(void) override;

	/// <summary>
	///照準を置くまでの時間
	/// </summary>
	/// <param name="aimCount">照準の数</param>
	/// <returns></returns>
	float GetAimTime(int aimCount) const;

	//index番目の照準の、敵の中心からの画面上のずれ（ピクセル）
	void GetAimScreenOffset(int index, float& offsetX, float& offsetY) const;

};