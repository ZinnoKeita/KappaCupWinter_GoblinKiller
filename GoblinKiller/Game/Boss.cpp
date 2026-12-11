#include "stdafx.h"
#include "Boss.h"
#include "Player.h"
#include "BossSkill_Thunder.h"
#include "BossSkill_Summon.h"
#include "BossSkill_Fireball.h"
#include "BossSkill_Tornado.h"

namespace {
	const float IDLE_TIME = 2.0f;

	//ボスの大きさ（1で高さ約388。当たり判定もこれに合わせて大きくなる）
	const float BOSS_SCALE = 2.0f;

	//コアを体の前にどれだけ出すか（スケール1のときの長さ。鎧と同じ深さで埋もれて見えないため）
	const float CORE_FORWARD_OFFSET = 8.0f;
}

void Boss::InitStatus() {
	m_maxHp = 3000;
	//m_modelScale = (Vector3(4, 4, 4));
	//m_boxHalfSize = Vector3(200, 200, 200);
	//m_boxCenterHeight = 200.0f;

	//本モデル（スケール1で高さ約388）
	m_modelPath = "Assets/modelData/boss/goblin_warlord.tkm";
	m_modelScale = Vector3(BOSS_SCALE, BOSS_SCALE, BOSS_SCALE);
	//当たり判定はスケール1のときの大きさ×BOSS_SCALE
	m_boxHalfSize = Vector3(120.0f, 194.0f, 120.0f) * BOSS_SCALE;
	m_boxCenterHeight = 194.0f * BOSS_SCALE;

	m_colliderRadius = 110.0f * BOSS_SCALE;
	m_colliderHeight = 168.0f * BOSS_SCALE;
}

void Boss::UpdateAI() {
	if (m_player == nullptr || IsDefeated()) {
		return;
	}

	if (m_player->IsDown()) {
		if (m_currentSkill != nullptr) {
			m_currentSkill->Cancel();
			m_currentSkill = nullptr;
		}
		return;
	}


	UpdateSkill();

	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	if (toPlayer.Length() < 0.001f) {
		return;
	}
	toPlayer.Normalize();

	m_rotation.SetRotationY(atan2f(toPlayer.x, toPlayer.z));
}

void Boss::UpdateSkill() {
	float dt = g_gameTime->GetFrameDeltaTime();

	//全部の技のCDを進める（技を使っている最中も進めるので最初に書く）
	for (auto& skill : m_skills) {
		skill->UpdateCooldown(dt);
	}

	if (m_currentSkill != nullptr) {
		m_currentSkill->Update();
		if (m_currentSkill->IsFinished()) {
			m_currentSkill = nullptr;
			m_idelTimer = 0.0f;
		}
		return;
	}

	m_idelTimer += dt;
	if (m_idelTimer < IDLE_TIME) {
		return;
	}

	//CDが明けている技だけ集める
	std::vector<BossSkill*> readySkills;
	for (auto& skill : m_skills) {
		if (skill->IsReady()) {
			readySkills.push_back(skill.get());
		}
	}
	if (readySkills.empty()) {
		return;//使える技がなければ待つ
	}

	int index = rand() % static_cast<int>(readySkills.size());
	m_currentSkill = readySkills[index];
	m_currentSkill->Begin();
	m_currentSkill->StartCooldown();
}

bool Boss::Start() {
	Enemy::Start();
	InitHpUI();

	//胸のコア（体とは別のモデル。位置はモデルの中で合わせてあるので、ボスと同じ位置・回転にするだけ）
	m_coreModel.Init("Assets/modelData/boss/goblin_core.tkm");
	m_coreModel.SetScale(m_modelScale);
	m_coreModel.Update();

	m_skills.push_back(std::make_unique<BossSkill_Thunder>());
	m_skills.push_back(std::make_unique<BossSkill_Summon>());
	m_skills.push_back(std::make_unique<BossSkill_Fireball>());
	m_skills.push_back(std::make_unique<BossSkill_Tornado>());

	for (auto& skill : m_skills) {
		skill->Init(this);
	}
	

	return true;
}

void Boss::InitHpUI() {
	const float BAR_W = 1200.0f;
	const float BAR_H = 36.0f;
	const float LEFT_X = -600.0f;//幅の半分だけ左にして、画面の中央にそろえる
	const float BAR_Y = 450.0f;  //バーの中心の高さ（画面の上端は540）
	const float NAME_SCALE = 1.3f;
	const float NAME_OFFSET_Y = 70.0f;//名前をバーの中心からどれだけ上に置くか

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
	m_fontName.SetPosition(LEFT_X, BAR_Y + NAME_OFFSET_Y, 0.0f);
	m_fontName.SetScale(NAME_SCALE);
	m_fontName.SetPivot(0.0f, 0.5f);

	/*m_fontState.SetText(L"BOSS DEFEATED");
	m_fontState.SetPosition(0.0f, 100.0f, 0.0f);
	m_fontState.SetColor(1.0f, 0.9f, 0.2f, 1.0f);*/
}

void Boss::OnDamaged(int finalDamage, float partRate) {
	float rate = static_cast<float>(m_hp) / static_cast<float>(m_maxHp);
	m_hpBar.SetScale(Vector3(rate, 1, 1));
	m_hpBar.Update();
	
}

void Boss::OnDefeated() {
	m_isDefeatedShown = true;
	if (m_currentSkill != nullptr) {
		m_currentSkill->Cancel();
		m_currentSkill = nullptr;
	}
}

void Boss::OnSpawn() {
	m_isDefeatedShown = false;
	m_hpBar.SetScale(Vector3(1.0f, 1.0f, 1.0f));
	m_hpBar.Update();
}

void Boss::Update() {
	Enemy::Update();

	//コアを体に付いていかせる
	//コアはモデルの前側（ボスのローカルの+Z）にあるので、ボスの向きに合わせて少し前に出す
	Vector3 forward = Vector3::AxisZ;
	m_rotation.Apply(forward);
	Vector3 corePos = m_position + forward * (CORE_FORWARD_OFFSET * BOSS_SCALE);
	m_coreModel.SetPosition(corePos);
	m_coreModel.SetRotation(m_rotation);
	m_coreModel.Update();
}

void Boss::Render(RenderContext& rc) {
	if (!m_isDefeatedShown) {
		Enemy::Render(rc);
		m_coreModel.Draw(rc);
		if (m_currentSkill != nullptr) {
			m_currentSkill->Render(rc);
		}
	}
	m_hpBarBack.Draw(rc);
	m_hpBar.Draw(rc);
	m_fontName.Draw(rc);
	/*if (m_isDefeatedShown) {
		m_fontState.Draw(rc);
	}*/
}