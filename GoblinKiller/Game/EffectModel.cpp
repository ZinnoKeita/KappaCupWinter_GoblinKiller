#include "stdafx.h"
#include "EffectModel.h"

void EffectModel::Init(const char* tkmFilePath) {
	ModelInitData initData;
	initData.m_tkmFilePath = tkmFilePath;
	initData.m_fxFilePath = "Assets/shader/effectModel.fx";
	initData.m_vsEntryPointFunc = "VSMain";
	initData.m_vsSkinEntryPointFunc = "VSMain";
	initData.m_psEntryPointFunc = "PSMain";
	//エフェクトのモデルはY軸が上で作られている
	initData.m_modelUpAxis = enModelUpAxisY;
	//加算合成：後ろの色に足すので、重なるほど明るくなる
	initData.m_alphaBlendMode = AlphaBlendMode_Add;
	//透けるので奥のものを隠さないように、深度は書き込まない（壁の向こうには隠れる）
	initData.m_isDepthWrite = false;
	//裏側も描く（竜巻の内側なども見えるように）
	initData.m_cullMode = D3D12_CULL_MODE_NONE;
	//色を毎フレーム送る
	initData.m_expandConstantBuffer = &m_effectCB;
	initData.m_expandConstantBufferSize = sizeof(m_effectCB);

	m_model.SetShadowCasterFlag(false);
	m_model.InitForwardRendering(initData);
	m_model.Update();
}
