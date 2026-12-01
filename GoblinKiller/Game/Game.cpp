#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "EnemyManager.h"
#include "ArrowManager.h"
#include "Boss.h"
#include "Clear.h"
#include "Title.h"
#include "FireballManager.h"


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
	if (m_boss != nullptr) {
		DeleteGO(m_boss);
		m_boss = nullptr;
	}
}


bool Game::Start()
{
	//レイトレーシングを切る（Drawしていないモデルが映り込んで残像になるのを防ぐ）
	g_renderingEngine->DisableRaytracing();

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

void Game::Render(RenderContext& rc) {
	m_stageRender.Draw(rc);
}