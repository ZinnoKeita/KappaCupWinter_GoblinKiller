#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "EnemyManager.h"
#include "ArrowManager.h"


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
}


bool Game::Start()
{

	m_stageRender.Init("Assets/modelData/karisute3.tkm");
	m_stageRender.SetPosition(0.0f, 0.0f, 0.0f);
	m_stageRender.Update();

	m_stagePhysics.CreateFromModel(
		m_stageRender.GetModel(),
		m_stageRender.GetModel().GetWorldMatrix()
	);



	m_player = NewGO<Player>(0, "player");

	m_arrowManager = NewGO<ArrowManager>(0, "arrowManager");

	m_enemyManager = NewGO<EnemyManager>(0, "nemeyManager");

	/*MeleeEnemy* enemy = NewGO<MeleeEnemy>(0, "enemy");
	enemy->SetPosition(Vector3(0.0f, 0.0f, 800.0f));*/

	return true;
}

void Game::Update()
{
	////当たり判定を可視化する。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	if (g_pad[0]->IsTrigger(enButtonStart)&&m_enemyManager!=nullptr) {
		//m_enemyManager->Spawn(Vector3(0.0f, 0.0f, 800.0f));
		m_enemyManager->Spawn(EnemyManager::en_MeleeEnemy,Vector3(0.0f, 0.0f, 800.0f));
	}
	if (g_pad[0]->IsTrigger(enButtonLeft)&&m_enemyManager!=nullptr) {
		//m_enemyManager->Spawn(Vector3(0.0f, 0.0f, 800.0f));
		m_enemyManager->Spawn(EnemyManager::en_TankEnemy,Vector3(0.0f, 0.0f, 800.0f));
	}

	if (g_pad[0]->IsTrigger(enButtonRight)&&m_enemyManager!=nullptr) {
		/*Vector3 start(0.0f, 100.0f, 800.0f);

		Vector3 target = m_player->GetPosition();
		target.y += 100.0f;

		Vector3 dir = target - start;
		dir.Normalize();

		m_arrowManager->Fire(start, dir);*/
		m_enemyManager->Spawn(EnemyManager::en_RangedEnemy, Vector3(0.0f, 0.0f, 800.0f));
	}


	m_stageRender.Update();
}

void Game::Render(RenderContext& rc) {
	m_stageRender.Draw(rc);
}