#include "stdafx.h"
#include "MeleeEnemy.h"
#include "Player.h"

namespace {
	
}



void MeleeEnemy::InitStatus() {
	m_maxHp = 100;
	m_damageRate = 1.0f;

	m_boxHalfSize = Vector3(50.0f, 50.0f, 50.0f);
	m_boxCenterHeight = 50.0f;

	m_speed = 200.0f;
	m_attackRange = 110.0f;

	WINDUPTIMER = 0.6f;
	RECOVERYTIMER = 0.8f;

	m_attackDamage = 15;

}

void MeleeEnemy::OnSpawn() {
	m_enemyState = enState_Chase;
	m_timer = 0.0f;
	m_attack = false;
}

void MeleeEnemy::UpdateAI() {
	if (m_player == nullptr || m_player->IsDown()) {
		return;
	}
	switch (m_enemyState)
	{
	case enState_Chase:
		Chase();
		break;
	case enState_Windup:
		Windup();
		break;
	case enState_Attack:
		Attack();
		break;
	case enState_Recovery:
		Recovery();
		break;
	default:
		break;
	}
}

void MeleeEnemy::Chase() {
	float dt = g_gameTime->GetFrameDeltaTime();

	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	if (distance < 0.001f) {
		return;
	}

	Vector3 dir = toPlayer;
	dir.Normalize();
	
	m_rotation.SetRotationY(atan2f(dir.x, dir.z));
	if (distance < m_attackRange) {
		m_timer = 0.0f;
		m_enemyState = enState_Windup;
		return;
	}
	m_position += dir * (m_speed * dt);
	
}

void MeleeEnemy::Windup() {
	float dt = g_gameTime->GetFrameDeltaTime();
	

	m_timer += dt;
	if (m_timer >= WINDUPTIMER) {
		m_enemyState = enState_Attack;
		m_timer = 0.0f;
	}
}

void MeleeEnemy::Attack() {
	Vector3 toPlayer =m_player->GetPosition() - m_position;
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	
	if (distance<=m_attackRange*1.2f) {
		m_player->TakeDamage(m_attackDamage);
		m_attack = true;
	}
	m_enemyState = enState_Recovery;
}

void MeleeEnemy::Recovery() {
	m_attack = false;
	float dt = g_gameTime->GetFrameDeltaTime();
	

	m_timer += dt;
	if (m_timer >= RECOVERYTIMER) {
		m_enemyState = enState_Chase;
	}
	
}