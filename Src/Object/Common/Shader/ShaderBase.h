#pragma once

class ShaderBase
{
public:

    ShaderBase();

    virtual ~ShaderBase() = default;

    // シェーダーの初期化
    virtual void Init(void) {}

    // シェーダーの更新
    virtual void Update(void) {}

    // シェーダーを描画に適用
    virtual void Apply(void);

    // シェーダーの設定リセット
    virtual void ResetApply(void);

    // シェーダー固有リソースの解放
    virtual void Release(void);

    // モデルをシェーダー側で描くか（trueなら ActorBase は DrawModel を呼ぶ）
    virtual bool IsDrawModelSelf(void) const { return false; }

    // モデルをシェーダー側で描く（メッシュごとにシェーダーを切り替えたい場合など）
    virtual void DrawModel(int model) {}

protected:

    // 頂点シェーダーのハンドル
    int vertexShaderHandle;

    // ピクセルシェーダーのハンドル
    int pixelShaderHandle;
};