#include "stdafx.h"
#include "BossSkill_Thunder.h"
#include "Boss.h"
#include "Player.h"

namespace {
	float FOLLOWING_TIME = 0.8f;
	float STOP_TIME = 0.4f;
	float RADIUS = 100.0f;
	int THUNDER_DAMAGE = 25;
}

void BossSkill_Thunder::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;
	if (m_timer <= FOLLOWING_TIME) {
		m_targetPos = m_owner->GetPlayer()->GetPosition();
		
	}

	Vector3 toPlayer = m_targetPos;
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	if (distance < 0.001f) {
		return;
	}
	if (m_timer <= STOP_TIME + FOLLOWING_TIME) {
		if (distance < RADIUS) {
			m_owner->GetPlayer()->TakeDamage(25);
		}
		
		
		m_finished = true;
		m_isCasting = false;
	}
	


	m_marker.SetPosition(m_targetPos);
	m_marker.Update();
	return;
}