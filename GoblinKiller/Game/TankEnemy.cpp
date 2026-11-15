#include "stdafx.h"
#include "TankEnemy.h"

void TankEnemy::InitStatus() {
	MeleeEnemy::InitStatus();
	m_maxHp = 350;
	m_speed = 100.0f;
	m_windupTime = 1.0f;
	m_recoveryTime = 1.2f;
	m_attackDamage = 30;
	//m_boxHalfSize.Scale(1.5f);
	m_boxCenterHeight *= 1.5f;

	m_modelScale = Vector3(1.5f, 1.5f, 1.5f);

}
