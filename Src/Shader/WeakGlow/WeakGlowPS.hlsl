#include "../Common/VertexToPixelHeader.hlsli"
#define PS_INPUT VertexToPixelLit
#include "../Common/Pixel/PixelShader3DHeader.hlsli"
#include "../Common/Pixel/ModelPixelCommon.hlsli"

cbuffer WeakGlowParam : register(b8)
{
    float4 glowColor;       // rgb: 発光色, a: 発光の強さ
    
    float4 extra;           // x: 透明度, y: 消える進み具合(0～1), z: 光る縁の太さ
    
    float4 dissolveColor;   // rgb: 消えるときの色
};

//疑似乱数
float Hash(float2 p)
{
    return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);

}

float Noise (float2 p)
{
    float2 cell = floor(p);
    float2 local = frac(p);
    float2 blend = local * local * (3.0 - 2.0 * local);
    
    float leftBottom = Hash(cell);
    float rightBottom = Hash(cell + float2(1, 0));
    float leftTop = Hash(cell + float2(0, 1));
    float rightTop = Hash(cell + float2(1, 1));
    
    //横に混ぜてから縦に混ぜる
    return lerp(lerp(leftBottom, rightBottom, blend.x),
                lerp(leftTop, rightTop, blend.x), blend.y);
}

float FBM(float2 p)
{
    float total = 0.0;      //合計値
    float strength = 0.5;   //今の1枚を足す強さ

    for (int octave = 0; octave < 4; octave++)
    {
        total += Noise(p) * strength;

        //次の1枚は模様を2倍細かく、強さを半分にする
        p *= 2.0;
        strength *= 0.5;
    }

    return total;
}


float4 main(PS_INPUT i) : SV_TARGET
{
    
    float4 tex = diffuseMapTexture.Sample(diffuseMapSampler, i.uv);
    float4 base = tex * i.diffuse;
    float3 color = CalcModelColor(base.rgb, i.vwPos, i.normal);
    float3 toCamera = normalize(-i.vwPos);
    
    float rim = pow(1.0 - saturate(abs(dot(normalize(i.normal), toCamera))), 2.0);
    
    color += glowColor.rgb * ((rim * 1.5 + 0.25) * glowColor.a);
    
    
    float dissolveRate = extra.y;   //進み具合
    float edgeWidth = extra.z;      //光る縁の太さ
    
  
    if (extra.y > 0.0)
    {
        
        float resist = FBM(i.uv * 8.0);
        
        float remain = resist - dissolveRate * 1.1;
        clip(remain);

        //消える寸前ほど強く光らせる
        float edgeGlow = 1.0 - saturate(remain / edgeWidth);
        color += dissolveColor.rgb * edgeGlow * 3.0;
        

    }
    
   
    return float4(color, base.a * extra.x);

}
