#pragma once
#include <DxLib.h>

// シェーダーで空と雲を描くスカイボックス
class SkyBox
{
public:
	SkyBox();
	~SkyBox() = default;

	// 読み込み
	void Load(void);

	// 更新
	void Update(void);

	// 描画（Actorより前に呼ぶ）
	void Draw(void);

	// 解放
	void Release(void);

private:

	// SkyBoxPS.hlsl の CloudParam(b4) と同じ並び（32バイト）
	struct CloudParam
	{
		float time;
		float cloudScale;
		float cloudSpeed;
		float cloudCoverage;

		float cloudOpacity;
		float padding[3];
	};

	static constexpr int VERTEX_NUM = 8;
	static constexpr int POLYGON_NUM = 12;

	// 雲のパラメータ
	static constexpr float CLOUD_SCALE = 1.5f;		// 雲の細かさ
	static constexpr float CLOUD_SPEED = 0.02f;		// 雲の流れる速さ
	static constexpr float CLOUD_COVERAGE = 0.55f;	// 大きいほど雲が少ない
	static constexpr float CLOUD_OPACITY = 0.9f;	// 雲の濃さ
	static constexpr float FRAME_TIME = 1.0f / 60.0f;

	// シェーダー
	int vertexShader;
	int pixelShader;

	// 雲パラメータ用の定数バッファ
	int cloudBuffer;

	// 経過時間
	float time;

	// 立方体の頂点
	VERTEX3DSHADER vertices[VERTEX_NUM];
};
