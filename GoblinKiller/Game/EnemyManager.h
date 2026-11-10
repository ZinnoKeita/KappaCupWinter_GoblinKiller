#pragma once
#include <vector>
#include "Enemy.h"
class EnemyManager:public IGameObject
{
public:
	enum EnEnemyType {
		en_MeleeEnemy, en_TankEnemy, en_RangedEnemy, en_EnemyNum
	};

	bool Start() override;
	Enemy* Spawn(EnEnemyType type, const Vector3& pos);
	~EnemyManager();

	
private:
	std::vector<Enemy*> m_pool[en_EnemyNum];

};

