/*!
 * @brief	エフェクト用のモデルシェーダー（ライトの影響を受けない・加算合成で光って見える）
 */

// モデル用の定数バッファ（エンジンが毎回送ってくれる）
cbuffer ModelCb : register(b0)
{
    float4x4 mWorld;
    float4x4 mView;
    float4x4 mProj;
};

// エフェクト用の定数バッファ（EffectModelのm_effectCBが毎回送られる）
cbuffer EffectCb : register(b1)
{
    float4 effectColor;   // rgb = 色×明るさ、a = 濃さ
    float4 uvOffset;      // xy = UVをずらす量（模様を流すのに使う）
};

// 頂点シェーダーへの入力（エンジンの頂点の並びと同じにする）
struct SVSIn
{
    float4 pos : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 tangent : TANGENT;
    float3 biNormal : BINORMAL;
    int4 Indices : BLENDINDICES0;
    float4 Weights : BLENDWEIGHT0;
};

// ピクセルシェーダーへの入力
struct SPSIn
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
};

Texture2D<float4> albedoTexture : register(t0);  // エフェクトの模様（白い絵＋アルファ）
sampler Sampler : register(s0);

SPSIn VSMain(SVSIn vsIn)
{
    SPSIn psIn;
    float4 pos = mul(mWorld, vsIn.pos);
    pos = mul(mView, pos);
    pos = mul(mProj, pos);
    psIn.pos = pos;
    psIn.uv = vsIn.uv + uvOffset.xy;
    return psIn;
}

float4 PSMain(SPSIn psIn) : SV_Target0
{
    float4 tex = albedoTexture.Sample(Sampler, psIn.uv);
    float alpha = tex.a * effectColor.a;
    // 加算合成（足し算）なので、先にアルファを掛けておく。明るさが1より大きいとブルームで光る
    return float4(tex.rgb * effectColor.rgb * alpha, alpha);
}