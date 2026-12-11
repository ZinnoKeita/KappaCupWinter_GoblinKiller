#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "EnemyManager.h"
#include "ArrowManager.h"
#include "Boss.h"
#include "Clear.h"
#include "Title.h"
#include "FireballManager.h"
#include "TornadoManager.h"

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


Game::~Game() {
	//Gameが消えるときに、自分が作ったものも消す
	if (m_player != nullptr) {
		DeleteGO(m_player);
		m_player = nullptr;
	}
	if (m_enemyManager != nullptr) {
		DeleteGO(m_enemyManager);
		m_enemyManager = nullptr;
	}
	if (m_arrowManager != nullptr) {
		DeleteGO(m_arrowManager);
		m_arrowManager = nullptr;
	}
	if (m_fireballManager != nullptr) {
		DeleteGO(m_fireballManager);
		m_fireballManager = nullptr;
	}
	if (m_tornadoManager != nullptr) {
		DeleteGO(m_tornadoManager);
		m_tornadoManager = nullptr;
	}
	if (m_boss != nullptr) {
		DeleteGO(m_boss);
		m_boss = nullptr;
	}
}


bool Game::Start()
{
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
	InitCaveLights();


	//本マップ（洞窟の闘技場）。仮マップに戻すときは karisute3_inside.tkm
	m_stageRender.Init("Assets/modelData/stage/cave_arena.tkm");
	//m_stageRender.SetShadowCasterFlag(false);
	m_stageRender.SetPosition(0.0f, 0.0f, 0.0f);
	m_stageRender.Update();

	m_stagePhysics.CreateFromModel(
		m_stageRender.GetModel(),
		m_stageRender.GetModel().GetWorldMatrix()
	);



	m_player = NewGO<Player>(0, "player");

	m_arrowManager = NewGO<ArrowManager>(0, "arrowManager");

	m_enemyManager = NewGO<EnemyManager>(0, "enemyManager");

	m_fireballManager = NewGO<FireballManager>(0, "fireballManager");

	//ボスの技がFindGOで探すので、ボスより前に作る
	m_tornadoManager = NewGO<TornadoManager>(0, "tornadoManager");

	m_boss = NewGO<Boss>(0, "enemy");

	/*MeleeEnemy* enemy = NewGO<MeleeEnemy>(0, "enemy");
	enemy->SetPosition(Vector3(0.0f, 0.0f, 800.0f));*/

	//SkyCube* sky = NewGO<SkyCube>(0, "skyCube");
	//sky->SetType(enSkyCubeType_Night);   // 空の種類
	//sky->SetLuminance(0.5f);             // 明るさ(1.0が標準)

	return true;
}

void Game::Update()
{

	//ボスのStartが終わってから出す（Start前にSpawnするとモデルが準備できていない）
	if (!m_isBossSpawned && m_boss->IsStart()) {
		m_boss->Spawn(Vector3(0.0f, 0.0f, 800.0f));
		m_isBossSpawned = true;
	}

	//ボスを倒したらクリア画面へ
	if (m_isBossSpawned && m_boss->IsDefeated()) {
		NewGO<Clear>(0, "clear");
		DeleteGO(this);
		return;
	}

	//プレイヤーが倒れていてAボタンが押されたらリトライ
	if (m_player->IsDown() && g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<Game>(0, "game");
		DeleteGO(this);
		return;
	}
	//プレイヤーが倒れていてBボタンが押されたらタイトルへ
	if (m_player->IsDown() && g_pad[0]->IsTrigger(enButtonB)) {
		NewGO<Title>(0, "title");
		DeleteGO(this);
		return;
	}
	////当たり判定を可視化する。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	//if (g_pad[0]->IsTrigger(enButtonStart)&&m_enemyManager!=nullptr) {
	//	//m_enemyManager->Spawn(Vector3(0.0f, 0.0f, 800.0f));
	//	m_enemyManager->Spawn(EnemyManager::en_MeleeEnemy,Vector3(0.0f, 0.0f, 800.0f));
	//}
	//if (g_pad[0]->IsTrigger(enButtonLeft)&&m_enemyManager!=nullptr) {
	//	//m_enemyManager->Spawn(Vector3(0.0f, 0.0f, 800.0f));
	//	m_enemyManager->Spawn(EnemyManager::en_TankEnemy,Vector3(0.0f, 0.0f, 800.0f));
	//}

	//if (g_pad[0]->IsTrigger(enButtonRight)&&m_enemyManager!=nullptr) {
	//	/*Vector3 start(0.0f, 100.0f, 800.0f);

	//	Vector3 target = m_player->GetPosition();
	//	target.y += 100.0f;

	//	Vector3 dir = target - start;
	//	dir.Normalize();

	//	m_arrowManager->Fire(start, dir);*/
	//	m_enemyManager->Spawn(EnemyManager::en_RangedEnemy, Vector3(0.0f, 0.0f, 800.0f));
	//}

	//if (g_pad[0]->IsTrigger(enButtonUp) && m_boss != nullptr&&m_boss->IsStart()&&!m_boss->IsActive()) {
	//	m_boss->Spawn(Vector3(0.0f, 0.0f, 800.0f));
	//}

	m_stageRender.Update();
}

void Game::InitCaveLights() {
	for (const auto& data : CAVE_LIGHTS) {
		auto light = std::make_unique<PointLight>();
		light->Init();
		light->SetPosition(data.position);
		light->SetColor(data.color * data.intensity);
		light->SetRange(data.range);
		light->Update();
		m_caveLights.push_back(std::move(light));
	}
}

void Game::Render(RenderContext& rc) {
	//ライトの「カメラから見た位置」を毎フレーム計算し直す
	//（エンジンは画面を16×16のマスに分けて、マスごとに届くライトを選んでいる。
	//　古いカメラの位置のままだと、マスの選び方がずれて光がモザイクのようになる）
	//カメラはプレイヤーのUpdateで動くので、全部のUpdateが終わったあとのRenderで行う
	for (auto& light : m_caveLights) {
		light->Update();
	}

	m_stageRender.Draw(rc);
}