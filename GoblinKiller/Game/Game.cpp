#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "EnemyManager.h"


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
}


bool Game::Start()
{

	m_stageRender.Init("Assets/modelData/entyuu.tkm");
	m_stageRender.SetPosition(0.0f, 0.0f, 0.0f);
	m_stageRender.Update();

	m_stagePhysics.CreateFromModel(
		m_stageRender.GetModel(),
		m_stageRender.GetModel().GetWorldMatrix()
	);



	m_player = NewGO<Player>(0, "player");

	m_enemyManager = NewGO<EnemyManager>(0, "nemeyManager");

	/*MeleeEnemy* enemy = NewGO<MeleeEnemy>(0, "enemy");
	enemy->SetPosition(Vector3(0.0f, 0.0f, 800.0f));*/

	return true;
}

void Game::Update()
{
	////当たり判定を可視化する。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	if (g_pad[0]->IsTrigger(enButtonStart)) {
		m_enemyManager->Spawn(Vector3(0.0f, 0.0f, 800.0f));
	}

	m_stageRender.Update();
}

void Game::Render(RenderContext& rc) {
	m_stageRender.Draw(rc);
}