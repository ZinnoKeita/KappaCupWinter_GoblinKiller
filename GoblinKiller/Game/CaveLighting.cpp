#include "stdafx.h"
#include "CaveLighting.h"

namespace {
	//洞窟の明かり（cave_arena_layout_k2.json の lights と同じ配置）
	struct CaveLightData {
		Vector3 position;
		Vector3 color;
		float intensity;//色にかける強さ
		float range;//光が届く距離
	};
	const Vector3 CRYSTAL_RED = { 1.0f, 0.16f, 0.12f };//床の近くの赤い結晶
	const Vector3 CEILING_RED = { 1.0f, 0.2f, 0.15f };//天井の結晶
	const CaveLightData CAVE_LIGHTS[] = {
		{ {  2697.1f,  210.0f,  1290.6f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ {  1735.6f,  210.0f,  2434.7f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ { -2295.8f,  210.0f,  1915.5f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ { -2987.2f,  210.0f,   128.6f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ { -2658.4f,  210.0f, -1368.5f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ { -1192.5f,  210.0f, -2741.9f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ {   382.5f,  210.0f, -2965.4f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ {  2288.9f,  210.0f, -1923.8f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ {  2884.4f,  210.0f,  -787.8f }, CRYSTAL_RED, 3.0f, 1800.0f },
		{ {   902.0f, 2640.0f, -1273.0f }, CEILING_RED, 2.0f, 1600.0f },
		{ { -1846.0f, 2533.0f,   733.0f }, CEILING_RED, 2.0f, 1600.0f },
		{ { -1739.0f, 2595.0f,   -41.0f }, CEILING_RED, 2.0f, 1600.0f },
		{ { -1134.0f, 2578.0f,  1409.0f }, CEILING_RED, 2.0f, 1600.0f },
		{ {   559.0f, 2775.0f,  -579.0f }, CEILING_RED, 2.0f, 1600.0f },
		//闘技場の真ん中を少しだけ照らす（真っ暗で敵が見えなくならないように）
		{ { 0.0f, 1800.0f, 0.0f }, { 0.55f, 0.52f, 0.58f }, 0.45f, 4500.0f },
	};

	//影の中の明るさ（jsonの0.11, 0.1, 0.12の3分の1くらいにして、少し紫がかった暗さにする）
	const Vector3 CAVE_AMBIENT = { 0.035f, 0.032f, 0.04f };
	//画面全体の明るさの目標（エンジンの初期値は0.18。暗い場面を自動で明るくしすぎないように下げる）
	const float CAVE_MIDDLE_GRAY = 0.1f;
}

namespace CaveLighting {
	void Init(std::vector<std::unique_ptr<PointLight>>& lights) {
		//レイトレーシングを切る（Drawしていないモデルが映り込んで残像になるのを防ぐ）
		g_renderingEngine->DisableRaytracing();

		// IBL（イメージベースドライティング）を環境光に使わない。
		g_renderingEngine->DisableIBLTextureForAmbient();

		// アンビエントライト（環境光）を設定。洞窟なので暗い紫がかった色にする。
		g_renderingEngine->SetAmbient(CAVE_AMBIENT);

		// 0番のディレクションライトを設定。カラーが0なので実質オフ（洞窟に太陽は入らない）。
		g_renderingEngine->SetDirectionLight(0, Vector3::One, Vector3::Zero);

		//自動で明るさを合わせるしくみが、暗い洞窟を明るくしすぎないようにする
		g_renderingEngine->SetSceneMiddleGray(CAVE_MIDDLE_GRAY);

		//光は結晶の明かりだけにする
		for (const auto& data : CAVE_LIGHTS) {
			auto light = std::make_unique<PointLight>();
			light->Init();
			light->SetPosition(data.position);
			light->SetColor(data.color * data.intensity);
			light->SetRange(data.range);
			light->Update();
			lights.push_back(std::move(light));
		}
	}
}
