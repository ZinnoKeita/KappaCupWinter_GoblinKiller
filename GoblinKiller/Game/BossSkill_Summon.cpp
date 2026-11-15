#include "stdafx.h"
#include "BossSkill_Summon.h"
#include "Boss.h"
#include "EnemyManager.h"

namespace {
	const float SUMMON_COOLDOWN = 30.0f;//CDの長さ
	const float CAST_TIME = 1.5f;//詠唱時間
	const float SUMMON_RADIUS = 400.0f;//ボスからの距離
}

void BossSkill_Summon::OnInit() {
	m_cooldown = SUMMON_COOLDOWN;
	m_enemyManager = FindGO<EnemyManager>("enemyManager");

	for (int i = 0;i < SUMMON_NUM;i++) {
		m_markers[i].Init("Assets/modelData/target.tkm");
		m_markers[i].SetShadowCasterFlag(false);
		m_markers[i].SetScale(1.0f, 0.05f, 1.0f);
		m_markers[i].Update();
	}
}

void BossSkill_Summon::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;

	//ボスの周りの円の上に、均等な角度で5か所決める
	Vector3 center = m_owner->GetPosition();
	for (int i = 0;i < SUMMON_NUM;i++) {
		float angle = Math::PI2 / SUMMON_NUM * i;
		m_summonPos[i] = center;
		m_summonPos[i].x += sinf(angle) * SUMMON_RADIUS;
		m_summonPos[i].z += cosf(angle) * SUMMON_RADIUS;

		m_markers[i].SetPosition(m_summonPos[i]);
		m_markers[i].Update();
	}
}

void BossSkill_Summon::Update() {
	if (m_finished) {
		return;
	}
	m_timer += g_gameTime->GetFrameDeltaTime();
	if (m_timer < CAST_TIME) {
		return;//詠唱中
	}

	//詠唱が終わったら、1体ずつ種類をランダムに決めて出す
	if (m_enemyManager != nullptr) {
		for (int i = 0;i < SUMMON_NUM;i++) {
			EnemyManager::EnEnemyType type =
				static_cast<EnemyManager::EnEnemyType>(rand() % EnemyManager::en_EnemyNum);
			m_enemyManager->SpawnWithFallback(type, m_summonPos[i]);
		}
	}
	m_finished = true;
	m_isCasting = false;
}

void BossSkill_Summon::Cancel() {
	m_finished = true;
	m_isCasting = false;
}

void BossSkill_Summon::Render(RenderContext& rc) {
	if (!m_isCasting) {
		return;
	}
	for (int i = 0;i < SUMMON_NUM;i++) {
		m_markers[i].Draw(rc);
	}
}

bool BossSkill_Summon::IsCooldownPaused() const {
	if (m_enemyManager == nullptr) {
		return false;
	}
	return m_enemyManager->IsAllPoolFull();//全部出ているときはCDを止める
}
