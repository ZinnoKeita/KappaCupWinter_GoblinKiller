#include "stdafx.h"
#include "Boss.h"
#include "Player.h"
#include "BossSkill_Thunder.h"
#include "BossSkill_Summon.h"
#include "BossSkill_Fireball.h"
#include "BossSkill_Tornado.h"
#include "BossSkill_Charge.h"
#include "ArenaObstacles.h"
#include "Fade.h"
#include "FireballManager.h"
#include "TornadoManager.h"
#include "GameSetting.h"

namespace {
	const char* BOSS_ANIM_PATHS[] = {
		"Assets/modelData/boss/boss_idle.tka",
		"Assets/modelData/boss/boss_walk.tka",
		"Assets/modelData/boss/boss_cast.tka",
		"Assets/modelData/boss/boss_charge.tka",
		"Assets/modelData/boss/boss_charge_loop.tka",
		"Assets/modelData/boss/boss_death.tka",
	};
	const float BOSS_ANIM_INTERPOLATE_TIME = 0.2f;
	const float BOSS_SWING_INTERPOLATE_TIME = 0.1f;//振り下ろしを流し直すときは短くつなぐ（遅れないように）
	const float CHARGE_ANIM_TIME = 2.0f;//溜め（boss_charge.tka）の長さ。終わったら溜めループにする

	//杖の骨から見た杖の先（光る玉）の位置（モデルの中で、杖の骨から真っすぐ235先）
	const Vector3 STAFF_TIP_LOCAL = { 0.0f, 0.0f, 235.0f };

	const float START_WAIT_TIME = 3.0f;//戦いが始まってから動き出すまでの時間（この間は止まって技も使わない）
	const float IDLE_TIME = 2.0f;//技が終わってから次の技を選ぶまでの時間（後隙のあと。この間に移動する）
	const float RECOVERY_TIME = 0.8f;//技の後隙（止まって向きも固定）

	const float BOSS_MOVE_SPEED = 450.0f;//移動の速さ（体が大きいので速め）
	//プレイヤーとの距離（止まる距離と歩き出す距離を分けて、ぎりぎりの所で少しずつ動かないようにする）
	const float MOVE_STOP_DISTANCE = 1000.0f; //歩いているとき、ここまで近づいたら止まる
	const float MOVE_START_DISTANCE = 1300.0f;//止まっているとき、ここより離れたら歩き出す

	//ボスの大きさ（1で高さ約388。当たり判定もこれに合わせて大きくなる）
	const float BOSS_SCALE = 2.0f;

	//コアを体の前にどれだけ出すか（スケール1のときの長さ。鎧と同じ深さで埋もれて見えないため）
	const float CORE_FORWARD_OFFSET = 8.0f;

	//コアの明かり
	//コアはモデルの中で、胸の骨（Chest）について(0, -49.5, 208)のあたりにある（モデルのファイルの座標。-Yが前、Zが上）
	//明かりはそこから少し前（-Y）に置く（コアの中に置くと、コアの表面が照らされない）
	//光の届く距離を短くしたので、コアに届くように近くに置く（-Yが前。コアの表面は-59.5）
	const Vector3 CORE_LIGHT_MODEL_POS = { 0.0f, -49.5f - 25.0f, 208.0f };
	const Vector3 CORE_LIGHT_COLOR = { 0.8f, 0.2f, 1.6f };//紫
	const float CORE_LIGHT_INTENSITY = 1.65f;//色にかける強さ
	const float CORE_LIGHT_RANGE = 115.0f;  //光が届く距離（胸のまわりだけ照らす）
	const float CORE_GLOW_SCALE = 0.9f;     //コアの光の板の大きさ（1で一辺100）
	const float CORE_GLOW_FORWARD = 25.0f;  //コアの真ん中から、光の板を前に出す距離
	const float CORE_GLOW_ALPHA = 0.8f;     //コアの光の板の濃さ
	//true：コアを仮のキューブで出す　false：コアのモデル（goblin_core.tkm）で出す
	const bool USE_CORE_CUBE = true;
	const float CORE_CUBE_SCALE = 0.5f;     //キューブの大きさ（1で一辺100）
	const float CORE_CUBE_SPIN_SPEED = 1.5f;//キューブがくるくる回る速さ（1秒に何ラジアン）
	const float CORE_CUBE_ALPHA = 0.9f;     //キューブの濃さ

	//コアの段階（体力が0になったら、時間内にコアを壊さないと自爆する）
	const Vector3 CORE_CENTER_MODEL_POS = { 0.0f, -49.5f, 208.0f };//コアの真ん中（モデルのファイルの座標）
	const float CORE_HIT_RADIUS = 70.0f;     //コアの当たり判定の半径（見た目より少し大きくして当てやすく）
	const int CORE_MAX_HP = 2000;            //コアの体力
	const float CORE_TIME_LIMIT = 45.0f;     //自爆までの時間（この間もボスは攻撃してくる）
	const Vector3 CORE_DANGER_COLOR = { 2.0f, 0.1f, 0.2f };//自爆が近づくと、コアの光が赤くなる
	const float CORE_PULSE_SPEED_MIN = 4.0f; //コアの光の点滅の速さ（始め）
	const float CORE_PULSE_SPEED_MAX = 25.0f;//コアの光の点滅の速さ（自爆の直前）
	const float LAST_STAND_DAMAGE_RATE = 1.5f;//最後のあがき中（コアが出ている間）の技のダメージの倍率
	const Vector3 CORE_CHARGE_COLOR = { 2.5f, 0.3f, 0.6f };//コアに集まる自爆の魔力の色（赤紫）
	const float CORE_CUBE_GROW = 0.6f;       //自爆の直前に、キューブがどれだけ大きくなるか（0.6で1.6倍）
	//体力バーの画像（赤）にかける色。1より大きい値も使って色を変える
	const Vector4 CORE_BAR_COLOR = { 0.7f, 0.8f, 3.5f, 1.0f };//コアの体力バー（赤い画像に青を強くかけて紫にする）
	const Vector4 BOSS_BAR_COLOR = { 1.0f, 1.0f, 1.0f, 1.0f };//ボスの体力バー（画像の色そのまま）

	//自爆
	const float SELF_DESTRUCT_CHARGE_TIME = 1.2f;//時間切れから爆発するまでの時間（光の玉がふくらむ）
	const float EXPLOSION_CHARGE_SCALE = 2.5f;   //爆発する直前の光の玉の大きさ（fireball_coreはスケール1で半径約130）
	const float EXPLOSION_MAX_SCALE = 30.0f;     //爆発で広がる大きさ（闘技場全体をのみこむ）
	const float EXPLOSION_SPREAD_TIME = 0.6f;    //爆発が広がりきるまでの時間
	const Vector3 EXPLOSION_COLOR = { 3.0f, 1.2f, 3.0f };//爆発の色（明るい紫）
	const float EXPLOSION_FLASH_IN_TIME = 0.08f; //画面が白くなるまでの時間
	const float EXPLOSION_FLASH_OUT_TIME = 1.5f; //白から戻るまでの時間
	const int EXPLOSION_DAMAGE = 999999;         //雑魚敵に与えるダメージ（必ず倒す）
	const float EXPLODED_HIDE_Y = -10000.0f;     //自爆して消えたボスの当たり判定を置いておく高さ
	const float CORE_TIMER_BLINK_TIME = 5.0f;    //残りこの秒数になったら、残り時間の文字を点滅させる

	//雑魚敵の守り（雑魚敵が生きている間、ボスが受けるダメージが減る）
	const float SHIELD_RATE_PER_MINION = 0.03f;//雑魚敵1体ごとに減らすダメージの割合
	const float SHIELD_RATE_MAX = 0.3f;        //減らすダメージの割合の上限
	const Vector4 SHIELD_BAR_COLOR = { 0.5f, 2.5f, 4.0f, 1.0f };//守られている間、体力バーに混ぜる色（赤い画像にかけて水色っぽくする）
	const float SHIELD_BAR_BLEND = 0.6f;       //体力バーにどれだけ水色を混ぜるか
	const Vector4 SHIELD_TEXT_COLOR = { 0.4f, 0.8f, 1.0f, 1.0f };//守りの文字の色（水色）
	//最後のあがき中に雑魚敵を倒すと、自爆までの時間が増える
	const float CORE_TIME_BONUS = 5.0f;       //雑魚敵1体で増える秒数
	const float TIME_BONUS_TEXT_TIME = 1.0f;   //「+3.0s」を出しておく時間
	const float TIME_BONUS_TEXT_RISE = 20.0f;  //「+3.0秒」が消えるまでに上がる高さ

	//ボスの体力のUI（画面の上のはしは540）
	//枠の画像（1280×112）の中の、バーが入る窓は枠の真ん中より12.5下。窓の大きさはバーの画像（1100×32）と同じ
	const float HP_BAR_W = 1100.0f;
	const float HP_BAR_H = 32.0f;
	const float HP_BAR_Y = 420.0f;               //バーの真ん中の高さ
	const float HP_FRAME_W = 1280.0f;
	const float HP_FRAME_H = 112.0f;
	const float HP_FRAME_Y = HP_BAR_Y + 12.5f;   //枠の真ん中の高さ
	const float HP_NAME_W = 520.0f;
	const float HP_NAME_H = 56.0f;
	const float HP_NAME_Y = HP_FRAME_Y + 80.0f;  //名前の画像の真ん中の高さ（枠の上）
	const float CORE_ICON_SIZE = 48.0f;
	const float CORE_ICON_Y = HP_FRAME_Y + 20.5f;//コアのアイコン（枠の真ん中の紫の宝石に重ねる）
	const float CORE_TEXT_SCALE = 1.3f;
	const float CORE_TEXT_X = -6.0f * 44.0f * CORE_TEXT_SCALE * 0.5f;//「コアを壊せ！」（6文字×44）を真ん中にする
	const float CORE_TEXT_Y = HP_NAME_Y + 30.0f;  //文字は左上が基準なので、高さの半分くらい上にする
	const Vector4 CORE_TEXT_COLOR = { 1.0f, 0.6f, 1.0f, 1.0f };//「コアを壊せ！」の色（明るい紫）
	//減った分のバー（オレンジ）：ダメージを受けたら少し待って、今の体力まで縮む
	const float HP_TRAIL_WAIT_TIME = 0.5f;       //縮み始めるまでの時間
	const float HP_TRAIL_SPEED = 0.6f;           //1秒に縮む割合（1.0でバー全部）

	//体力バーの下の文字の位置
	const float UI_TEXT_X = -250.0f;      //自爆までの時間と、守りの文字の左はし
	const float UI_ROW1_Y = 380.0f;       //1段目（自爆までの時間。戦闘中は守りの文字）
	const float UI_ROW2_Y = 325.0f;       //2段目（コアが出ている間の守りの文字）
	const float SHIELD_TEXT_OFFSET_Y = -15.0f;//守りの文字だけ、段の高さから少し下げる
	const float TIME_BONUS_TEXT_X = 300.0f;//「+3.0秒」（自爆までの時間の右）

	//溜めの音の大きさ（そのままだと大きすぎるので半分にする）
	const float CHARGE_SE_VOLUME = 0.25f;
}

void Boss::InitStatus() {
	m_maxHp = 60;

	//本モデル（スケール1で高さ約388）
	m_modelPath = "Assets/modelData/boss/goblin_warlord.tkm";
	m_modelScale = Vector3(BOSS_SCALE, BOSS_SCALE, BOSS_SCALE);
	//当たり判定はスケール1のときの大きさ×BOSS_SCALE
	m_boxHalfSize = Vector3(120.0f, 194.0f, 120.0f) * BOSS_SCALE;
	m_boxCenterHeight = 194.0f * BOSS_SCALE;

	m_colliderRadius = 110.0f * BOSS_SCALE;
	m_colliderHeight = 168.0f * BOSS_SCALE;
}

void Boss::InitModel() {
	for (int i = 0;i < enBossAnim_Num;i++) {
		m_bossAnimClips[i].Load(BOSS_ANIM_PATHS[i]);
	}
	m_bossAnimClips[enBossAnim_Idle].SetLoopFlag(true);
	m_bossAnimClips[enBossAnim_Walk].SetLoopFlag(true);
	m_bossAnimClips[enBossAnim_Cast].SetLoopFlag(false);
	m_bossAnimClips[enBossAnim_Charge].SetLoopFlag(false);
	m_bossAnimClips[enBossAnim_ChargeLoop].SetLoopFlag(true);
	m_bossAnimClips[enBossAnim_Death].SetLoopFlag(false);

	m_modelRender.Init(m_modelPath, m_bossAnimClips, enBossAnim_Num);
	m_staffBoneNo = m_modelRender.FindBoneID(L"Staff");

	//コアもボスと同じ骨なので、同じアニメーションを流して胸に付いていかせる
	m_coreModel.Init("Assets/modelData/boss/goblin_core.tkm", m_bossAnimClips, enBossAnim_Num);
	m_coreModel.SetScale(m_modelScale);
	m_coreModel.Update();

	//コアを壊されたときに差し替える、壊れたコア
	m_brokenCoreModel.Init("Assets/modelData/boss/goblin_core_broken.tkm", m_bossAnimClips, enBossAnim_Num);
	m_brokenCoreModel.SetScale(m_modelScale);
	m_brokenCoreModel.Update();

	InitCoreLight(m_coreLight);
	//出てくる前（まだ真ん中に置かれていない）は光らせない。Updateで光らせる
	m_coreLight.SetColor(Vector3::Zero);
	m_coreLight.Update();

	//コアの光（いつもカメラを向く光の板）
	m_coreGlow.Init("Assets/effect/BossSkill/Charge/glow_orb.tkm");
	//仮のコア（明かりに関係なく光るので、暗い洞窟でも必ず見える）
	m_coreCube.Init("Assets/modelData/boss/core_cube.tkm");

	//自爆の光の玉（火の玉の芯のモデルを大きくして使う）
	m_explosion.Init("Assets/effect/BossSkill/Fireball/fireball_core.tkm");
}

void Boss::InitCoreLight(PointLight& light) {
	light.Init();
	light.SetColor(CORE_LIGHT_COLOR * CORE_LIGHT_INTENSITY);
	light.SetRange(CORE_LIGHT_RANGE);
	light.Update();
}

Vector3 Boss::CalcCoreLightPosition(const ModelRender& bodyModel, const Quaternion& rotation) {
	return CalcChestPoint(bodyModel, rotation, CORE_LIGHT_MODEL_POS);
}

Vector3 Boss::GetCorePosition() const {
	return CalcChestPoint(m_modelRender, m_rotation, CORE_CENTER_MODEL_POS);
}

Vector3 Boss::CalcChestPoint(const ModelRender& bodyModel, const Quaternion& rotation, const Vector3& modelPos) {
	Vector3 pos = modelPos;
	int chestBoneNo = bodyModel.FindBoneID(L"Chest");
	if (chestBoneNo >= 0) {
		//モデルの中の点を、今のアニメーションの胸の位置に動かす
		//①最初のポーズの逆行列で「胸の骨から見た位置」に直す
		//②今の胸の骨のワールド行列で、ワールドの位置にする（ボスの位置・向き・大きさも入っている）
		Bone* chest = bodyModel.GetBone(chestBoneNo);
		chest->GetInvBindPoseMatrix().Apply(pos);
		chest->GetWorldMatrix().Apply(pos);
	}
	//コアのモデルは体より少し前に出しているので、同じだけ前に出す
	Vector3 forward = Vector3::AxisZ;
	rotation.Apply(forward);
	return pos + forward * (CORE_FORWARD_OFFSET * BOSS_SCALE);
}

void Boss::PlayBossAnim(EnBossAnim anim) {
	if (anim != m_currentAnim) {
		m_animTimer = 0.0f;
		//杖を振り上げて溜め始めたら、溜めの音を鳴らす
		if (anim == enBossAnim_Charge || anim == enBossAnim_ChargeLoop) {
			PlayChargeSE();
		}
	}
	m_currentAnim = anim;
	m_modelRender.PlayAnimation(anim, BOSS_ANIM_INTERPOLATE_TIME);
	m_coreModel.PlayAnimation(anim, BOSS_ANIM_INTERPOLATE_TIME);
	m_brokenCoreModel.PlayAnimation(anim, BOSS_ANIM_INTERPOLATE_TIME);
}

void Boss::RestartBossAnim(EnBossAnim anim) {
	//エンジンは「今と同じアニメーション」を流しても何もしないので、
	//一度ほかのアニメーション（待機）に切り替えてから流し直す
	if (m_currentAnim == anim) {
		m_modelRender.PlayAnimation(enBossAnim_Idle, BOSS_SWING_INTERPOLATE_TIME);
		m_coreModel.PlayAnimation(enBossAnim_Idle, BOSS_SWING_INTERPOLATE_TIME);
		m_brokenCoreModel.PlayAnimation(enBossAnim_Idle, BOSS_SWING_INTERPOLATE_TIME);
	}
	m_currentAnim = anim;
	m_animTimer = 0.0f;
	m_modelRender.PlayAnimation(anim, BOSS_SWING_INTERPOLATE_TIME);
	m_coreModel.PlayAnimation(anim, BOSS_SWING_INTERPOLATE_TIME);
	m_brokenCoreModel.PlayAnimation(anim, BOSS_SWING_INTERPOLATE_TIME);

	//杖を振り下ろす音
	if (anim == enBossAnim_Cast) {
		SoundManager::PlaySEAt(enSE_BossCast, m_position);
	}
}

void Boss::StartStaffCharge(const Vector3& color, float chargeTime) {
	m_staffCharge.Start(color, chargeTime);
}

void Boss::StopStaffCharge() {
	m_staffCharge.Stop();
	StopChargeSE();
}

void Boss::PlayChargeSE() {
	if (m_chargeLoopSE.IsPlaying()) {
		return;//もう溜めている（溜め→溜めループに変わったときなど）
	}
	//光が集まり始める音と、集まっている間の音
	float volume = SoundManager::CalcDistanceRate(m_position) * CHARGE_SE_VOLUME;
	m_chargeStartSE.Play(enSE_BossChargeStart, volume);
	m_chargeLoopSE.Play(enSE_BossChargeLoop, volume);
}

void Boss::StopChargeSE() {
	m_chargeStartSE.Stop();
	m_chargeLoopSE.Stop();
}

Vector3 Boss::GetStaffTipPosition() const {
	if (m_staffBoneNo < 0) {
		return m_position;//骨が見つからないとき（念のため）
	}
	//骨のワールド行列には、ボスの位置・回転・大きさも入っているので、掛けるだけでワールド座標になる
	Vector3 tip = STAFF_TIP_LOCAL;
	m_modelRender.GetBone(m_staffBoneNo)->GetWorldMatrix().Apply(tip);
	return tip;
}

void Boss::MoveBySkill(const Vector3& velocity) {
	float dt = g_gameTime->GetFrameDeltaTime();
	Vector3 speed = velocity;
	m_position = m_charaCon.Execute(speed, dt);
	m_moveSpeed = Vector3::Zero;//技が終わった後、前の速度が残らないようにする
}

bool Boss::MoveThroughObstacles(const Vector3& velocity) {
	//キャラコンを使わずに位置を直接動かす（マップの当たり判定は壁も柱も1つのモデルなので、
	//キャラコンを使うと柱にも当たってしまう）
	float dt = g_gameTime->GetFrameDeltaTime();
	m_position += velocity * dt;
	//壁だけは、マップのデータの円で止める
	bool isHitWall = ArenaObstacles::ClampInsideArena(m_position, m_colliderRadius);
	//キャラコンの位置も合わせておく（次にキャラコンで動かすとき、ここから動く）
	m_charaCon.SetPosition(m_position);
	SyncRigidBody();
	m_moveSpeed = Vector3::Zero;
	return isHitWall;
}

bool Boss::IsOverlappingObstacle() const {
	return ArenaObstacles::IsOverlapping(m_position, m_colliderRadius);
}

void Boss::PushOutOfObstacles() {
	ArenaObstacles::PushOut(m_position, m_colliderRadius);
	m_charaCon.SetPosition(m_position);
	SyncRigidBody();
}

void Boss::MoveOnGround(const Vector3& velocity) {
	//キャラコンは雑魚敵（ほかのキャラコン）にも壁のように当たって止まってしまうので、
	//横の動きは自分で計算する（突進と同じく、マップのデータの障害物と壁だけを見る）
	float dt = g_gameTime->GetFrameDeltaTime();
	Vector3 next = m_position;
	next.x += velocity.x * dt;
	next.z += velocity.z * dt;
	//柱や岩に入ったら横に押し出す（斜めに当たると、押し出されて柱のまわりを回りこむ）
	ArenaObstacles::PushOut(next, m_colliderRadius);
	ArenaObstacles::ClampInsideArena(next, m_colliderRadius);
	m_position.x = next.x;
	m_position.z = next.z;
	m_charaCon.SetPosition(m_position);
	//縦（重力・地面）だけキャラコンで動かす。当たり判定の体（剛体）もここで動く
	MoveWithCollision(Vector3::Zero);
}

void Boss::SyncRigidBody() {
	//キャラコンのSetPositionは位置の数字を変えるだけで、当たり判定の体（剛体）は動かない
	//（剛体はExecuteの最後で動く）。なので、キャラコンと同じ計算で剛体を動かしておく
	btTransform& trans = m_charaCon.GetRigidBody()->GetBody()->getWorldTransform();
	trans.setOrigin(btVector3(
		m_position.x,
		m_position.y + m_colliderHeight * 0.5f + m_colliderRadius,
		m_position.z));
}

void Boss::UpdateAI() {
	if (m_player == nullptr) {
		return;
	}
	//プレイヤーへの向きと距離（高さは無視）
	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0.0f;
	float distance = toPlayer.Length();
	if (distance > 0.001f) {
		toPlayer.Normalize();
	}

	//戦いの段階ごとの動き
	switch (m_phase) {
	case enPhase_Core:
		UpdateCorePhase(toPlayer, distance);
		return;
	case enPhase_SelfDestruct:
		UpdateSelfDestruct();
		return;
	case enPhase_Exploded:
		return;//自爆して消えた
	case enPhase_CoreBroken:
		//倒された後（クリアのスロー中）は、その場に立って止まる（突進で浮いていたら落ちる）
		MoveWithCollision(Vector3::Zero);
		return;
	default:
		break;
	}

	UpdateBattle(toPlayer, distance);
}

void Boss::UpdateBattle(const Vector3& toPlayer, float distance) {
	if (m_player->IsDown()) {
		if (m_currentSkill != nullptr) {
			m_currentSkill->Cancel();
			m_currentSkill = nullptr;
		}
		StopStaffCharge();
		m_recoveryTimer = 0.0f;
		MoveWithCollision(Vector3::Zero);//止まっていても重力はかける
		return;
	}

	//始まってしばらくは、その場で待機する（プレイヤーの方は向く）
	if (m_startWaitTimer > 0.0f) {
		m_startWaitTimer -= g_gameTime->GetFrameDeltaTime();
		PlayBossAnim(enBossAnim_Idle);
		MoveWithCollision(Vector3::Zero);
		if (distance > 0.001f) {
			m_rotation.SetRotationY(atan2f(toPlayer.x, toPlayer.z));
		}
		return;
	}

	UpdateSkill(distance);
	UpdateMove(toPlayer, distance);

	//向き：技の発射後と後隙の間は固定、それ以外（準備中・移動中）はプレイヤーを向く
	bool isRotationLocked = m_recoveryTimer > 0.0f;
	if (m_currentSkill != nullptr && m_currentSkill->IsRotationLocked()) {
		isRotationLocked = true;
	}
	if (!isRotationLocked && distance > 0.001f) {
		m_rotation.SetRotationY(atan2f(toPlayer.x, toPlayer.z));
	}
}

void Boss::UpdateMove(const Vector3& toPlayerDir, float distance) {
	//突進のように、技が自分でボスを動かすときは何もしない
	if (m_currentSkill != nullptr && m_currentSkill->IsControllingMove()) {
		return;
	}
	//技の最中は止まる（アニメーションは技を始めたときに詠唱にしてある）
	if (m_currentSkill != nullptr) {
		m_isWalking = false;//技が終わったら、歩き出す距離より遠いときだけ歩く
		MoveWithCollision(Vector3::Zero);
		return;
	}

	//止まる距離と歩き出す距離を分ける
	//（1つの距離だけだと、ぎりぎりに立っているときにプレイヤーが少し動くたびに、ボスも少し動いてしまう）
	if (m_isWalking && distance <= MOVE_STOP_DISTANCE) {
		m_isWalking = false;
	}
	else if (!m_isWalking && distance >= MOVE_START_DISTANCE) {
		m_isWalking = true;
	}

	//後隙の間と、歩いていないときは止まる
	if (m_recoveryTimer > 0.0f || !m_isWalking) {
		//後隙の間は、杖を振り下ろしたアニメーションを最後まで流す（すぐ待機にすると杖が跳ね上がる）
		if (!(m_recoveryTimer > 0.0f && m_currentAnim == enBossAnim_Cast)) {
			PlayBossAnim(enBossAnim_Idle);
		}
		MoveWithCollision(Vector3::Zero);
		return;
	}
	PlayBossAnim(enBossAnim_Walk);
	MoveOnGround(toPlayerDir * BOSS_MOVE_SPEED);
}

void Boss::UpdateSkill(float distance) {
	float dt = g_gameTime->GetFrameDeltaTime();

	//全部の技のCDを進める（技を使っている最中も進めるので最初に書く）
	for (auto& skill : m_skills) {
		skill->UpdateCooldown(dt);
	}

	if (m_currentSkill != nullptr) {
		m_currentSkill->Update();
		if (m_currentSkill->IsFinished()) {
			m_currentSkill = nullptr;
			StopStaffCharge();//止め忘れても技が終わったら消す
			m_idelTimer = 0.0f;
			m_recoveryTimer = RECOVERY_TIME;//技が終わったら後隙に入る
		}
		return;
	}

	//後隙の間は次の技を選ばない
	if (m_recoveryTimer > 0.0f) {
		m_recoveryTimer -= dt;
		return;
	}

	//形態変化した直後の最初の技は、CDや射程に関係なく必ず雑魚敵召喚にする
	if (m_isForceSummon) {
		m_isForceSummon = false;
		m_currentSkill = m_summonSkill;
		PlayBossAnim(enBossAnim_Charge);
		m_currentSkill->Begin();
		m_currentSkill->StartCooldown();
		return;
	}

	m_idelTimer += dt;

	//CDが明けていて、射程に入っている技だけ集める
	//優先する技（遠いときの突進）があれば、そっちだけにする
	std::vector<BossSkill*> readySkills;
	std::vector<BossSkill*> preferredSkills;
	for (auto& skill : m_skills) {
		if (skill->IsReady() && skill->IsInRange(distance)) {
			readySkills.push_back(skill.get());
			if (skill->IsPreferred(distance)) {
				preferredSkills.push_back(skill.get());
			}
		}
	}
	//優先する技は待ち時間を待たずにすぐ使う（遠いと積極的に突進してくる）
	if (!preferredSkills.empty()) {
		readySkills = preferredSkills;
	}
	else if (m_idelTimer < IDLE_TIME) {
		return;
	}
	if (readySkills.empty()) {
		return;//使える技がなければ待つ
	}

	int index = rand() % static_cast<int>(readySkills.size());
	m_currentSkill = readySkills[index];
	PlayBossAnim(enBossAnim_Charge);//どの技もまず溜め（杖を振り上げる）。撃つ瞬間に各技が振り下ろしにする
	m_currentSkill->Begin();
	m_currentSkill->StartCooldown();
}

bool Boss::Start() {
	//モデルとコア（胸のコアは体とは別のモデル）はEnemy::Startの中のInitModelで作る
	Enemy::Start();
	InitHpUI();
	m_staffCharge.Init();
	m_coreCharge.Init();

	m_skills.push_back(std::make_unique<BossSkill_Thunder>());
	//雑魚敵召喚は、形態変化した直後に必ず使うので、どれか覚えておく
	auto summon = std::make_unique<BossSkill_Summon>();
	m_summonSkill = summon.get();
	m_skills.push_back(std::move(summon));
	m_skills.push_back(std::make_unique<BossSkill_Fireball>());
	m_skills.push_back(std::make_unique<BossSkill_Tornado>());
	m_skills.push_back(std::make_unique<BossSkill_Charge>());

	for (auto& skill : m_skills) {
		skill->Init(this);
	}
	

	return true;
}

void Boss::InitHpUI() {
	//バーは左はしを基準にして、右に向かって縮める（幅の半分だけ左に置くと、画面の真ん中にそろう）
	const float BAR_LEFT_X = -HP_BAR_W * 0.5f;

	//後ろの暗いバー → 減った分（オレンジ）→ 今の体力（赤）→ 枠 の順に重ねる
	m_hpBarBack.Init("Assets/sprite/BossUI/boss_hp_back.dds", HP_BAR_W, HP_BAR_H);
	m_hpBarBack.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarBack.SetPosition(Vector3(BAR_LEFT_X, HP_BAR_Y, 0.0f));
	m_hpBarBack.Update();

	m_hpTrail.Init("Assets/sprite/BossUI/boss_hp_damage.dds", HP_BAR_W, HP_BAR_H);
	m_hpTrail.SetPivot(Vector2(0.0f, 0.5f));
	m_hpTrail.SetPosition(Vector3(BAR_LEFT_X, HP_BAR_Y, 0.0f));
	m_hpTrail.Update();

	m_hpBar.Init("Assets/sprite/BossUI/boss_hp_fill.dds", HP_BAR_W, HP_BAR_H);
	m_hpBar.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBar.SetPosition(Vector3(BAR_LEFT_X, HP_BAR_Y, 0.0f));
	m_hpBar.SetMulColor(BOSS_BAR_COLOR);
	m_hpBar.Update();

	//枠と名前とコアのアイコンは、真ん中を基準にして画面の真ん中に置く
	m_hpFrame.Init("Assets/sprite/BossUI/boss_hp_frame.dds", HP_FRAME_W, HP_FRAME_H);
	m_hpFrame.SetPosition(Vector3(0.0f, HP_FRAME_Y, 0.0f));
	m_hpFrame.Update();

	m_nameSprite.Init("Assets/sprite/BossUI/boss_name.dds", HP_NAME_W, HP_NAME_H);
	m_nameSprite.SetPosition(Vector3(0.0f, HP_NAME_Y, 0.0f));
	m_nameSprite.Update();

	m_coreIcon.Init("Assets/sprite/BossUI/boss_core_icon.dds", CORE_ICON_SIZE, CORE_ICON_SIZE);
	m_coreIcon.SetPosition(Vector3(0.0f, CORE_ICON_Y, 0.0f));
	m_coreIcon.Update();
	m_coreIconBroken.Init("Assets/sprite/BossUI/boss_core_icon_broken.dds", CORE_ICON_SIZE, CORE_ICON_SIZE);
	m_coreIconBroken.SetPosition(Vector3(0.0f, CORE_ICON_Y, 0.0f));
	m_coreIconBroken.Update();

	//コアが出ている間は、名前の代わりに「コアを壊せ！」を出す
	m_fontName.SetText(L"コアを壊せ！");
	m_fontName.SetPosition(CORE_TEXT_X, CORE_TEXT_Y, 0.0f);
	m_fontName.SetScale(CORE_TEXT_SCALE);
	m_fontName.SetColor(CORE_TEXT_COLOR);
	m_fontName.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));

	//自爆までの残り時間（体力バーの下に出す）
	m_coreTimerText.SetPosition(UI_TEXT_X, UI_ROW1_Y, 0.0f);
	m_coreTimerText.SetScale(1.5f);
	m_coreTimerText.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));

	//雑魚敵に守られている表示（位置は段階によって変えるので、UpdateMinionShieldで決める）
	m_shieldText.SetScale(1.0f);
	m_shieldText.SetColor(SHIELD_TEXT_COLOR);
	m_shieldText.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));

	//自爆までの時間が増えた表示（残り時間の文字の右）
	m_timeBonusText.SetScale(1.5f);
	m_timeBonusText.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
}

void Boss::SetHpBar(float rate) {
	if (rate < 0.0f) { rate = 0.0f; }
	//減ったときは、減った分（オレンジ）を少し待ってから縮める
	if (rate < m_hpRate) {
		m_hpTrailWaitTimer = HP_TRAIL_WAIT_TIME;
	}
	m_hpRate = rate;
	m_hpBar.SetScale(Vector3(rate, 1, 1));
	m_hpBar.Update();
}

void Boss::ResetHpBar() {
	//満タンにする（減った分も残さない）
	m_hpRate = 1.0f;
	m_hpTrailRate = 1.0f;
	m_hpTrailWaitTimer = 0.0f;
	SetHpBar(1.0f);
}

void Boss::UpdateHpTrail() {
	float dt = g_gameTime->GetFrameDeltaTime();
	if (m_hpTrailWaitTimer > 0.0f) {
		m_hpTrailWaitTimer -= dt;
	}
	else if (m_hpTrailRate > m_hpRate) {
		//今の体力まで、少しずつ縮める
		m_hpTrailRate -= HP_TRAIL_SPEED * dt;
		if (m_hpTrailRate < m_hpRate) {
			m_hpTrailRate = m_hpRate;
		}
	}
	m_hpTrail.SetScale(Vector3(m_hpTrailRate, 1, 1));
	m_hpTrail.Update();
}

void Boss::OnDamaged(int finalDamage, float partRate) {
	//コアが出ている間のダメージは、コアの体力を減らす（IntersectRayでコアに当たったときだけ来る）
	if (m_phase == enPhase_Core) {
		m_coreHp -= finalDamage;
		SetHpBar(static_cast<float>(m_coreHp) / static_cast<float>(CORE_MAX_HP));
		if (m_coreHp <= 0) {
			BreakCore();
		}
		return;
	}
	SetHpBar(static_cast<float>(m_hp) / static_cast<float>(m_maxHp));
}

void Boss::OnDefeated() {
	//体力が0になっても倒れない。コアを出して、時間内に壊さないと自爆する
	//（コアが出た後も、弾が当たるたびに体力0のままここが呼ばれるので、最初の1回だけ始める）
	if (m_phase == enPhase_Battle) {
		StartCorePhase();
	}
}

void Boss::StartCorePhase() {
	m_phase = enPhase_Core;
	m_coreTimer = CORE_TIME_LIMIT;
	m_coreHp = CORE_MAX_HP;

	//技はそのまま続ける（コアが出ている間も、ボスは攻撃してくる）
	//胸のコアに、自爆の魔力がどんどん集まっていく（自爆までの時間をかけて大きくなる）
	m_coreCharge.Start(CORE_CHARGE_COLOR, CORE_TIME_LIMIT);
	//次に選ぶ技は必ず雑魚敵召喚（今使っている技は最後まで続ける）
	m_isForceSummon = true;

	//最後のあがき：技のダメージを上げる
	//（火の玉と竜巻は、それぞれの管理クラスがダメージを与えるので、そっちにも倍率を渡す）
	FireballManager* fireballManager = FindGO<FireballManager>("fireballManager");
	if (fireballManager != nullptr) {
		fireballManager->SetDamageRate(LAST_STAND_DAMAGE_RATE);
	}
	TornadoManager* tornadoManager = FindGO<TornadoManager>("tornadoManager");
	if (tornadoManager != nullptr) {
		tornadoManager->SetDamageRate(LAST_STAND_DAMAGE_RATE);
	}

	//体力バーをコアの体力にする（色はUpdateMinionShieldで毎フレーム紫にする）
	ResetHpBar();
}

int Boss::CalcSkillDamage(int baseDamage) const {
	float rate = 1.0f;
	if (m_phase == enPhase_Core) {
		rate = LAST_STAND_DAMAGE_RATE;
	}
	return static_cast<int>(baseDamage * rate + 0.5f);
}

void Boss::UpdateMinionShield() {
	//生きている雑魚敵を数える（ボスも"enemy"という名前なので、自分はとばす）
	int count = 0;
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy) {
		if (enemy != this && enemy->IsActive() && !enemy->IsDefeated()) {
			count++;
		}
		return true;
	});

	//最後のあがき中に雑魚敵が減ったら、減った数だけ自爆までの時間を増やす
	//（召喚で増えたときは何もしないので、減ったときだけ見る）
	if (m_phase == enPhase_Core && count < m_minionCount) {
		int killed = m_minionCount - count;
		m_coreTimer += CORE_TIME_BONUS * killed;
		//最初の時間より長くはしない（コアの光の危なさの計算が0〜1からはみ出ないように）
		if (m_coreTimer > CORE_TIME_LIMIT) {
			m_coreTimer = CORE_TIME_LIMIT;
		}
		wchar_t text[32];
		swprintf_s(text, L"+%.1f秒", CORE_TIME_BONUS * killed);
		m_timeBonusText.SetText(text);
		m_timeBonusTextTimer = TIME_BONUS_TEXT_TIME;
	}
	m_minionCount = count;

	//雑魚敵1体ごとに、ボスが受けるダメージを減らす（EnemyのTakeDamageでm_damageRateがかけられる）
	float shieldRate = SHIELD_RATE_PER_MINION * count;
	if (shieldRate > SHIELD_RATE_MAX) {
		shieldRate = SHIELD_RATE_MAX;
	}
	m_damageRate = 1.0f - shieldRate;

	//守られている間は、体力バーに水色を混ぜて、減らしている割合を出す
	Vector4 barColor = (m_phase == enPhase_Core) ? CORE_BAR_COLOR : BOSS_BAR_COLOR;
	if (count > 0) {
		//元の色と水色を SHIELD_BAR_BLEND の割合で混ぜる
		barColor.x += (SHIELD_BAR_COLOR.x - barColor.x) * SHIELD_BAR_BLEND;
		barColor.y += (SHIELD_BAR_COLOR.y - barColor.y) * SHIELD_BAR_BLEND;
		barColor.z += (SHIELD_BAR_COLOR.z - barColor.z) * SHIELD_BAR_BLEND;
		wchar_t text[32];
		//FontRenderのSetTextは、渡した文字をもう一度swprintf_sの書式として使うので、
		//「%」を出すには、ここで「%%」を作って渡す（%%%% → %% → %）
		swprintf_s(text, L"雑魚の守り  ダメージ-%d%%%%", static_cast<int>(shieldRate * 100.0f + 0.5f));
		m_shieldText.SetText(text);
		//コアが出ている間は1段目に自爆までの時間があるので、守りの文字は2段目にずらす
		float textY = (m_phase == enPhase_Core) ? UI_ROW2_Y : UI_ROW1_Y;
		m_shieldText.SetPosition(UI_TEXT_X, textY + SHIELD_TEXT_OFFSET_Y, 0.0f);
	}
	m_hpBar.SetMulColor(barColor);
	m_hpBar.Update();
}

void Boss::UpdateCorePhase(const Vector3& toPlayerDir, float distance) {
	//戦闘中と同じように、歩いて技を使ってくる
	UpdateBattle(toPlayerDir, distance);

	//プレイヤーが倒されたら、時間は止める（もうゲームオーバーなので）
	if (m_player->IsDown()) {
		return;
	}

	m_coreTimer -= g_gameTime->GetFrameDeltaTime();
	if (m_coreTimer <= 0.0f) {
		m_coreTimer = 0.0f;
		StartSelfDestruct();
	}
}

void Boss::StopCurrentSkill() {
	if (m_currentSkill != nullptr) {
		m_currentSkill->Cancel();
		m_currentSkill = nullptr;
	}
	StopStaffCharge();
	m_recoveryTimer = 0.0f;
	//突進で柱をすり抜けている途中だったときに、柱の中で止まらないようにする
	PushOutOfObstacles();
}

void Boss::StartSelfDestruct() {
	m_phase = enPhase_SelfDestruct;
	m_selfDestructTimer = 0.0f;
	//技をやめて、集めた魔力を爆発の光の玉に変える
	StopCurrentSkill();
	m_coreCharge.Stop();
	//杖を振り下ろして、胸の光の玉をふくらませる
	RestartBossAnim(enBossAnim_Cast);
	m_explosionTimer = -1.0f;
}

void Boss::UpdateSelfDestruct() {
	MoveWithCollision(Vector3::Zero);
	m_selfDestructTimer += g_gameTime->GetFrameDeltaTime();
	if (m_selfDestructTimer >= SELF_DESTRUCT_CHARGE_TIME) {
		Explode();
	}
}

void Boss::Explode() {
	m_phase = enPhase_Exploded;
	m_explosionTimer = 0.0f;

	//プレイヤーは無敵でもダッシュ中でも倒れる
	m_player->Kill();
	//雑魚敵もみんな倒れる（ボスも同じ"enemy"の名前なので、自分はとばす）
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy) {
		if (enemy != this && enemy->IsActive() && !enemy->IsDefeated()) {
			enemy->TakeDamage(EXPLOSION_DAMAGE);
		}
		return true;
	});

	//大きな音と、画面が真っ白になる光
	Vector3 corePos = GetCorePosition();
	SoundManager::PlaySE(enSE_FireballExplode);
	SoundManager::PlaySE(enSE_LightningStrike);
	Fade::GetInstance()->StartFadeOut(Vector3(1.0f, 1.0f, 1.0f), EXPLOSION_FLASH_IN_TIME);
	m_isFlashing = true;

	//ボスは消えるので、当たり判定の体も遠く（地面の下）に動かしておく
	m_explosion.SetPosition(corePos);
	m_position.y = EXPLODED_HIDE_Y;
	m_charaCon.SetPosition(m_position);
	SyncRigidBody();
}

void Boss::BreakCore() {
	m_phase = enPhase_CoreBroken;
	//攻撃の途中でも技をやめて、集めていた魔力も消える
	StopCurrentSkill();
	m_coreCharge.Stop();
	//倒れるアニメーション（この後のスローの間に倒れて、白くなるときに雑魚敵も倒れる）
	PlayBossAnim(enBossAnim_Death);
	SoundManager::PlaySEAt(enSE_FireballExplode, GetCorePosition());
	SetHpBar(0.0f);
}

void Boss::UpdateCoreLight() {
	Vector3 color = CORE_LIGHT_COLOR;
	float intensity = CORE_LIGHT_INTENSITY;
	float danger = 0.0f;//0（始め）〜1（自爆の直前）。魔力が溜まるほどキューブを大きくする

	if (m_phase == enPhase_Core) {
		//自爆が近づくほど、赤くなって速く点滅する
		danger = 1.0f - m_coreTimer / CORE_TIME_LIMIT;
		color = CORE_LIGHT_COLOR + (CORE_DANGER_COLOR - CORE_LIGHT_COLOR) * danger;
		float pulseSpeed = CORE_PULSE_SPEED_MIN + (CORE_PULSE_SPEED_MAX - CORE_PULSE_SPEED_MIN) * danger;
		float pulse = 0.5f + 0.5f * sinf((CORE_TIME_LIMIT - m_coreTimer) * pulseSpeed);
		intensity = CORE_LIGHT_INTENSITY * (1.0f + pulse * 1.5f);
	}
	else if (m_phase == enPhase_SelfDestruct) {
		//爆発の直前は、どんどん明るくする
		float rate = m_selfDestructTimer / SELF_DESTRUCT_CHARGE_TIME;
		color = CORE_DANGER_COLOR;
		intensity = CORE_LIGHT_INTENSITY * (2.5f + rate * 8.0f);
		danger = 1.0f;
	}
	else if (m_phase == enPhase_CoreBroken || m_phase == enPhase_Exploded) {
		intensity = 0.0f;//コアが壊れた・ボスが消えたら光らない
	}

	m_coreLight.SetPosition(CalcCoreLightPosition(m_modelRender, m_rotation));
	m_coreLight.SetColor(color * intensity);
	m_coreLight.Update();

	//コアの光の板：明かりと同じ色で、明かりが強いときは明るく大きくする
	//コアの表面より手前に置かないと、コアのモデルに隠れてしまう
	Vector3 forward = Vector3::AxisZ;
	m_rotation.Apply(forward);
	float brightness = intensity / CORE_LIGHT_INTENSITY;//いつもは1、点滅で最大2.5くらい
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());
	m_coreGlow.SetPosition(GetCorePosition() + forward * CORE_GLOW_FORWARD);
	m_coreGlow.SetRotation(billboard);
	m_coreGlow.SetScale(CORE_GLOW_SCALE * (0.8f + 0.2f * brightness));
	m_coreGlow.SetColor(color * brightness, CORE_GLOW_ALPHA);
	m_coreGlow.Update();

	//仮のコア：胸の位置で、ボスの向きに合わせつつ、縦の軸でくるくる回す
	m_cubeSpinAngle += CORE_CUBE_SPIN_SPEED * g_gameTime->GetFrameDeltaTime();
	Quaternion spin;
	spin.SetRotation(Vector3::AxisY, m_cubeSpinAngle);
	Quaternion cubeRotation;
	cubeRotation.Multiply(m_rotation, spin);
	m_coreCube.SetPosition(GetCorePosition());
	m_coreCube.SetRotation(cubeRotation);
	m_coreCube.SetScale(CORE_CUBE_SCALE * (1.0f + CORE_CUBE_GROW * danger));
	m_coreCube.SetColor(color * brightness, CORE_CUBE_ALPHA);
	m_coreCube.Update();
}

void Boss::UpdateExplosionEffect() {
	float dt = g_gameTime->GetFrameDeltaTime();

	//爆発の溜め：胸の光の玉がふくらむ
	if (m_phase == enPhase_SelfDestruct) {
		float rate = m_selfDestructTimer / SELF_DESTRUCT_CHARGE_TIME;
		m_explosion.SetPosition(GetCorePosition());
		m_explosion.SetScale(EXPLOSION_CHARGE_SCALE * rate);
		m_explosion.SetColor(EXPLOSION_COLOR, 1.0f);
		m_explosion.SetUVOffset(0.0f, m_selfDestructTimer * 2.0f);
		m_explosion.Update();
		return;
	}

	//爆発：一気に広がって、だんだん消える
	if (m_explosionTimer >= 0.0f) {
		m_explosionTimer += dt;
		float rate = m_explosionTimer / EXPLOSION_SPREAD_TIME;
		if (rate > 1.0f) { rate = 1.0f; }
		//最初は速く、最後はゆっくり広がる
		float spread = 1.0f - (1.0f - rate) * (1.0f - rate);
		m_explosion.SetScale(EXPLOSION_CHARGE_SCALE + (EXPLOSION_MAX_SCALE - EXPLOSION_CHARGE_SCALE) * spread);
		m_explosion.SetColor(EXPLOSION_COLOR, 1.0f - rate);
		m_explosion.SetUVOffset(0.0f, m_explosionTimer * 2.0f);
		m_explosion.Update();
	}

	//真っ白になったら、ゆっくり元に戻す
	if (m_isFlashing && !Fade::GetInstance()->IsFading()) {
		Fade::GetInstance()->StartFadeIn(EXPLOSION_FLASH_OUT_TIME);
		m_isFlashing = false;
	}
}

bool Boss::IntersectRay(const Vector3& origin, const Vector3& dir, float& dist, float& partRate) const {
	if (m_phase == enPhase_Battle) {
		return Enemy::IntersectRay(origin, dir, dist, partRate);
	}
	if (m_phase != enPhase_Core) {
		return false;//自爆中・倒された後は当たらない
	}
	//コアが出ている間は、コア（球）にだけ当たる
	partRate = 1.0f;
	return IntersectCore(origin, dir, dist);
}

bool Boss::IntersectCore(const Vector3& origin, const Vector3& dir, float& dist) const {
	if (m_phase != enPhase_Battle && m_phase != enPhase_Core) {
		return false;//自爆中・壊れた後はコアがない
	}
	//球の中心から、レイの一番近い点までの距離が半径より小さければ当たり
	Vector3 toCore = GetCorePosition() - origin;
	float along = toCore.Dot(dir);//レイの向きに、どれだけ進んだところが一番近いか
	if (along < 0.0f) {
		return false;//後ろにある
	}
	Vector3 closest = origin + dir * along;
	Vector3 diff = GetCorePosition() - closest;
	float distSq = diff.LengthSq();
	if (distSq > CORE_HIT_RADIUS * CORE_HIT_RADIUS) {
		return false;
	}
	//球の表面までの距離（中心に一番近い所から、半径の分だけ手前）
	dist = along - sqrtf(CORE_HIT_RADIUS * CORE_HIT_RADIUS - distSq);
	return true;
}

void Boss::OnSpawn() {
	m_startWaitTimer = START_WAIT_TIME;
	m_phase = enPhase_Battle;
	m_isWalking = false;
	m_explosionTimer = -1.0f;
	m_isFlashing = false;
	m_hpBar.SetMulColor(BOSS_BAR_COLOR);
	ResetHpBar();
}

void Boss::Update() {
	Enemy::Update();

	//溜めが最後まで流れたら、振り上げたままの溜めループにつなぐ
	m_animTimer += g_gameTime->GetFrameDeltaTime();
	if (m_currentAnim == enBossAnim_Charge && m_animTimer >= CHARGE_ANIM_TIME) {
		PlayBossAnim(enBossAnim_ChargeLoop);
	}

	//技のエフェクト（技が終わった後に残るものもあるので、全部の技で動かす）
	for (auto& skill : m_skills) {
		skill->UpdateEffect();
	}
	//杖の先の光（モデルを更新した後なので、今のアニメーションの杖の先に合う）
	m_staffCharge.Update(GetStaffTipPosition());
	//胸のコアに集まる自爆の魔力（杖のエフェクトと同じものを、コアの位置で使う）
	m_coreCharge.Update(GetCorePosition());
	//溜めの音はボスとの距離で大きさを変える
	float chargeVolume = SoundManager::CalcDistanceRate(m_position) * CHARGE_SE_VOLUME;
	m_chargeStartSE.SetVolume(chargeVolume);
	m_chargeLoopSE.SetVolume(chargeVolume);

	//コアを体に付いていかせる
	//コアはモデルの前側（ボスのローカルの+Z）にあるので、ボスの向きに合わせて少し前に出す
	Vector3 forward = Vector3::AxisZ;
	m_rotation.Apply(forward);
	Vector3 corePos = m_position + forward * (CORE_FORWARD_OFFSET * BOSS_SCALE);
	m_coreModel.SetPosition(corePos);
	m_coreModel.SetRotation(m_rotation);
	m_coreModel.Update();
	m_brokenCoreModel.SetPosition(corePos);
	m_brokenCoreModel.SetRotation(m_rotation);
	m_brokenCoreModel.Update();

	//コアの明かりを胸に付いていかせる（体のモデルを更新した後なので、今のアニメーションの胸に合う）
	UpdateCoreLight();
	UpdateExplosionEffect();
	UpdateHpTrail();

	//雑魚敵の守りと、雑魚敵を倒したときの自爆までの時間の追加（戦闘中とコアが出ている間だけ）
	if (m_phase == enPhase_Battle || m_phase == enPhase_Core) {
		UpdateMinionShield();
	}
	//「+3.0s」は少しずつ上がりながら消える
	if (m_timeBonusTextTimer > 0.0f) {
		m_timeBonusTextTimer -= g_gameTime->GetFrameDeltaTime();
		float rate = m_timeBonusTextTimer / TIME_BONUS_TEXT_TIME;
		if (rate < 0.0f) { rate = 0.0f; }
		m_timeBonusText.SetPosition(TIME_BONUS_TEXT_X, UI_ROW1_Y + TIME_BONUS_TEXT_RISE * (1.0f - rate), 0.0f);
		m_timeBonusText.SetColor(0.3f * rate, 1.0f * rate, 0.4f * rate, rate);
	}

	//自爆までの残り時間の表示（残り5秒からは点滅）
	if (m_phase == enPhase_Core) {
		wchar_t text[64];
		swprintf_s(text, L"自爆まで  %.1f秒", m_coreTimer);
		m_coreTimerText.SetText(text);
		float alpha = 1.0f;
		if (m_coreTimer < CORE_TIMER_BLINK_TIME && fmodf(m_coreTimer, 0.5f) < 0.25f) {
			alpha = 0.3f;
		}
		m_coreTimerText.SetColor(1.0f * alpha, 0.2f * alpha, 0.3f * alpha, alpha);
	}
}

void Boss::Render(RenderContext& rc) {
	//自爆した後は、体とコアは消える
	if (m_phase != enPhase_Exploded) {
		Enemy::Render(rc);
		//コアを壊されたら、壊れたコアに差し替える
		if (m_phase == enPhase_CoreBroken) {
			m_brokenCoreModel.Draw(rc);
		}
		else {
			if (USE_CORE_CUBE) {
				m_coreCube.Draw(rc);
			}
			else {
				m_coreModel.Draw(rc);
			}
			m_coreGlow.Draw(rc);
		}
	}
	//技が終わった後に残るエフェクトもあるので、全部の技を描く（使っていない技は何も描かない）
	for (auto& skill : m_skills) {
		skill->Render(rc);
	}
	m_staffCharge.Render(rc);
	m_coreCharge.Render(rc);
	//自爆の光の玉
	if (m_phase == enPhase_SelfDestruct || m_explosionTimer >= 0.0f) {
		m_explosion.Draw(rc);
	}
	//ここから下はUI（撮影でUIを消しているときは出さない。GameSetting.h）
	if (!IS_SHOW_GAME_UI) {
		return;
	}
	if (m_phase != enPhase_Exploded) {
		//後ろの暗いバー → 減った分 → 今の体力 → 枠 の順に描く（あとに描いたものが上に重なる）
		m_hpBarBack.Draw(rc);
		m_hpTrail.Draw(rc);
		m_hpBar.Draw(rc);
		m_hpFrame.Draw(rc);
		if (m_phase == enPhase_Core) {
			//コアが出ている間は、名前の代わりに「コアを壊せ！」
			m_fontName.Draw(rc);
		}
		else {
			m_nameSprite.Draw(rc);
		}
		//枠の真ん中の宝石に、コアのアイコンを重ねる（コアが出たら光るアイコン、壊したら割れたアイコン）
		if (m_phase == enPhase_Core || m_phase == enPhase_SelfDestruct) {
			m_coreIcon.Draw(rc);
		}
		else if (m_phase == enPhase_CoreBroken) {
			m_coreIconBroken.Draw(rc);
		}
	}
	if (m_phase == enPhase_Core) {
		m_coreTimerText.Draw(rc);
		if (m_timeBonusTextTimer > 0.0f) {
			m_timeBonusText.Draw(rc);
		}
	}
	if ((m_phase == enPhase_Battle || m_phase == enPhase_Core) && m_minionCount > 0) {
		m_shieldText.Draw(rc);
	}
}