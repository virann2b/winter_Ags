#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

#include "../../Common/Vector3.h"

class EffectManager
{
private:

	// コンストラクタ/デストラクタ
	EffectManager(void);
	~EffectManager(void) = default;

	// コピー・ムーブ操作を禁止
	EffectManager(const EffectManager&) = delete;
	EffectManager& operator=(const EffectManager&) = delete;
	EffectManager(EffectManager&&) = delete;
	EffectManager& operator=(EffectManager&&) = delete;

	static EffectManager* ins;

public:

#pragma region シングルトン定義
	// 生成/初期化処理
	static void CreateIns(void) { if (ins == nullptr) { ins = new EffectManager(); ins->Init(); } }
	// 取得
	static EffectManager& GetIns(void) { return *ins; }
	// 終了処理/削除
	static void DeleteIns(void) { if (ins != nullptr) { ins->Release(); delete ins; ins = nullptr; } }
#pragma endregion

	/// <summary>
	/// エフェクトを再生する
	/// </summary>
	/// <param name="id">再生するエフェクトのID（EffectTable.csvのID）</param>
	/// <param name="pos">再生位置（ワールド座標）</param>
	/// <param name="rot">回転（ラジアン・XYZ）</param>
	/// <param name="scale">大きさの倍率（CSVのサイズにさらに掛ける）</param>
	/// <returns>再生中のハンドル（失敗時は-1）</returns>
	int Play(const std::string& id, const Vector3& pos, const Vector3& rot = Vector3(), float scale = 1.0f);

	// IDが登録されているか
	bool HasEffect(const std::string& id) const { return resources.contains(id); }

	// 再生中のエフェクトの位置を変更
	void SetPos(int playHandle, const Vector3& pos);
	// 再生中のエフェクトの回転を変更（ラジアン・XYZ）
	void SetRot(int playHandle, const Vector3& rot);
	// 再生中のエフェクトの大きさを変更
	void SetScale(int playHandle, float scale);

	// 再生中か
	bool IsPlaying(int playHandle) const;

	/// <summary>一時停止（ポーズ中にエフェクトの時間を止める）</summary>
	void Pause(void) { isPause_ = true; }
	/// <summary>再開（速度はUpdateで毎フレームTimeScaleから設定し直す）</summary>
	void Resume(void) { isPause_ = false; }

	// 指定したエフェクトを停止
	void Stop(int playHandle);
	// 全てのエフェクトを停止（シーン切り替え時など）
	void StopAll(void);

	// 更新
	void Update(void);
	// 描画
	void Draw(void);

private:

	// 初期化
	void Init(void);
	// 解放
	void Release(void);

	// エフェクトのテーブル
	static constexpr const char* TABLE_PATH = "Data/Table/Effect/EffectTable.csv";

	// テーブルの列番号
	enum TABLE_COL
	{
		COL_ID,		// ID
		COL_PATH,	// パス
		COL_SCENE,	// 読み込みシーン
		COL_SIZE,	// 大きさ
		COL_MAX
	};

	// 大きさが書かれていない場合の大きさ
	static constexpr float DEFAULT_SIZE = 1.0f;

	// 読み込んだエフェクトのハンドル（IDで検索）
	std::unordered_map<std::string, int> resources;

	// 見つからなかったIDの一覧（同じエラー表示を毎回出さないため）
	mutable std::unordered_set<std::string> missingIds;

	// 再生中のエフェクトのハンドル
	std::vector<int> playHandles;

	//ポーズ判定
	bool isPause_ = false;
};

using Eff = EffectManager;
