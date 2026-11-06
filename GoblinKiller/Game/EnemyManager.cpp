#include "stdafx.h"
#include "EnemyManager.h"
#include "MeleeEnemy.h"

namespace {
	const int POOL_SIZE = 5;
}


bool EnemyManager::Start() {
	for (int i = 0;i < POOL_SIZE;i++) {
		MeleeEnemy* enemy = NewGO<MeleeEnemy>(0, "enemy");
		if (enemy != nullptr) {
			m_enemies.push_back(enemy);
		}
	}
	return true;
}

EnemyManager::~EnemyManager() {
	for (Enemy* enemy : m_enemies) {
		DeleteGO(enemy);
	}
	m_enemies.clear();
}

Enemy* EnemyManager::Spawn(const Vector3& pos) {
	for (Enemy* enemy : m_enemies) {
		if (enemy->IsStart() && !enemy->IsActive()) {
			enemy->Spawn(pos);
			return enemy;
		}
	}
	return nullptr;
}



