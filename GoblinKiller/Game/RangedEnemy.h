#pragma once
#include "Enemy.h"
class ArrowManager;
class RangedEnemy:public Enemy
{
public:
	bool Start()override;

protected:
	void InitStatus()override;
	void UpdateAI()override;
	void OnSpawn()override;

private:
	void Approach();
	void Aim();
	void Shoot();
	void Recovery();

	enum EnemyState
	{
		enState_Approach, enState_Aim, enState_Shoot, enState_Recovery
	};

private:
	float m_speed = 0.0f;
	float m_attackRange = 0.0f;

	float m_AimTime = 0.0f;
	float m_recoveryTime = 0.0f;
	float m_arrowHeight = 0.0f;

	float m_timer = 0.0f;

	EnemyState m_enemyState = enState_Approach;

	ArrowManager* m_arrowManager = nullptr;
};

