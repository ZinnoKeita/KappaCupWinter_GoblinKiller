#pragma once

#include "Level3DRender/LevelRender.h"

class Player;
class EnemyManager;
class ArrowManager;
class Boss;
class FireballManager;

class Game : public IGameObject
{
public:
	Game() {}
	~Game();

	bool Start()override;
	void Update()override;

	void Render(RenderContext& rc)override;


private:
	Player* m_player = nullptr;
	EnemyManager* m_enemyManager = nullptr;
	ArrowManager* m_arrowManager = nullptr;
	Boss* m_boss = nullptr;
	FireballManager* m_fireballManager = nullptr;

	ModelRender m_stageRender;
	PhysicsStaticObject m_stagePhysics;

	bool m_isBossSpawned = false;
};

