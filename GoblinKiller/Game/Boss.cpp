#include "stdafx.h"
#include "Boss.h"
#include "Player.h"
#include "BossSkill_Thunder.h"

void Boss::InitStatus() {
	m_maxHp = 3000;
	m_modelScale = (Vector3(4, 4, 4));
	m_boxHalfSize = Vector3(200, 200, 200);
	m_boxCenterHeight = 200.0f;
}

void Boss::UpdateAI() {
	if (m_player == nullptr || IsDefeated()) {
		return;
	}
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	if (toPlayer.Length() < 0.001f) {
		return;
	}
	toPlayer.Normalize();

	m_rotation.SetRotationY(atan2f(toPlayer.x, toPlayer.z));
}

bool Boss::Start() {
	Enemy::Start();
	InitHpUI();

	m_skills.push_back(std::make_unique<BossSkill_Thunder>());
	

	return true;
}

void Boss::InitHpUI() {
	const float BAR_W = 800.0f;
	const float BAR_H = 24.0f;
	const float LEFT_X = -400.0f;
	const float BAR_Y = 300.0f;

	m_hpBarBack.Init("Assets/sprite/hpbar.dds", BAR_W, BAR_H);
	m_hpBarBack.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarBack.SetPosition(Vector3(LEFT_X, BAR_Y, 0.0f));
	m_hpBarBack.SetMulColor(Vector4(0.2f, 0.2f, 0.2f, 1.0f));
	m_hpBarBack.Update();

	m_hpBar.Init("Assets/sprite/hpbar.dds", BAR_W, BAR_H);
	m_hpBar.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBar.SetPosition(Vector3(LEFT_X, BAR_Y, 0.0f));
	m_hpBar.SetMulColor(Vector4(1.0f, 0.1f, 0.1f, 1.0f));
	m_hpBar.Update();

	m_fontName.SetText(L"GOBLIN KING");
	m_fontName.SetPosition(LEFT_X, BAR_Y + 30.0f, 0.0f);
	m_fontName.SetPivot(0.0f, 0.5f);

	m_fontState.SetText(L"BOSS DEFEATED");
	m_fontState.SetPosition(0.0f, 100.0f, 0.0f);
	m_fontState.SetColor(1.0f, 0.9f, 0.2f, 1.0f);
}

void Boss::OnDamaged(int finalDamage, float partRate) {
	float rate = static_cast<float>(m_hp) / static_cast<float>(m_maxHp);
	m_hpBar.SetScale(Vector3(rate, 1, 1));
	m_hpBar.Update();
	
}

void Boss::OnDefeated() {
	m_isDefeatedShown = true;
}

void Boss::OnSpawn() {
	m_isDefeatedShown = false;
	m_hpBar.SetScale(Vector3(1.0f, 1.0f, 1.0f));
	m_hpBar.Update();
}

void Boss::Render(RenderContext& rc) {
	if (!m_isDefeatedShown) {
		Enemy::Render(rc);
	}
	m_hpBarBack.Draw(rc);
	m_hpBar.Draw(rc);
	m_fontName.Draw(rc);
	if (m_isDefeatedShown) {
		m_fontState.Draw(rc);
	}
}