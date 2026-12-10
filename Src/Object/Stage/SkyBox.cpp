#include "SkyBox.h"

#include "../../pch.h"
#include "../../Manager/Shader/ShaderResourceManager.h"

namespace
{
	// ±1の立方体（内側から見るのでカリングはOFFで描く）
	const VECTOR CUBE_POS[8] = {
		{ -1.0f, -1.0f, -1.0f }, {  1.0f, -1.0f, -1.0f },
		{  1.0f,  1.0f, -1.0f }, { -1.0f,  1.0f, -1.0f },
		{ -1.0f, -1.0f,  1.0f }, {  1.0f, -1.0f,  1.0f },
		{  1.0f,  1.0f,  1.0f }, { -1.0f,  1.0f,  1.0f },
	};

	const unsigned short CUBE_INDEX[36] = {
		0,1,2, 0,2,3,	// 手前
		5,4,7, 5,7,6,	// 奥
		4,0,3, 4,3,7,	// 左
		1,5,6, 1,6,2,	// 右
		3,2,6, 3,6,7,	// 上
		4,5,1, 4,1,0,	// 下
	};
}

SkyBox::SkyBox() :
	vertexShader(-1),
	pixelShader(-1),
	cloudBuffer(-1),
	time(0.0f),
	vertices()
{
}

void SkyBox::Load(void)
{
	auto& shader = ShaderResourceManager::GetIns();

	// シェーダー読み込み
	shader.CreateVertexShader(VERTEX_SHADER_TYPE::SkyBox);
	shader.CreatePixelShader(PIXEL_SHADER_TYPE::SkyBox);

	vertexShader = shader.GetVertexShader(VERTEX_SHADER_TYPE::SkyBox);
	pixelShader = shader.GetPixelShader(PIXEL_SHADER_TYPE::SkyBox);

	// 雲パラメータ用の定数バッファ
	cloudBuffer = CreateShaderConstantBuffer(sizeof(CloudParam));

	// 頂点作成
	for (int i = 0; i < VERTEX_NUM; i++)
	{
		VERTEX3DSHADER v = {};
		v.pos = CUBE_POS[i];
		v.spos = FLOAT4{ 0.0f, 0.0f, 0.0f, 1.0f };
		v.dif = GetColorU8(255, 255, 255, 255);
		v.spc = GetColorU8(0, 0, 0, 0);
		vertices[i] = v;
	}

	time = 0.0f;
}

void SkyBox::Update(void)
{
	time += FRAME_TIME;
}

void SkyBox::Draw(void)
{
	if (vertexShader < 0 || pixelShader < 0 || cloudBuffer < 0) { return; }

	// 定数バッファ更新
	CloudParam* param = static_cast<CloudParam*>(GetBufferShaderConstantBuffer(cloudBuffer));
	param->time = time;
	param->cloudScale = CLOUD_SCALE;
	param->cloudSpeed = CLOUD_SPEED;
	param->cloudCoverage = CLOUD_COVERAGE;
	param->cloudOpacity = CLOUD_OPACITY;
	UpdateShaderConstantBuffer(cloudBuffer);
	SetShaderConstantBuffer(cloudBuffer, DX_SHADERTYPE_PIXEL, 4);

	// 立方体の内側から見るのでカリングしない
	SetUseBackCulling(FALSE);

	SetUseVertexShader(vertexShader);
	SetUsePixelShader(pixelShader);

	DrawPolygonIndexed3DToShader(vertices, VERTEX_NUM, CUBE_INDEX, POLYGON_NUM);

	SetUseVertexShader(-1);
	SetUsePixelShader(-1);
}

void SkyBox::Release(void)
{
	if (cloudBuffer >= 0)
	{
		DeleteShaderConstantBuffer(cloudBuffer);
		cloudBuffer = -1;
	}
}
