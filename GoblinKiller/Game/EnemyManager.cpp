#include "stdafx.h"
#include "EnemyManager.h"
#include "MeleeEnemy.h"
#include "TankEnemy.h"
#include "RangedEnemy.h"

namespace {
	const int MELEEPOOL_SIZE = 5;
	const int TANKPOOL_SIZE = 3;
	const int RANGEDPOOL_SIZE = 3;
}


bool EnemyManager::Start() {
	

	for (int i = 0;i < MELEEPOOL_SIZE;i++) {
		MeleeEnemy* enemy = NewGO <MeleeEnemy>(0, "enemy");
		if (enemy != nullptr) {
			m_pool[en_MeleeEnemy].push_back(enemy);
		}
	}

	for (int i = 0;i < TANKPOOL_SIZE;i++) {
		TankEnemy* enemy = NewGO<TankEnemy>(0, "enemy");
		if (enemy != nullptr) {
			m_pool[en_TankEnemy].push_back(enemy);
		}
	}

	for (int i = 0;i < RANGEDPOOL_SIZE;i++) {
		RangedEnemy* enemy = NewGO<RangedEnemy>(0, "enemy");
		if (enemy != nullptr) {
			m_pool[en_RangedEnemy].push_back(enemy);
		}
	}
	

	return true;
}

EnemyManager::~EnemyManager() {
	
	for (int t = 0;t < en_EnemyNum;t++) {
		for (Enemy* enemy : m_pool[t]) {
			DeleteGO(enemy);
		}
		m_pool[t].clear();
	}
}

Enemy* EnemyManager::Spawn(EnEnemyType type, const Vector3& pos) {
	
	if (type < 0 || type >= en_EnemyNum) {
		return nullptr;
	}
	for (Enemy* enemy : m_pool[type]) {
		if (enemy->IsStart() && !enemy->IsActive()) {
			enemy->Spawn(pos);
			return enemy;
		}
	}
	return nullptr;
}



