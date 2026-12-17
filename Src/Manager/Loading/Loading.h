#pragma once

class Loading
{
public:
	// シングルトン（生成・取得・削除）
	static void CreateInstance(void) { if (ins == nullptr) { ins = new Loading(); } };
	static Loading* GetInstance(void) { return ins; };
	static void DeleteInstance(void) { if (ins != nullptr) { delete ins; ins = nullptr; } }

private:
	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	Loading();
	~Loading();

	// コピー・ムーブ操作を禁止
	Loading(const Loading&) = delete;
	Loading& operator=(const Loading&) = delete;
	Loading(Loading&&) = delete;
	Loading& operator=(Loading&&) = delete;

	// 下記をコンパイルエラーさせるため 上記を追加
	// Loading copy = *Loading::GetInstance();
	// Loading copied(*Loading::GetInstance());
	// Loading moved = std::move(*Loading::GetInstance());
public:

	void Init(void);		// 初期化
	void Load(void);		// 読み込み
	void Update(void);		// 更新
	void Draw(void);		// 描画
	void Release(void);		// 解放

	void StartAsyncLoad(void);	// 非同期ロードの開始
	void EndAsyncLoad(void);	// 非同期ロードの終了

	// ロード中かを返す。
	bool IsLoading(void) { return isLoading; }

	// 任務（「すべての敵を撃破せよ」）を表示するか（ゲーム本編を読み込むときにtrue）
	void SetShowMission(bool flg) { isShowMission_ = flg; }

private:

	// 静的インスタンス
	static Loading* ins;

	// 最低でもロード画面を表示する時間
	static constexpr int MIN_LOAD_TIME = 0;	// 60fps(1秒) * x
	// 任務を表示するときに最低でもロード画面を表示する時間（読めるように2秒）
	static constexpr int MISSION_MIN_LOAD_TIME = 180;

	// 任務の文字
	static constexpr const char* MISSION_LABEL = "任務：";
	static constexpr const char* MISSION_TEXT = "異界すべての敵を撃破せよ";
	// 任務の文字色
	static constexpr unsigned int MISSION_LABEL_COLOR = 0xffd040;
	static constexpr unsigned int MISSION_TEXT_COLOR = 0xffffff;

	// 画像ハンドル


	int animCounter;
	int animInterval;

	// ロード中の判定用
	bool isLoading;

	// 任務を表示するか
	bool isShowMission_;

	// 最低でもロード画面を表示する時間の範囲
	int loadTimer;

	// 任務の描画
	void DrawMission(void) const;
};
