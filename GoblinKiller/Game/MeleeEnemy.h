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
	float m_speed;
	float m_attackRange;
	EnemyState m_enemyState = enState_Chase;
	float m_timer = 0.0f;
	bool m_attack = false;

	int m_attackDamage;

	float WINDUPTIMER;
	float RECOVERYTIMER;
	

};

