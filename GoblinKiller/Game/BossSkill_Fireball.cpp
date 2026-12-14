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
	const float FIREBALL_RANGE = 2500.0f;//射程

	//溜めのエフェクト（fireball_coreはスケール1で半径約130）
	const float CHARGE_MAX_SCALE = 0.8f;                 //溜め終わったときの大きさ
	const Vector3 CORE_COLOR = { 4.0f, 2.0f, 0.6f };     //芯の色（明るいオレンジ）
	const Vector3 SHELL_COLOR = { 3.0f, 0.8f, 0.15f };   //外側の炎の色（赤っぽいオレンジ）
	const float SHELL_ALPHA = 0.8f;
	const float FLAME_SCROLL_SPEED = 1.5f;               //炎の模様を流す速さ
	const float SHELL_SPIN_SPEED = 3.0f;                 //外側の炎を回す速さ

	const Vector3 STAFF_CHARGE_COLOR = { 2.5f, 1.0f, 0.2f };//杖に集まる光の色（オレンジ）
}

void BossSkill_Fireball::OnInit() {
	m_cooldown = FIREBALL_COOLDOWN;
	m_maxRange = FIREBALL_RANGE;
	m_fireballManager = FindGO<FireballManager>("fireballManager");
	m_chargeCore.Init("Assets/effect/BossSkill/Fireball/fireball_core.tkm");
	m_chargeCore.SetColor(CORE_COLOR, 1.0f);
	m_chargeShell.Init("Assets/effect/BossSkill/Fireball/fireball_shell.tkm");
	m_chargeShell.SetColor(SHELL_COLOR, SHELL_ALPHA);
}

void BossSkill_Fireball::Begin() {
	m_shotCount = 0;
	m_timer = 0.0f;
	m_finished = false;
	m_isCharging = true;
	m_isSwung = false;

	//最初の1フレームで前回の大きい球が見えないように、大きさを0にしておく
	m_chargeCore.SetScale(0.0f);
	m_chargeCore.Update();
	m_chargeShell.SetScale(0.0f);
	m_chargeShell.Update();

	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, CHARGE_TIME);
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

	//2発目からは、振り下ろしを少し見せた後、杖を振り上げ直して溜める
	if (m_shotCount > 0 && !m_isSwung && m_timer >= Boss::SWING_FOLLOW_TIME) {
		m_owner->PlayBossAnim(Boss::enBossAnim_ChargeLoop);
	}
	//撃つ少し前に杖を振り下ろし始めて、振り下ろしきったところで撃つ
	if (!m_isSwung && m_timer >= waitTime - Boss::CAST_SWING_TIME) {
		m_owner->RestartBossAnim(Boss::enBossAnim_Cast);
		m_isSwung = true;
	}

	//杖の先に出す（杖を振ると、火の玉も一緒に動く）
	Vector3 firePos = m_owner->GetStaffTipPosition();

	if (m_timer < waitTime) {
		float rate = m_timer / waitTime;
		float scale = rate * CHARGE_MAX_SCALE;
		float effectTime = m_timer;//模様を動かすための時間

		m_chargeCore.SetPosition(firePos);
		m_chargeCore.SetScale(scale);
		m_chargeCore.SetUVOffset(0.0f, effectTime * FLAME_SCROLL_SPEED);
		m_chargeCore.Update();

		//外側の炎はくるくる回す
		Quaternion rot;
		rot.SetRotationY(effectTime * SHELL_SPIN_SPEED);
		m_chargeShell.SetPosition(firePos);
		m_chargeShell.SetRotation(rot);
		m_chargeShell.SetScale(scale);
		m_chargeShell.SetUVOffset(effectTime * FLAME_SCROLL_SPEED, 0.0f);
		m_chargeShell.Update();
		return;
	}

	Vector3 target = player->GetPosition();
	target.y += 80.0f;
	Vector3 dir = target - firePos;
	dir.Normalize();
	m_fireballManager->Fire(firePos, dir);
	//撃った瞬間に溜めの音を止める（次の1発は、杖を振り上げ直したときにまた鳴る）
	m_owner->StopChargeSE();

	m_shotCount++;
	m_timer = 0.0f;
	m_isSwung = false;

	if (m_shotCount >= FIRE_COUNT) {
		m_finished = true;
		m_isCharging = false;
		m_owner->StopStaffCharge();
		return;
	}
	//次の1発のために、また光を集め直す
	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, SHOT_INTERVAL);
}

void BossSkill_Fireball::Render(RenderContext& rc) {
	if (m_isCharging) {
		m_chargeCore.Draw(rc);
		m_chargeShell.Draw(rc);
	}
}