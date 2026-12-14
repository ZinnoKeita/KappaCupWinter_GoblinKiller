#include "stdafx.h"
#include "BossSkill_Thunder.h"
#include "Boss.h"
#include "Player.h"

namespace {
	const float FOLLOWING_TIME = 1.2f;     //1発目：プレイヤーを追いかける時間
	const float NEXT_FOLLOWING_TIME = 1.0f;//2発目以降：プレイヤーを追いかける時間
	const float STOP_TIME = 0.7f;//位置が止まってから雷が落ちるまでの時間（長いと歩くだけで避けられる）
	const float RADIUS = 250.0f;//当たり判定の半径
	const int THUNDER_DAMAGE = 25;

	const float PILLAR_WIDTH_FOLLOW = 0.2f;  //追いかけ中の柱の太さ
	const float PILLAR_WIDTH_LOCK = 0.6f;    //止まった後の柱の太さ
	const float PILLAR_HEIGHT = 30.0f;       //柱の高さ（縦のスケール）

	const float RED_WARNING_TIME = 0.6f;   //落ちる何秒前に赤のマークにするか
	const float YELLOW_BLINK_INTERVAL = 0.25f;//黄色の点滅
	const float RED_BLINK_INTERVAL = 0.08f;   //赤の点滅
	const float WARNING_ICON_SIZE = 128.0f;//警告マークの大きさ
	const float WARNING_ICON_Y = 180.0f;   //警告マークの高さ

	const int THUNDER_COUNT = 3;

	//エフェクト
	const char* CRACKLE_PATHS[] = {
		"Assets/effect/BossSkill/LightningWarning/ground_crackle_1.tkm",
		"Assets/effect/BossSkill/LightningWarning/ground_crackle_2.tkm",
		"Assets/effect/BossSkill/LightningWarning/ground_crackle_3.tkm",
		"Assets/effect/BossSkill/LightningWarning/ground_crackle_4.tkm",
	};
	const char* BOLT_PATHS[] = {
		"Assets/effect/BossSkill/Lightning/lightning_bolt_1.tkm",
		"Assets/effect/BossSkill/Lightning/lightning_bolt_2.tkm",
		"Assets/effect/BossSkill/Lightning/lightning_bolt_3.tkm",
	};
	const float CRACKLE_SCALE = 1.0f;       //バチバチの大きさ（スケール1で半径約250＝当たり判定と同じ）
	const Vector3 CRACKLE_COLOR_YELLOW = { 2.0f, 1.6f, 0.3f };//追いかけ中の色（1より大きいと光る）
	const Vector3 CRACKLE_COLOR_RED = { 3.0f, 0.4f, 0.2f };   //落ちる直前の色
	const float CRACKLE_ALPHA_DIM = 0.35f;  //点滅で暗いときの濃さ
	const float CRACKLE_SPIN_SPEED = 2.0f;  //バチバチの模様を流す速さ

	const float BOLT_SHOW_TIME = 0.35f;     //雷を表示する時間
	const float BOLT_SCALE_XZ = 1.0f;       //雷の太さ
	const float BOLT_SCALE_Y = 2.2f;        //雷の高さ（スケール1で約1430。2.2で天井くらいまで）
	const Vector3 BOLT_COLOR = { 4.0f, 3.6f, 1.5f };//雷の色（強く光らせる）

	const Vector3 STAFF_CHARGE_COLOR = { 2.2f, 2.0f, 0.4f };//杖に集まる光の色（黄色）
}

void BossSkill_Thunder::OnInit() {
	m_pillar.Init("Assets/modelData/entyuu.tkm");
	m_pillar.SetShadowCasterFlag(false);
	m_pillar.SetScale(PILLAR_WIDTH_FOLLOW, PILLAR_HEIGHT, PILLAR_WIDTH_FOLLOW);
	m_pillar.Update();

	for (int i = 0;i < CRACKLE_NUM;i++) {
		m_crackles[i].Init(CRACKLE_PATHS[i]);
		m_crackles[i].SetScale(CRACKLE_SCALE);
	}
	for (int i = 0;i < BOLT_NUM;i++) {
		m_bolts[i].Init(BOLT_PATHS[i]);
		m_bolts[i].SetScale(BOLT_SCALE_XZ, BOLT_SCALE_Y, BOLT_SCALE_XZ);
	}

	//警告マーク
	m_warningYellow.Init("Assets/sprite/warning_yellow.dds", WARNING_ICON_SIZE, WARNING_ICON_SIZE);
	m_warningYellow.SetPosition(Vector3(0.0f, WARNING_ICON_Y, 0.0f));
	m_warningYellow.Update();

	m_warningRed.Init("Assets/sprite/warning_red.dds", WARNING_ICON_SIZE, WARNING_ICON_SIZE);
	m_warningRed.SetPosition(Vector3(0.0f, WARNING_ICON_Y, 0.0f));
	m_warningRed.Update();
}

void BossSkill_Thunder::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;
	m_isLocked = false;
	m_strikeCount = 0;
	m_isRedWarning = false;
	m_isWarningVisible = true;
	m_isSwung = false;
	m_crackleNo = rand() % CRACKLE_NUM;
	m_targetPos = m_owner->GetPlayer()->GetPosition();

	m_pillar.SetPosition(m_targetPos);
	m_pillar.SetScale(PILLAR_WIDTH_FOLLOW, PILLAR_HEIGHT, PILLAR_WIDTH_FOLLOW);
	m_pillar.Update();
	UpdateCrackle();

	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, FOLLOWING_TIME + STOP_TIME);
	m_warningSE.Play(enSE_LightningWarningLoop, SoundManager::CalcDistanceRate(m_targetPos));
}

void BossSkill_Thunder::Update() {
	if (m_finished) {
		return;
	}
	Player* player = m_owner->GetPlayer();

	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	//1発目と2発目以降で、追いかける時間（黄色の時間）を変える
	float followTime = NEXT_FOLLOWING_TIME;
	if (m_strikeCount == 0) {
		followTime = FOLLOWING_TIME;
	}

	//2発目からは、振り下ろしを少し見せた後、杖を振り上げ直して溜める
	if (m_strikeCount > 0 && !m_isSwung && m_timer >= Boss::SWING_FOLLOW_TIME) {
		m_owner->PlayBossAnim(Boss::enBossAnim_ChargeLoop);
	}
	//落ちる少し前に杖を振り下ろし始めて、振り下ろしきったところで雷を落とす
	if (!m_isSwung && m_timer >= followTime + STOP_TIME - Boss::CAST_SWING_TIME) {
		m_owner->RestartBossAnim(Boss::enBossAnim_Cast);
		m_isSwung = true;
	}

	if (m_timer <= followTime) {
		m_targetPos = player->GetPosition();
	}
	else if (m_timer >= followTime + STOP_TIME) {
		Vector3 diff = player->GetPosition() - m_targetPos;
		diff.y = 0.0f;
		if (diff.Length() < RADIUS) {
			player->TakeDamage(m_owner->CalcSkillDamage(THUNDER_DAMAGE));
		}

		StartStrikeEffect();
		//落ちた瞬間に溜めの音を止める（次の1発は、杖を振り上げ直したときにまた鳴る）
		m_owner->StopChargeSE();
		m_strikeCount++;

		if (m_strikeCount >= THUNDER_COUNT) {
			m_finished = true;
			m_isCasting = false;
			m_owner->StopStaffCharge();
			m_warningSE.Stop();
			return;
		}

		//次の1発のために、また光を集め直す
		m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, NEXT_FOLLOWING_TIME + STOP_TIME);
		m_timer = 0.0f;
		m_isSwung = false;
		m_isLocked = false;
		m_isRedWarning = false;
		m_crackleNo = rand() % CRACKLE_NUM;//次の1発は別の形のバチバチにする
		return;
	}
	else if (!m_isLocked) {
		m_isLocked = true;
	}

	//落ちる少し前になったら赤のマークにする
	if (m_timer >= followTime + STOP_TIME - RED_WARNING_TIME) {
		m_isRedWarning = true;
	}

	float blinkInterval = YELLOW_BLINK_INTERVAL;
	if (m_isRedWarning) {
		blinkInterval = RED_BLINK_INTERVAL;
	}
	m_isWarningVisible = (fmodf(m_timer, blinkInterval * 2.0f) < blinkInterval);

	float width = PILLAR_WIDTH_FOLLOW;
	if (m_isLocked) {
		width = PILLAR_WIDTH_LOCK;
	}
	m_pillar.SetPosition(m_targetPos);
	m_pillar.SetScale(width, PILLAR_HEIGHT, width);
	m_pillar.Update();

	m_warningSE.SetVolume(SoundManager::CalcDistanceRate(m_targetPos));
}

void BossSkill_Thunder::StartStrikeEffect() {
	m_boltNo = rand() % BOLT_NUM;
	m_boltPos = m_targetPos;
	m_boltTimer = BOLT_SHOW_TIME;

	//向きをランダムにして、毎回ちがう形に見せる
	Quaternion rot;
	rot.SetRotationY(Math::PI2 * (rand() % 360) / 360.0f);
	m_bolts[m_boltNo].SetPosition(m_boltPos);
	m_bolts[m_boltNo].SetRotation(rot);

	SoundManager::PlaySEAt(enSE_LightningStrike, m_boltPos);
}

void BossSkill_Thunder::UpdateCrackle() {
	Vector3 color = CRACKLE_COLOR_YELLOW;
	if (m_isRedWarning) {
		color = CRACKLE_COLOR_RED;
	}
	float alpha = 1.0f;
	if (!m_isWarningVisible) {
		alpha = CRACKLE_ALPHA_DIM;//点滅：消さずに少し暗くする
	}
	EffectModel& crackle = m_crackles[m_crackleNo];
	crackle.SetPosition(m_targetPos);
	crackle.SetColor(color, alpha);
	crackle.SetUVOffset(0.0f, m_effectTime * CRACKLE_SPIN_SPEED);
	crackle.Update();
}

void BossSkill_Thunder::UpdateEffect() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_effectTime += dt;

	if (m_isCasting) {
		UpdateCrackle();
	}

	//雷：落ちた瞬間が一番明るく、だんだん消える
	if (m_boltTimer > 0.0f) {
		m_boltTimer -= dt;
		float rate = m_boltTimer / BOLT_SHOW_TIME;
		if (rate < 0.0f) {
			rate = 0.0f;
		}
		m_bolts[m_boltNo].SetColor(BOLT_COLOR, rate);
		m_bolts[m_boltNo].SetUVOffset(0.0f, m_effectTime * 3.0f);
		m_bolts[m_boltNo].Update();
	}
}

void BossSkill_Thunder::Cancel() {
	m_finished = true;
	m_isCasting = false;
	m_warningSE.Stop();
}

void BossSkill_Thunder::Render(RenderContext& rc) {
	if (m_isCasting) {
		m_pillar.Draw(rc);
		m_crackles[m_crackleNo].Draw(rc);
		if (m_isWarningVisible) {
			if (m_isRedWarning) {
				m_warningRed.Draw(rc);
			}
			else {
				m_warningYellow.Draw(rc);
			}
		}
	}
	if (m_boltTimer > 0.0f) {
		m_bolts[m_boltNo].Draw(rc);
	}
}
