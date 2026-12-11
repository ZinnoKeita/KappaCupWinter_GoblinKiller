#pragma once

#include "Level3DRender/LevelRender.h"

class Player;
class EnemyManager;
class ArrowManager;
class Boss;
class FireballManager;
class TornadoManager;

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
	TornadoManager* m_tornadoManager = nullptr;

	ModelRender m_stageRender;
	PhysicsStaticObject m_stagePhysics;

	void InitCaveLights();//洞窟の結晶などの明かりを置く
	std::vector<std::unique_ptr<PointLight>> m_caveLights;//Gameが消えると一緒に消える

	bool m_isBossSpawned = false;
};

