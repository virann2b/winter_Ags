#pragma once

#include "../ActorBase/ActorBase.h"

#include <map>

class CharacterStateBase;

class AnimationController;

class CharacterBase : public ActorBase
{
public:

	CharacterBase();
	CharacterBase(const std::string& parameterPath);

	virtual ~CharacterBase()override = default;

	// ステートの取得
	int GetState(void)const { return state; }

#pragma region ステータス関連


	//ステータス
	struct CharacterStatus
	{
		int hp = 0;		//現在の体力
		int maxHp = 0;	//最大体力

		int mp = 0;		//現在の魔力
		int maxMp = 0;	//最大魔力(MPを使用しないキャラはそのままで)
	};

	//ステータス取得
	const CharacterStatus& GetStatus(void) const { return status; }
		

	//ステータスの初期化
	void InitStatus(int maxHp, int maxMp);

	//ダメージ処理
	bool TakeDamage(int damage)override;

	/// <summary>
	/// 体力の回復
	/// </summary>
	/// <param name="recovery">回復量</param>
	void AddHp(int recovery);
	/// <summary>
	/// 魔力の回復
	/// </summary>
	/// <param name="recovery">回復量</param>
	void AddMp(int recovery);

	/// <summary>
	/// 魔力の消費
	/// </summary>
	/// <param name="cost">消費魔力</param>
	/// <returns></returns>
	bool UseMp(int cost);

	//現在体力の取得
	int GetHp(void) const { return status.hp; };

	//現在魔力の取得
	int GetMp(void) const { return status.mp; };

	//死亡判定の取得
	bool IsDead(void) const { return status.hp <= 0; };

	//無敵時間を開始する（frame：無敵の長さ）
	void StartInvincible(float frame) { invincibleCounter = frame; }
	//無敵中か
	bool IsInvincible(void) const { return invincibleCounter > 0.0f; }

	//ノックバックを開始する（攻撃してきた位置から離れる向き・水平のみ。重さで弱める）
	void StartKnockback(const Vector3& attackerPos, float power);

	//丸影の大きさ（体の横幅の目安）
	float GetShadowSize(void) const { return shadowSize; }

	//体の中心から足元までの高さ（下向きなのでマイナス）
	float GetShadowFootY(void) const { return shadowFootY; }

	//丸影を隠すか（死亡して消えていく演出中など）
	void SetShadowHide(bool isHide_) { isShadowHide_ = isHide_; }

#pragma endregion

private:

	// ステート管理用変数
	int state;

	//MP回復エフェクトハンドル
	int addMpEffect = -1;

	// ステート管理用マップ（キー：ステート番号、値：状態クラスのポインタ）
	std::map<int, CharacterStateBase*> stateMap;

	// ステートの追加
	void AddState(int stateNum, CharacterStateBase* stateIns);

	// 状態番号を指定して自動遷移判定を登録する
	void RegisterStateTransition(int beforeState, int afterState);

	// 指定のステートへ遷移
	void  ChangeState(int nextState);

	// 指定のステートインスタンスをゲットする関数
	CharacterStateBase& GetStateIns(int state);

	// キャラクターベース固有の更新処理
	void BaseUpdate(void) override final;
	// キャラクターベース固有の解放処理
	void BaseRelease(void) override final;
	// キャラクターベース固有の描画処理
	void BaseDraw(void) override final;

	// 丸影の描画
	void DrawShadow(void);

	// 丸影を落とす地面の高さ
	float shadowGroundY = 0.0f;
	// 丸影の地面の高さを一度でも設定したか
	bool isShadowGroundSet_ = false;
	// 丸影を隠すか
	bool isShadowHide_ = false;

protected:

	// アニメーションコントローラーのインスタンス
	AnimationController* anime;

	//ステータス
	CharacterStatus status;

	//体力
	int hp;

	//最大体力
	int MAX_HP = 50;
	//最大魔力
	int MAX_MP = 0;

	//被弾後の無敵時間
	float invincibleCounter;

	//被弾後の無敵時間の長さ（0なら無敵なし。使うキャラがLoadで設定する）
	float invincibleFrame = 0.0f;

	//無敵中の点滅の間隔（フレーム）
	static constexpr float INVINCIBLE_BLINK_INTERVAL = 4.0f;
	//点滅で薄くするときの透明度
	static constexpr float INVINCIBLE_BLINK_ALPHA = 0.3f;

	//ノックバックの速度（velocity とは別。移動の上限や移動入力に影響されない）
	Vector3 knockbackVel;
	//ノックバックの減速（1フレームで減る速さ）
	static constexpr float KNOCKBACK_DECEL = 1.5f;
	//この重さ以下は弱めない（重さ50の敵＝そのまま、ボス100＝半分）
	static constexpr float KNOCKBACK_BASE_WEIGHT = 50.0f;
	// 丸影の直径
	static constexpr float DEFAULT_SHADOW_SIZE = 150.0f;
	// 丸影の濃さ
	static constexpr int SHADOW_ALPHA = 160;	
	// 地面とのちらつき防止で少し浮かせる高さ
	static constexpr float SHADOW_OFFSET_Y = 1.0f;	
	// この高さまで離れると一番小さく・薄くなる
	static constexpr float SHADOW_FADE_HEIGHT = 500.0f;	
	// 離れたときの最小の大きさ・濃さの割合
	static constexpr float SHADOW_MIN_RATE = 0.4f;			


#pragma region 丸影

	
	// 丸影の直径
	float shadowSize = DEFAULT_SHADOW_SIZE;

	// 丸影を落とす足元の高さ（コライダーの下端に合わせて派生先で設定）
	float shadowFootY = 0.0f;

	// 丸影の直径を設定（キャラの大きさに合わせて派生先で設定）
	void SetShadowSize(float size) { shadowSize = size; }

	// 丸影を落とす足元の高さを設定
	void SetShadowFootY(float offsetY) { shadowFootY = offsetY; }

#pragma endregion

#pragma region ステート管理関数

	// ステートの追加
	template<typename StateEnum>
	void AddState(StateEnum stateNum, CharacterStateBase* stateIns) {
		AddState(static_cast<int>(stateNum), stateIns);
	}

	// 状態間の自動遷移判定を登録する
	template<typename StateEnum>
	void RegisterStateTransition(StateEnum beforeState, StateEnum afterState) {
		RegisterStateTransition(static_cast<int>(beforeState), static_cast<int>(afterState));
	}

	// 指定のステートへ遷移
	template<typename StateEnum>
	void  ChangeState(StateEnum nextState) { ChangeState(static_cast<int>(nextState)); }

	// 指定のステートインスタンスをゲットする関数
	template<typename StateEnum>
	CharacterStateBase& GetStateIns(StateEnum state) { return GetStateIns(static_cast<int>(state)); }

#pragma endregion

#pragma region アニメーションコントローラー

	// アニメーションコントローラーの作成
	void CreateAnimationController(void);
	
	/// <summary>
	/// モデルにくっついてるFBXアニメーションを全部登録する
	/// </summary>
	/// <param name="inFbxMaxIndex">くっついてるアニメーションの数</param>
	/// <param name="speed">再生速度</param>
	/// <param name="loop">ループ再生フラグ配列（指定なしで全てループ再生有効で登録）</param>
	void AddInFbxAnimation(int inFbxMaxIndex, const float speed, const bool* const loop = nullptr);

	/// <summary>
	/// モデルにくっついてるFBXアニメーションを全部登録する
	/// </summary>
	/// <param name="inFbxMaxIndex">くっついてるアニメーションの数</param>
	/// <param name="speed">再生速度配列</param>
	/// <param name="loop">ループ再生フラグ配列（指定なしで全てループ再生有効で登録）</param>
	void AddInFbxAnimation(int inFbxMaxIndex, const float* const speed, const bool* const loop = nullptr);

	/// <summary>
	/// 別ファイルに保存されているFBXアニメーションを登録する
	/// </summary>
	/// <param name="index">参照番号</param>
	/// <param name="speed">再生速度</param>
	/// <param name="loop">ループ再生フラグ</param>
	/// <param name="filePath">パス</param>
	void AddAnimation(int index, float speed, bool loop, const char* filePath);

	/// <summary>
	/// アニメーション再生
	/// </summary>
	/// <param name="type">参照番号</param>
	/// <param name="loop">ループ再生フラグ（指定なしで登録された情報で再生）</param>
	virtual void AnimePlay(int type, signed char loop = -1);
	
	/// <summary>
	/// アニメーション再生
	/// </summary>
	/// <param name="type">参照番号</param>
	/// <param name="loop">ループ再生フラグ（指定なしで登録された情報で再生）</param>
	template<typename AnimeEnum>
	void AnimePlay(AnimeEnum type, signed char loop = -1) { AnimePlay(static_cast<int>(type), loop); }

	// アニメーション終了チェック（true = 最後まで再生し終わっている、false = まだ再生中）
	bool IsAnimeEnd(void)const;

	// アニメーションの再生比率を取得（0.0f～1.0f）
	float GetAnimeRatio(void)const;

	// アニメーションの再生時間を取得
	float GetAnimeTotalTime(void)const;

	// アニメーションの再生タイプを取得（0 = ループ、1 = 1回再生）
	int GetAnimePlayType(void)const;

	// アニメーションの再生時間を取得（0.0f～再生時間）
	float GetAnimeStep(void)const;

	// アニメーションの再生時間を設定（0.0f～再生時間）
	void SetAnimeStep(float step);

	// 指定フレームのXYZ移動をモデル空間で打ち消す
	bool SetPositionCorrectionFrame(const std::string& frameName);

	void SetPositionCorrection(bool enabled);

#pragma endregion

	virtual void OnChangeState(int prevState, int nextState) {}

	// 行動停止中か（trueの間はステートの更新を止める）
	virtual bool IsActionStop(void) const { return false; }
	// アニメーション停止中か（trueの間はアニメーションの更新を止める）
	virtual bool IsAnimeStop(void) const { return false; }

	//エフェクト更新処理
	void EffectUpdate(void);

};