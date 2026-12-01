#include "stdafx.h"
#include "BossSkill_Fireball.h"
#include "Boss.h"
#include "Player.h"
#include "FireballManager.h"

namespace {
	const int FIRE_COUNT = 3;
	const float CHARGE_TIME = 1.3f;
	const float SHOT_INTERVAL = 0.9f;
	const float FIREBALL_COOLDOWN = 9.0f;
	const float FIRE_HEIGHT = 400.0f;
}

void BossSkill_Fireball::OnInit() {
	m_cooldown = FIREBALL_COOLDOWN;
	m_fireballManager = FindGO<FireballManager>("fireballManager");
	m_chargeModel.Init("Assets/modelData/Bullet.tkm");
	m_chargeModel.SetShadowCasterFlag(false);
}

void BossSkill_Fireball::Begin() {
	m_shotCount = 0;
	m_timer = 0.0f;
	m_finished = false;
	m_isCharging = true;

	//最初の1フレームで前回の大きい球が見えないように、大きさを0にしておく
	m_chargeModel.SetScale(0.0f, 0.0f, 0.0f);
	m_chargeModel.Update();
}

void BossSkill_Fireball::Update() {
	if (m_finished) {
		return;
	}

	Player* player = m_owner->GetPlayer();
	if (player == nullptr || m_fireballManager == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	float waitTime = SHOT_INTERVAL;
	if (m_shotCount == 0) {
		waitTime = CHARGE_TIME;
	}

	Vector3 toPlayer = player->GetPosition() - m_owner->GetPosition();
	toPlayer.y = 0.0f;
	toPlayer.Normalize();

	Vector3 firePos = m_owner->GetPosition();
	firePos.y += FIRE_HEIGHT;
	firePos += toPlayer * 250.0f;

	if (m_timer < waitTime) {
		float rate = m_timer / waitTime;
		float scale = rate * 3.0f;
		m_chargeModel.SetPosition(firePos);
		m_chargeModel.SetScale(scale, scale, scale);
		m_chargeModel.Update();
		return;
	}

	Vector3 target = player->GetPosition();
	target.y += 80.0f;
	Vector3 dir = target - firePos;
	dir.Normalize();
	m_fireballManager->Fire(firePos, dir);

	m_shotCount++;
	m_timer = 0.0f;

	if (m_shotCount >= FIRE_COUNT) {
		m_finished = true;
		m_isCharging = false;
	}
}

void BossSkill_Fireball::Render(RenderContext& rc) {
	if (m_isCharging) {
		m_chargeModel.Draw(rc);
	}
}