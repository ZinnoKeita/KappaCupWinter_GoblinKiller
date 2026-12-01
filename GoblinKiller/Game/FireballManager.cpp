#include "stdafx.h"
#include "FireballManager.h"
#include "Player.h"

namespace {
	const float FIREBALL_SPEED = 3500.0f;
	const float FIREBALL_LIFETIME = 3.0f;
	const int FIREBALL_DAMAGE = 20;
	const float FIREBALL_RADIUS = 80.0f;
	const float FIREBALL_SCALE = 1.0f;
}

bool FireballManager::Start() {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		m_models[i].Init("Assets/modelData/Bullet.tkm");
		m_models[i].SetScale(FIREBALL_SCALE, FIREBALL_SCALE, FIREBALL_SCALE);
		m_models[i].SetShadowCasterFlag(false);
		m_fireballs[i].active = false;
	}

	m_player = FindGO<Player>("player");
	return true;
}

void FireballManager::Fire(const Vector3& start, const Vector3& dir) {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (m_fireballs[i].active) {
			continue;
		}
		m_fireballs[i].active = true;
		m_fireballs[i].pos = start;
		m_fireballs[i].LifeTime = FIREBALL_LIFETIME;
		m_fireballs[i].dir = dir;
		m_fireballs[i].dir.Normalize();

		m_models[i].SetPosition(m_fireballs[i].pos);
		m_models[i].Update();
		return;
	}

}

void FireballManager::Update() {
	if (m_player == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (!m_fireballs[i].active) {
			continue;
		}
		
		m_fireballs[i].LifeTime -= dt;
		if (m_fireballs[i].LifeTime <= 0.0f) {
			m_fireballs[i].active = false;
			continue;
		}

		Vector3 next = m_fireballs[i].pos + m_fireballs[i].dir * (FIREBALL_SPEED * dt);

		Vector3 ToPlayer = m_player->GetPosition() - m_fireballs[i].pos;
		ToPlayer.y = 0.0f;
		if (ToPlayer.Length() <= FIREBALL_RADIUS&&
			m_fireballs[i].pos.y >= m_player->GetPosition().y - FIREBALL_RADIUS &&
			m_fireballs[i].pos.y <= m_player->GetPosition().y + 150 + FIREBALL_RADIUS) {
			m_player->TakeDamage(FIREBALL_DAMAGE);
			m_fireballs[i].active = false;
			continue;
		}
		Vector3 hitPos;
		if (PhysicsWorld::GetInstance()->RayTest(m_fireballs[i].pos, next, hitPos)) {
			m_fireballs[i].active = false;
			continue;
		}


		m_fireballs[i].pos = next;
		m_models[i].SetPosition(m_fireballs[i].pos);
		m_models[i].Update();
		
	}
}

void FireballManager::Render(RenderContext& rc) {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (m_fireballs[i].active) {
			m_models[i].Draw(rc);
		}
	}
	
	
}