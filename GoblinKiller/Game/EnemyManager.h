#pragma once
#include <vector>
#include "Enemy.h"
class EnemyManager:public IGameObject
{
public:
	bool Start() override;
	Enemy* Spawn(const Vector3& pos);
	~EnemyManager();



private:
	std::vector<Enemy*> m_enemies;

};

