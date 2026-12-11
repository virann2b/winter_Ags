#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

// 画像の管理
// Data/Image/ImageTable.csv（ImageTableEdit.xlsm から出力）を読み込み、IDで画像を取り出す
class ImageManager
{
private:

	// コンストラクタ/デストラクタ
	ImageManager(void);
	~ImageManager(void) = default;

	// コピー・ムーブ操作を禁止
	ImageManager(const ImageManager&) = delete;
	ImageManager& operator=(const ImageManager&) = delete;
	ImageManager(ImageManager&&) = delete;
	ImageManager& operator=(ImageManager&&) = delete;

	static ImageManager* ins;

public:

#pragma region シングルトン定義
	// 生成/初期化処理
	static void CreateIns(void) { if (ins == nullptr) { ins = new ImageManager(); ins->Init(); } }
	// 取得
	static ImageManager& GetIns(void) { return *ins; }
	// 終了処理/削除
	static void DeleteIns(void) { if (ins != nullptr) { ins->Release(); delete ins; ins = nullptr; } }
#pragma endregion

	// 画像の情報
	struct ImageData
	{
		int handle = -1;	// 画像ハンドル（分割画像の場合は1枚目）
		int sizeX = 0;		// 横幅（分割画像の場合は1コマ分）
		int sizeY = 0;		// 高さ（分割画像の場合は1コマ分）

		int divX = 1;		// 横の分割数
		int divY = 1;		// 縦の分割数

		// 分割画像のハンドル（左上から右へ、段ごとに順番。Singleの場合は空）
		std::vector<int> divHandles;

		// 分割画像の指定コマのハンドル（範囲外・Singleの場合は1枚目）
		int GetDivHandle(int index) const
		{
			if (index < 0 || index >= (int)divHandles.size()) { return handle; }
			return divHandles[index];
		}
	};

	// 画像の取得（IDはImageTableのIDと同じ文字列。見つからない場合は空の画像を返す）
	const ImageData& GetImage(const std::string& id) const;

	// IDが登録されているか
	bool HasImage(const std::string& id) const { return images.contains(id); }

private:

	// テーブルの列番号
	enum TABLE_COL
	{
		COL_ID,		// ID
		COL_PATH,	// パス
		COL_SCENE,	// 読み込みシーン
		COL_TYPE,	// タイプ（Single / Div）
		COL_DIV_X,	// 横の分割数
		COL_DIV_Y,	// 縦の分割数

		COL_MAX
	};

	// テーブルのパス
	static constexpr const char* TABLE_PATH = "Data/Image/ImageTable.csv";

	// 初期化
	void Init(void);
	// 解放
	void Release(void);

	// 1行分の画像を読み込む
	void LoadImageData(const std::string& id, const std::string& path, const std::string& type, int divX, int divY);

	// 読み込んだ画像（IDで検索）
	std::unordered_map<std::string, ImageData> images;

	// 見つからなかったときに返す空の画像
	ImageData emptyImage;

	// 見つからなかったIDの一覧（同じエラー表示を毎フレーム出さないため）
	mutable std::unordered_set<std::string> missingIds;
};

using Img = ImageManager;
