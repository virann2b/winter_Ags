#pragma once

#include "ShaderBase.h"

#include "../../../pch.h"

#include "../../../Common/Vector3.h"

#include "../../../Manager/Shader/ShaderResourceManager.h"

/// <summary>
/// 弱点を突かれた時に属性の色で光らせるシェーダー
/// 光の強さが0の間はシェーダーを使わず、通常の描画のまま
/// </summary>
class WeakGlowShader : public ShaderBase
{
public:

	/// <param name="model">光らせるモデル（頂点タイプの判定に使う）</param>
	WeakGlowShader(int model) :
		ShaderBase(),
		model(model),
		constantBufferHandle(-1),
		param{},
		isUsable_(false)
	{
	}
	~WeakGlowShader() override = default;

	void Init(void) override
	{
		//モデルの頂点タイプから使う頂点シェーダーを決める
		VERTEX_SHADER_TYPE vsType = VERTEX_SHADER_TYPE::Default1Frame;
		isUsable_ = true;
		switch (MV1GetTriangleListVertexType(model, 0))
		{
		case DX_MV1_VERTEX_TYPE_1FRAME:			vsType = VERTEX_SHADER_TYPE::Default1Frame; break;
		case DX_MV1_VERTEX_TYPE_4FRAME:			vsType = VERTEX_SHADER_TYPE::Default4Frame; break;
		case DX_MV1_VERTEX_TYPE_8FRAME:			vsType = VERTEX_SHADER_TYPE::Default8Frame; break;
		case DX_MV1_VERTEX_TYPE_NMAP_1FRAME:	vsType = VERTEX_SHADER_TYPE::DefaultNMap1Frame; break;
		case DX_MV1_VERTEX_TYPE_NMAP_4FRAME:	vsType = VERTEX_SHADER_TYPE::DefaultNMap4Frame; break;
		case DX_MV1_VERTEX_TYPE_NMAP_8FRAME:	vsType = VERTEX_SHADER_TYPE::DefaultNMap8Frame; break;
		//対応していない頂点タイプは光らせない（通常描画のまま）
		default: isUsable_ = false; break;
		}
		if (!isUsable_) { return; }

		ShaderResourceManager& manager = ShaderResourceManager::GetIns();

		manager.CreateVertexShader(vsType);
		manager.CreatePixelShader(PIXEL_SHADER_TYPE::WeakGlow);

		vertexShaderHandle = manager.GetVertexShader(vsType);
		pixelShaderHandle = manager.GetPixelShader(PIXEL_SHADER_TYPE::WeakGlow);

		//シェーダーが読み込めなかった場合（.csoが無いなど）は光らせない
		if (vertexShaderHandle == -1 || pixelShaderHandle == -1) { isUsable_ = false; return; }

		constantBufferHandle = CreateShaderConstantBuffer(sizeof(PARAM));
	}

	/// <summary>光の色と強さを設定</summary>
	/// <param name="color">光の色（0～1）</param>
	/// <param name="strength">光の強さ（0で光らない）</param>
	void SetGlow(const Vector3& color, float strength)
	{
		param.r = color.x;
		param.g = color.y;
		param.b = color.z;
		param.strength = strength;
	}

	/// <summary>透明度を設定（出現演出などで使う）</summary>
	/// <param name="alpha">透明度（1で不透明、0で完全に透明）</param>
	void SetAlpha(float alpha)
	{
		param.alpha = alpha;

		//DxLibに半透明のモデルとして描画させる（アルファブレンドを有効にする）
		MV1SetOpacityRate(model, alpha);
	}

	/// <summary>消える演出の進み具合を設定（0で通常、1で完全に消える）</summary>
	void SetDissolve(float rate) { param.dissolve = rate; }

	void Apply(void) override
	{
		//光っていない間は通常の描画のまま
		if (!IsGlowing()) { return; }

		//パラメータをシェーダーへ送る
		PARAM* buffer = static_cast<PARAM*>(GetBufferShaderConstantBuffer(constantBufferHandle));
		*buffer = param;
		UpdateShaderConstantBuffer(constantBufferHandle);
		SetShaderConstantBuffer(constantBufferHandle, DX_SHADERTYPE_PIXEL, CONSTANT_BUFFER_SLOT);

		ShaderBase::Apply();
	}

	void ResetApply(void) override
	{
		if (!IsGlowing()) { return; }

		SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, CONSTANT_BUFFER_SLOT);

		ShaderBase::ResetApply();
	}

	void Release(void) override
	{
		if (constantBufferHandle != -1)
		{
			DeleteShaderConstantBuffer(constantBufferHandle);
			constantBufferHandle = -1;
		}

		ShaderBase::Release();
	}

private:

	//シェーダー側の register(b8) に合わせる
	static constexpr int CONSTANT_BUFFER_SLOT = 8;

	//シェーダーへ送るパラメータ（float4 ×3 の並びに合わせる）
	struct PARAM
	{
		float r, g, b;				//光の色
		float strength;				//光の強さ
		float alpha = 1.0f;			//透明度
		float dissolve = 0.0f;		//消える進み具合
		float edgeWidth = 0.08f;	//光る縁の太さ
		float pad = 0.0f;
		float edgeR = 0.3f, edgeG = 1.0f, edgeB = 0.4f;	//縁
		float pad2 = 0.0f;
	};

	//光らせるモデル
	int model;

	//定数バッファ
	int constantBufferHandle;

	PARAM param;

	//このモデルで使えるか
	bool isUsable_;

	//シェーダーを使う状態(光っている、または透明になっている間）
	bool IsGlowing(void) const { return isUsable_ && (param.strength > 0.0f || param.alpha < 1.0f || param.dissolve > 0.0f); }
};
