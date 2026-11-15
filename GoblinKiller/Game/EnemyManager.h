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
	Enemy* SpawnWithFallback(EnEnemyType type, const Vector3& pos);//空きがなければ別の種類で出す
	int GetFreeCount(EnEnemyType type) const;//まだ出ていない敵の数
	bool IsAllPoolFull() const;//全種類の空きが0か
	~EnemyManager();

private:
	std::vector<Enemy*> m_pool[en_EnemyNum];

};

