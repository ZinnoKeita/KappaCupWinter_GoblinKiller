#pragma once
#include "Enemy.h"

class Player;

class MeleeEnemy:public Enemy
{
protected:
	void InitStatus()override;
	void UpdateAI()override;
	void OnSpawn() override;
private:
	enum EnemyState
	{
		enState_Chase, enState_Windup, enState_Attack, enState_Recovery
	};

	void Chase();
	void Windup();
	void Attack();
	void Recovery();
protected:
	float m_speed = 0.0f;
	float m_attackRange = 0.0f;
	EnemyState m_enemyState = enState_Chase;
	float m_timer = 0.0f;

	int m_attackDamage = 0;

	float m_windupTime = 0.0f;
	float m_recoveryTime = 0.0f;
	

};

