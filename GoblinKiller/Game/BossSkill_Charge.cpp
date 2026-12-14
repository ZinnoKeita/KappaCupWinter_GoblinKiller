#include "stdafx.h"
#include "BossSkill_Charge.h"
#include "Boss.h"
#include "Player.h"

namespace {
	const float CHARGE_COOLDOWN = 10.0f;
	const float CHARGE_MIN_RANGE = 900.0f;      //これより近いときは突進しない
	const float CHARGE_PREFER_DISTANCE = 1600.0f;//これより遠いときは優先して突進する

	const float WINDUP_TIME = 1.0f;     //波を呼び出す時間（この間はプレイヤーの方を向く）
	const float WAVE_HEIGHT = 350.0f;   //波に乗って浮く高さ（倒れた柱・岩より高く）
	const float RISE_SPEED = 1400.0f;   //浮き上がる速さ
	const float RISE_MAX_TIME = 0.6f;   //浮き上がりきれなくても、この時間で走り出す
	const float CHARGE_SPEED = 1800.0f; //突進の速さ
	const float CHARGE_OVERSHOOT = 600.0f;     //プレイヤーの位置からさらにどれだけ進むか
	const float CHARGE_MAX_DISTANCE = 4000.0f; //一番長く進む距離
	const float CHARGE_MAX_TIME = 3.0f;        //突進の一番長い時間（念のため）
	const float FALL_SPEED = 1200.0f;   //着地するときに落ちる速さ
	const float LAND_MAX_TIME = 1.5f;   //着地できなくても、この時間で終わる（念のため）

	const int CHARGE_DAMAGE = 30;
	const float HIT_EXTRA_RADIUS = 80.0f;//ボスの半径に足す当たり判定の広さ

	const Vector3 STAFF_CHARGE_COLOR = { 0.4f, 1.2f, 2.5f };//杖に集まる光の色（水の青）

	//波の見た目（wave_bodyはスケール1で幅640・高さ565。前が+Z、通った跡は後ろに1850まで）
	const float WAVE_SCALE = 1.0f;
	const float WAVE_FADE_TIME = 0.5f;               //着地のときに波が消える時間
	const Vector3 WAVE_BODY_COLOR = { 0.3f, 0.8f, 1.6f };//波の本体の色
	const float WAVE_BODY_ALPHA = 0.9f;
	const Vector3 WAVE_BACK_COLOR = { 1.2f, 1.5f, 1.8f };//後ろの泡の色
	const float WAVE_BACK_ALPHA = 0.8f;
	const Vector3 WAVE_WAKE_COLOR = { 0.6f, 1.0f, 1.5f };//通った跡の色
	const float WAVE_WAKE_ALPHA = 0.7f;
	const float WAVE_FLOW_SPEED = 1.5f;              //水の模様を流す速さ

	//水しぶき
	const float DROPLET_INTERVAL = 0.03f;   //何秒ごとに1粒出すか
	const float DROPLET_LIFE = 0.6f;
	const float DROPLET_SCALE = 0.6f;
	const float DROPLET_GRAVITY = 1500.0f;
	const Vector3 DROPLET_COLOR = { 0.8f, 1.3f, 2.0f };
	//霧
	const float MIST_INTERVAL = 0.1f;
	const float MIST_LIFE = 0.8f;
	const float MIST_START_SCALE = 1.5f;
	const float MIST_END_SCALE = 4.0f;
	const Vector3 MIST_COLOR = { 0.6f, 0.9f, 1.3f };
	const float MIST_ALPHA = 0.5f;
	const float SPRAY_FRONT_OFFSET = 300.0f;//波のどれだけ前から出すか
	const float SPRAY_SIDE_RANGE = 300.0f;  //横にどれだけ散らばるか

	//予兆（water_laneはスケール1で幅640・長さ3400、前が+Z。床の板はスケール1で一辺100）
	const float OMEN_LANE_LENGTH = 3400.0f;
	const float OMEN_FLOOR_OFFSET_Y = 3.0f;  //床にめり込んでちらつかないよう、少し浮かせる
	const float OMEN_APPEAR_TIME = 0.3f;     //水の帯がふわっと出てくる時間
	const float OMEN_FADE_TIME = 0.3f;       //走り出した後、水の帯が消える時間
	const Vector3 OMEN_LANE_COLOR = { 0.3f, 0.9f, 1.8f };
	const float OMEN_LANE_ALPHA = 0.8f;
	const float OMEN_FLOW_SPEED = 1.5f;      //水の模様が前に流れる速さ
	const Vector3 OMEN_RIPPLE_COLOR = { 0.6f, 1.2f, 2.0f };
	const float OMEN_RIPPLE_SPEED = 1.2f;    //波紋が広がる速さ（1秒に何回）
	const float OMEN_RIPPLE_MAX_SCALE = 6.0f;//波紋の一番大きいとき（直径600）
	const Vector3 OMEN_MOTE_COLOR = { 0.8f, 1.5f, 2.2f };
	const float OMEN_MOTE_SCALE = 0.2f;
	const float OMEN_MOTE_SPEED = 0.7f;      //光の粒が帯の上を流れる速さ（1秒に何回）
	const float OMEN_MOTE_SIDE = 220.0f;     //光の粒が帯の真ん中からどれだけ横にずれるか
}

void BossSkill_Charge::OnInit() {
	m_cooldown = CHARGE_COOLDOWN;
	m_minRange = CHARGE_MIN_RANGE;

	m_waveBody.Init("Assets/effect/BossSkill/WaveRush/wave_body.tkm");
	m_waveBack.Init("Assets/effect/BossSkill/WaveRush/wave_back.tkm");
	m_waveWake.Init("Assets/effect/BossSkill/WaveRush/wave_wake.tkm");
	for (auto& droplet : m_droplets) {
		droplet.Init("Assets/effect/BossSkill/WaveRush/droplet.tkm");
	}
	for (auto& mist : m_mists) {
		mist.Init("Assets/effect/BossSkill/WaveRush/mist.tkm");
	}
	m_omenLane.Init("Assets/effect/BossSkill/WaveRushWarning/water_lane.tkm");
	for (auto& ripple : m_omenRipples) {
		ripple.Init("Assets/effect/BossSkill/WaveRushWarning/ripple.tkm");
	}
	for (auto& mote : m_omenMotes) {
		mote.Init("Assets/effect/BossSkill/WaveRushWarning/mote.tkm");
	}
}

bool BossSkill_Charge::IsPreferred(float distance) const {
	return distance >= CHARGE_PREFER_DISTANCE;
}

void BossSkill_Charge::Begin() {
	m_step = enStep_Windup;
	m_timer = 0.0f;
	m_waveScale = 0.0f;
	m_waveAlpha = 1.0f;
	m_movedDistance = 0.0f;
	m_isHit = false;
	m_isSwung = false;
	m_finished = false;
	m_isActive = true;
	m_groundY = m_owner->GetPosition().y;
	m_isOmenActive = true;
	m_omenFadeTimer = 0.0f;
	m_omenStart = m_owner->GetPosition();
	m_omenDir = Vector3::AxisZ;
	m_owner->GetRotation().Apply(m_omenDir);
	m_omenLength = 0.0f;

	m_owner->PlayBossAnim(Boss::enBossAnim_Charge);
	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, WINDUP_TIME);
	UpdateWave();
}

void BossSkill_Charge::Update() {
	if (m_finished) {
		return;
	}
	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	switch (m_step) {
	case enStep_Windup:
		UpdateWindup(dt);
		break;
	case enStep_Rise:
		UpdateRise(dt);
		break;
	case enStep_Dash:
		UpdateDash(dt);
		break;
	case enStep_Land:
		UpdateLand(dt);
		break;
	}
	UpdateWave();
}

void BossSkill_Charge::UpdateWindup(float dt) {
	//地面にいたまま、足元の波をだんだん大きくする
	m_owner->MoveBySkill(Vector3(0.0f, -FALL_SPEED, 0.0f));
	m_groundY = m_owner->GetPosition().y;
	m_waveScale = m_timer / WINDUP_TIME;
	//構えの間は、ボスが向いている方（プレイヤーの方）に波を向ける
	m_waveDir = Vector3::AxisZ;
	m_owner->GetRotation().Apply(m_waveDir);

	//動き出す少し前に杖を振り下ろし始めて、振り下ろしきったところで波に乗って走り出す
	//（溜めのポーズのまま動くと、滑っているように見えるため）
	if (!m_isSwung && m_timer >= WINDUP_TIME - Boss::CAST_SWING_TIME) {
		m_owner->RestartBossAnim(Boss::enBossAnim_Cast);
		m_isSwung = true;
	}

	//構えの間、今のプレイヤーの位置に向かって走ったときの道を予兆として出す
	Player* player = m_owner->GetPlayer();
	Vector3 toPlayer = player->GetPosition() - m_owner->GetPosition();
	toPlayer.y = 0.0f;
	float distance = toPlayer.Length();
	m_omenStart = m_owner->GetPosition();
	m_omenDir = m_waveDir;
	m_omenLength = min(distance + CHARGE_OVERSHOOT, CHARGE_MAX_DISTANCE);

	if (m_timer < WINDUP_TIME) {
		return;
	}

	//構えが終わったら、この時のプレイヤーの位置に向かって走る向きと距離を決める
	if (distance > 0.001f) {
		toPlayer.Normalize();
	}
	else {
		toPlayer = Vector3::AxisZ;
		m_owner->GetRotation().Apply(toPlayer);//ほぼ真上にいるときは今向いている方へ
	}
	m_dashDir = toPlayer;
	m_dashDistance = min(distance + CHARGE_OVERSHOOT, CHARGE_MAX_DISTANCE);
	m_waveScale = 1.0f;
	m_waveDir = m_dashDir;
	//予兆の道を本当に走る道に合わせて、消していく
	m_omenDir = m_dashDir;
	m_omenLength = m_dashDistance;
	m_isOmenActive = false;
	m_omenFadeTimer = OMEN_FADE_TIME;

	m_owner->StopStaffCharge();
	m_step = enStep_Rise;
	m_timer = 0.0f;

	//波に乗って走り出す音と、走っている間の音
	SoundManager::PlaySEAt(enSE_WaveRushStart, m_owner->GetPosition());
	m_rushSE.Play(enSE_WaveRushLoop, SoundManager::CalcDistanceRate(m_owner->GetPosition()));
}

void BossSkill_Charge::UpdateRise(float dt) {
	//その場で波に乗って浮き上がる（先に浮いておかないと、すぐ近くの倒れた柱に引っかかる）
	m_owner->MoveBySkill(Vector3(0.0f, RISE_SPEED, 0.0f));

	if (m_owner->GetPosition().y >= m_groundY + WAVE_HEIGHT || m_timer >= RISE_MAX_TIME) {
		m_step = enStep_Dash;
		m_timer = 0.0f;
	}
}

void BossSkill_Charge::UpdateDash(float dt) {
	//高さが足りないときだけ上に、足りていれば高さはそのまま（波の上に乗ったまま進む）
	Vector3 velocity = m_dashDir * CHARGE_SPEED;
	if (m_owner->GetPosition().y < m_groundY + WAVE_HEIGHT) {
		velocity.y = RISE_SPEED;
	}

	//波に乗っているので、柱や岩はすり抜ける（闘技場の壁だけで止まる）
	Vector3 before = m_owner->GetPosition();
	bool isHitWall = m_owner->MoveThroughObstacles(velocity);
	Vector3 moved = m_owner->GetPosition() - before;
	moved.y = 0.0f;
	float movedLength = moved.Length();
	m_movedDistance += movedLength;

	//プレイヤーに当たったらダメージ（1回の突進で1回だけ）
	Player* player = m_owner->GetPlayer();
	if (!m_isHit && !player->IsDown()) {
		Vector3 toPlayer = player->GetPosition() - m_owner->GetPosition();
		toPlayer.y = 0.0f;
		if (toPlayer.Length() < m_owner->GetColliderRadius() + HIT_EXTRA_RADIUS) {
			player->TakeDamage(m_owner->CalcSkillDamage(CHARGE_DAMAGE));
			m_isHit = true;
		}
	}

	//走っている音は、ボスとの距離で大きさを変える
	m_rushSE.SetVolume(SoundManager::CalcDistanceRate(m_owner->GetPosition()));

	//決めた距離を進んでも、障害物の上にいるときは抜けるまで進み続ける
	//（障害物の中で着地すると、キャラコンが柱に挟まって動けなくなるため）
	bool isReached = m_movedDistance >= m_dashDistance && !m_owner->IsOverlappingObstacle();
	//壁に当たった・時間切れのときは、障害物の上にいたら横に押し出してから着地する
	bool isForceStop = isHitWall || m_timer >= CHARGE_MAX_TIME;
	if (isForceStop) {
		m_owner->PushOutOfObstacles();
	}

	if (isReached || isForceStop) {
		m_step = enStep_Land;
		m_timer = 0.0f;
		m_rushSE.Stop();
	}
}

void BossSkill_Charge::UpdateLand(float dt) {
	//波が消えて落ちる
	m_owner->MoveBySkill(Vector3(0.0f, -FALL_SPEED, 0.0f));
	m_waveAlpha = max(0.0f, 1.0f - m_timer / WAVE_FADE_TIME);

	if (m_owner->IsOnGround() || m_timer >= LAND_MAX_TIME) {
		Finish();
	}
}

void BossSkill_Charge::UpdateWave() {
	//波はボスの真下の地面に置いて、ボスが波の上に乗っているように見せる
	Vector3 bossPos = m_owner->GetPosition();
	Vector3 wavePos(bossPos.x, m_groundY, bossPos.z);
	Quaternion rot;
	rot.SetRotationYFromDirectionXZ(m_waveDir);
	//構えの間は下から盛り上がるように、高さを先に小さくしておく
	float scale = WAVE_SCALE * m_waveScale;
	float scaleY = scale * m_waveScale;

	m_waveBody.SetPosition(wavePos);
	m_waveBody.SetRotation(rot);
	m_waveBody.SetScale(scale, scaleY, scale);
	m_waveBody.SetColor(WAVE_BODY_COLOR, WAVE_BODY_ALPHA * m_waveAlpha);
	m_waveBody.SetUVOffset(0.0f, m_effectTime * WAVE_FLOW_SPEED);
	m_waveBody.Update();

	m_waveBack.SetPosition(wavePos);
	m_waveBack.SetRotation(rot);
	m_waveBack.SetScale(scale, scaleY, scale);
	m_waveBack.SetColor(WAVE_BACK_COLOR, WAVE_BACK_ALPHA * m_waveAlpha);
	m_waveBack.SetUVOffset(m_effectTime * WAVE_FLOW_SPEED * 0.5f, 0.0f);
	m_waveBack.Update();

	m_waveWake.SetPosition(wavePos);
	m_waveWake.SetRotation(rot);
	m_waveWake.SetScale(scale);
	m_waveWake.SetColor(WAVE_WAKE_COLOR, WAVE_WAKE_ALPHA * m_waveAlpha);
	m_waveWake.SetUVOffset(0.0f, m_effectTime * WAVE_FLOW_SPEED);
	m_waveWake.Update();
}

void BossSkill_Charge::EmitSpray(float dt) {
	Vector3 side = Cross(Vector3::AxisY, m_waveDir);
	side.Normalize();
	Vector3 bossPos = m_owner->GetPosition();
	Vector3 front(bossPos.x, m_groundY, bossPos.z);
	front += m_waveDir * SPRAY_FRONT_OFFSET;

	auto random = [](float min, float max) {
		return min + (max - min) * (rand() % 1000) / 1000.0f;
	};

	//水しぶき：波の前から上と横に飛び散って、重力で落ちる
	m_dropletEmitTimer += dt;
	while (m_dropletEmitTimer >= DROPLET_INTERVAL) {
		m_dropletEmitTimer -= DROPLET_INTERVAL;
		for (auto& particle : m_dropletParticles) {
			if (particle.active) {
				continue;
			}
			float sideRate = random(-1.0f, 1.0f);
			particle.active = true;
			particle.pos = front + side * (SPRAY_SIDE_RANGE * sideRate);
			particle.pos.y += random(100.0f, 450.0f);
			particle.velocity = m_dashDir * (CHARGE_SPEED * 0.3f) + side * (sideRate * 500.0f);
			particle.velocity.y = random(300.0f, 700.0f);
			particle.life = particle.maxLife = DROPLET_LIFE;
			break;
		}
	}

	//霧：波の足元からふわっと広がる
	m_mistEmitTimer += dt;
	while (m_mistEmitTimer >= MIST_INTERVAL) {
		m_mistEmitTimer -= MIST_INTERVAL;
		for (auto& particle : m_mistParticles) {
			if (particle.active) {
				continue;
			}
			particle.active = true;
			particle.pos = front + side * (SPRAY_SIDE_RANGE * random(-1.0f, 1.0f));
			particle.pos.y += random(50.0f, 200.0f);
			particle.velocity = side * random(-200.0f, 200.0f);
			particle.velocity.y = random(50.0f, 150.0f);
			particle.life = particle.maxLife = MIST_LIFE;
			break;
		}
	}
}

void BossSkill_Charge::UpdateEffect() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_effectTime += dt;

	UpdateOmen(dt);

	//走っている間だけ水しぶきを出す（出た粒は技が終わっても最後まで飛ぶ）
	if (m_isActive && m_step == enStep_Dash) {
		EmitSpray(dt);
	}

	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());

	for (int i = 0;i < DROPLET_NUM;i++) {
		SprayParticle& particle = m_dropletParticles[i];
		if (!particle.active) {
			continue;
		}
		particle.life -= dt;
		if (particle.life <= 0.0f) {
			particle.active = false;
			continue;
		}
		particle.velocity.y -= DROPLET_GRAVITY * dt;
		particle.pos += particle.velocity * dt;
		float rate = particle.life / particle.maxLife;//1→0
		m_droplets[i].SetPosition(particle.pos);
		m_droplets[i].SetRotation(billboard);
		m_droplets[i].SetScale(DROPLET_SCALE);
		m_droplets[i].SetColor(DROPLET_COLOR, rate);
		m_droplets[i].Update();
	}
	for (int i = 0;i < MIST_NUM;i++) {
		SprayParticle& particle = m_mistParticles[i];
		if (!particle.active) {
			continue;
		}
		particle.life -= dt;
		if (particle.life <= 0.0f) {
			particle.active = false;
			continue;
		}
		particle.pos += particle.velocity * dt;
		float rate = particle.life / particle.maxLife;//1→0
		m_mists[i].SetPosition(particle.pos);
		m_mists[i].SetRotation(billboard);
		m_mists[i].SetScale(MIST_END_SCALE + (MIST_START_SCALE - MIST_END_SCALE) * rate);
		m_mists[i].SetColor(MIST_COLOR, MIST_ALPHA * rate);
		m_mists[i].Update();
	}
}

void BossSkill_Charge::UpdateOmen(float dt) {
	//alpha：予兆の濃さ（構えの始めにふわっと出て、走り出したら消えていく）
	float alpha = 0.0f;
	if (m_isOmenActive) {
		alpha = min(1.0f, m_timer / OMEN_APPEAR_TIME);
	}
	else if (m_omenFadeTimer > 0.0f) {
		m_omenFadeTimer -= dt;
		alpha = max(0.0f, m_omenFadeTimer / OMEN_FADE_TIME);
	}
	else {
		return;//出ていない
	}

	Vector3 floorPos(m_omenStart.x, m_groundY + OMEN_FLOOR_OFFSET_Y, m_omenStart.z);
	Quaternion rot;
	rot.SetRotationYFromDirectionXZ(m_omenDir);

	//水の帯：ボスの足元から突進する先まで伸ばし、模様を前に流す
	m_omenLane.SetPosition(floorPos);
	m_omenLane.SetRotation(rot);
	m_omenLane.SetScale(1.0f, 1.0f, m_omenLength / OMEN_LANE_LENGTH);
	m_omenLane.SetColor(OMEN_LANE_COLOR, OMEN_LANE_ALPHA * alpha);
	m_omenLane.SetUVOffset(0.0f, -m_effectTime * OMEN_FLOW_SPEED);
	m_omenLane.Update();

	//足元の波紋：時間をずらして、くり返し広がる
	for (int i = 0;i < OMEN_RIPPLE_NUM;i++) {
		float rate = fmodf(m_effectTime * OMEN_RIPPLE_SPEED + static_cast<float>(i) / OMEN_RIPPLE_NUM, 1.0f);
		m_omenRipples[i].SetPosition(floorPos);
		m_omenRipples[i].SetScale(1.0f + (OMEN_RIPPLE_MAX_SCALE - 1.0f) * rate);
		m_omenRipples[i].SetColor(OMEN_RIPPLE_COLOR, (1.0f - rate) * alpha);
		m_omenRipples[i].Update();
	}

	//光の粒：帯の上を、突進する向きに流れていく
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());
	Vector3 side = Cross(Vector3::AxisY, m_omenDir);
	side.Normalize();
	for (int i = 0;i < OMEN_MOTE_NUM;i++) {
		float rate = fmodf(m_effectTime * OMEN_MOTE_SPEED + static_cast<float>(i) / OMEN_MOTE_NUM, 1.0f);
		float sideRate = (i % 3 - 1) * 1.0f;//-1, 0, 1 の3列
		Vector3 motePos = floorPos + m_omenDir * (m_omenLength * rate) + side * (OMEN_MOTE_SIDE * sideRate);
		motePos.y += 30.0f + 40.0f * sinf(rate * Math::PI);
		m_omenMotes[i].SetPosition(motePos);
		m_omenMotes[i].SetRotation(billboard);
		m_omenMotes[i].SetScale(OMEN_MOTE_SCALE);
		m_omenMotes[i].SetColor(OMEN_MOTE_COLOR, sinf(rate * Math::PI) * alpha);
		m_omenMotes[i].Update();
	}
}

void BossSkill_Charge::Finish() {
	m_finished = true;
	m_isActive = false;
	m_isOmenActive = false;
	m_omenFadeTimer = 0.0f;
	m_rushSE.Stop();
}

void BossSkill_Charge::Cancel() {
	Finish();
}

void BossSkill_Charge::Render(RenderContext& rc) {
	//予兆は波より先に描く（床の上の水の帯）
	if (m_isOmenActive || m_omenFadeTimer > 0.0f) {
		m_omenLane.Draw(rc);
		for (auto& ripple : m_omenRipples) {
			ripple.Draw(rc);
		}
		for (auto& mote : m_omenMotes) {
			mote.Draw(rc);
		}
	}
	if (m_isActive) {
		m_waveWake.Draw(rc);
		m_waveBack.Draw(rc);
		m_waveBody.Draw(rc);
	}
	for (int i = 0;i < DROPLET_NUM;i++) {
		if (m_dropletParticles[i].active) {
			m_droplets[i].Draw(rc);
		}
	}
	for (int i = 0;i < MIST_NUM;i++) {
		if (m_mistParticles[i].active) {
			m_mists[i].Draw(rc);
		}
	}
}
