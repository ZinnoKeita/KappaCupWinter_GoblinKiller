#include "stdafx.h"
#include "BossSkill_Thunder.h"
#include "Boss.h"
#include "Player.h"

namespace {
	const float FOLLOWING_TIME = 0.8f;
	const float STOP_TIME = 0.7f;//位置が止まってから雷が落ちるまでの時間
	const float RADIUS = 250.0f;//当たり判定の半径
	const int THUNDER_DAMAGE = 25;
	const float MARKER_BASE_RADIUS = 100.0f;//target.tkmのスケール1のときの半径（要確認）
	
	const float PILLAR_WIDTH_FOLLOW = 0.2f;  //追いかけ中の柱の太さ
	const float PILLAR_WIDTH_LOCK = 0.6f;    //止まった後の柱の太さ
	const float PILLAR_HEIGHT = 30.0f;       //柱の高さ（縦のスケール）
	const float WARNING_ALPHA_BASE = 0.1f;   //画面の色のふだんの濃さ
	const float WARNING_ALPHA_LOCK = 0.4f;   //止まった瞬間の濃さ
	const float WARNING_FADE_SPEED = 0.5f;   //元の濃さに戻る速さ


}

void BossSkill_Thunder::Update() {
	if (m_finished) {
		return;
	}
	Player* player = m_owner->GetPlayer();

	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;
	if (m_timer <= FOLLOWING_TIME) {
		m_targetPos = player->GetPosition();
		
	}
	else if (m_timer >= FOLLOWING_TIME + STOP_TIME) {
		Vector3 diff = player->GetPosition() - m_targetPos;
		diff.y = 0.0f;
		if (diff.Length() < RADIUS) {
			player->TakeDamage(THUNDER_DAMAGE);
		}
		m_finished = true;
		m_isCasting = false;
		return;
	}
	else if (!m_isLocked) {
		m_isLocked = true;
		m_warningAlpha = WARNING_ALPHA_LOCK;
	}

	/*Vector3 toPlayer = m_targetPos;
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
	}*/
	


	m_marker.SetPosition(m_targetPos);
	m_marker.Update();

	float width = PILLAR_WIDTH_FOLLOW;
	if (m_isLocked) {
		width = PILLAR_WIDTH_LOCK;
	}
	m_pillar.SetPosition(m_targetPos);
	m_pillar.SetScale(width, PILLAR_HEIGHT, width);
	m_pillar.Update();

	if (m_warningAlpha > WARNING_ALPHA_BASE) {
		m_warningAlpha -= dt * WARNING_FADE_SPEED;
		if (m_warningAlpha < WARNING_ALPHA_BASE) {
			m_warningAlpha = WARNING_ALPHA_BASE;
		}
	}
	
	m_warningSprite.SetMulColor(Vector4(1.0f, 1.0f, 0.2f, m_warningAlpha));
	m_warningSprite.Update();
	
}

void BossSkill_Thunder::OnInit() {
	//当たり判定の半径に見た目の大きさを合わせる
	float s = RADIUS / MARKER_BASE_RADIUS;
	m_marker.Init("Assets/modelData/target.tkm");
	m_marker.SetShadowCasterFlag(false);
	m_marker.SetScale(s, 0.05f, s);
	m_marker.Update();

	m_pillar.Init("Assets/modelData/entyuu.tkm");
	m_pillar.SetShadowCasterFlag(false);
	m_pillar.SetScale(PILLAR_WIDTH_FOLLOW, PILLAR_HEIGHT, PILLAR_WIDTH_FOLLOW);
	m_pillar.Update();

	m_warningSprite.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_warningSprite.SetMulColor(Vector4(1.0f, 1.0f, 0.2f, 0.0f));
	m_warningSprite.Update();
}

void BossSkill_Thunder::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;
	m_isLocked = false;
	m_warningAlpha = WARNING_ALPHA_BASE;
	m_targetPos = m_owner->GetPlayer()->GetPosition();

	m_marker.SetPosition(m_targetPos);
	m_marker.Update();
	m_pillar.SetPosition(m_targetPos);
	m_pillar.SetScale(PILLAR_WIDTH_FOLLOW, PILLAR_HEIGHT, PILLAR_WIDTH_FOLLOW);
	m_pillar.Update();
}

void BossSkill_Thunder::Cancel() {
	m_finished = true;
	m_isCasting = false;
}

void BossSkill_Thunder::Render(RenderContext& rc) {
	if (m_isCasting) {
		m_marker.Draw(rc);
		m_pillar.Draw(rc);
		m_warningSprite.Draw(rc);
	}
}