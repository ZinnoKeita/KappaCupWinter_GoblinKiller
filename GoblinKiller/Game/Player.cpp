#include "stdafx.h"
#include "Player.h"
#include "Enemy.h"
#include "SoundManager.h"
#include "GameSetting.h"

namespace {
	//始まったときの位置と向き（cave_arena_layout_k2.jsonのプレイヤーの出現位置）
	const Vector3 PLAYER_START_POS = { 0.0f, 0.0f, 2200.0f };
	const float PLAYER_START_YAW = Math::PI;//-Zの方（ボスがいる真ん中の方）を向く

	//Playerの動き
	const float EYE_HEIGHT = 160.0f;//目の高さ
	const float MOVE_SPEED = 250.0f;//移動速度
	const float LOOK_SPEED = 3.0f;//視点の回転速度
	const float GRAVITY = 980.0f;//重力
	const float PITCH_LIMIT = 80.0f;//上下に向ける最大角度

	//射撃に関して
	//const float FIRE_INTERVAL = 0.15f;//射撃間隔（秒）
	const float FIRE_RANGE = 5000.0f;//射程
	//const int FIRE_DAMAGE = 25;//1発のダメージ
	const float RAY_OFFSET = 30.0f;//自分の当たり判定を避けるため、レイを少し前から始める

	struct WeaponData {
		const wchar_t* name; //表示名
		float fireInterval;//連射間隔
		int damage;//１発のダメージ
		int pellets;//１回に出る段数（ショットガン用）
		float spread;//弾のばらつき
		int magazine;//マガジンの大きさ
		float reloadTime;//リロード時間（秒）
		float range;//射程
		float coreDamageRate;//ボスのコアに当てたときのダメージの倍率
	};

	const int WEAPON_NUM = 3;
	const WeaponData WEAPONS[WEAPON_NUM] = {
		{L"RIFLE",0.10f,9,1,0.01f,30,1.5f,1500.0f,1.0f},
		{L"SHOTGUN",0.80f,9,8,0.08f,6,2.5f,800.0f,0.9f},//8発まとめて当たりやすいので少し下げる
		{L"SNIPER",1.50f,100,1,0.00f,5,2.0f,8000.0f,1.5f},//小さいコアを狙い撃つので上げる
	};

	//-1.0~1.0のランダムな値
	float RandomSigned() {
		return(static_cast<float>(rand()) / RAND_MAX) * 2.0f - 1.0f;
	}

	//壁・床だけに当たるレイの結果（キャラクターの当たり判定のカプセルは通り抜ける）
	//エンジンのRayTestはボスのカプセルにも当たってしまい、カプセルの中にあるコアに弾が届かなかったので自分で作る
	struct StageRayResultCallback : public btCollisionWorld::ClosestRayResultCallback
	{
		StageRayResultCallback(const btVector3& from, const btVector3& to)
			: btCollisionWorld::ClosestRayResultCallback(from, to) {}

		bool needsCollision(btBroadphaseProxy* proxy) const override {
			const btCollisionObject* object = static_cast<const btCollisionObject*>(proxy->m_clientObject);
			if (object->getUserIndex() == enCollisionAttr_Character) {
				return false;//キャラクターは無視する（敵の当たり判定はIntersectRayでする）
			}
			return btCollisionWorld::ClosestRayResultCallback::needsCollision(proxy);
		}
	};

	//壁・床までレイを飛ばして、一番近い当たった場所を調べる
	bool RayTestStage(const Vector3& rayStart, const Vector3& rayEnd, Vector3& hitPos) {
		btVector3 start(rayStart.x, rayStart.y, rayStart.z);
		btVector3 end(rayEnd.x, rayEnd.y, rayEnd.z);
		StageRayResultCallback callback(start, end);
		PhysicsWorld::GetInstance()->GetDynamicWorld()->rayTest(start, end, callback);
		if (!callback.hasHit()) {
			return false;
		}
		hitPos.Lerp(callback.m_closestHitFraction, rayStart, rayEnd);
		return true;
	}


	//銃のモデル
	const float GUN_OFFSET_RIGHT = 20.0f;//視線から見て右へのずれ
	const float GUN_OFFSET_UP = -25.0f;//視線から見て下へのずれ
	const float GUN_OFFSET_FORWARD = 50.0f;//視線から見て前へのずれ
	//const float GUN_SCALE = 2.5f;//銃の大きさ
	//const float GUN_MODEL_YAW_DEG = -90.0f;//モデルの向きの修正
	const float GUN_SCALE = 0.7f;//銃の大きさ（新モデルはスケール1で長さ約110〜160あるので小さくする）
	const float GUN_MODEL_YAW_DEG = 0.0f;//モデルの向きの修正（新モデルは最初から銃口が+Zを向いているので回さない）
	//銃のモデルの中の銃口の位置（スケール1のとき。右・上・前）。モデルの一番前の頂点から測った
	const Vector3 GUN_MUZZLE_LOCAL[3] = {
		{ 0.3f, 5.8f, 64.6f },//ライフル
		{ 0.1f, 1.0f, 74.4f },//ショットガン
		{ 0.1f, 5.0f, 94.7f },//スナイパー
	};
	const float GUN_RECOIL_DISTANCE = 8.0f;
	const float GUN_RECOIL_RECOVER = 12.0f;

	//武器ごとの銃のモデル
	//const char* GUN_MODEL_PATHS[3] = {
	//	"Assets/modelData/ak4.tkm",
	//	"Assets/modelData/shotgun.tkm",
	//	"Assets/modelData/suna2.tkm",
	//};
	const char* GUN_MODEL_PATHS[3] = {
		"Assets/modelData/weapon/assault/weapon_assault.tkm",
		"Assets/modelData/weapon/shotgun/weapon_shotgun.tkm",
		"Assets/modelData/weapon/sniper/weapon_sniper.tkm",
	};

	//武器ごとの銃のアニメーション（長さは連射間隔・リロード時間と同じに作ってある）
	const char* GUN_FIRE_ANIM_PATHS[3] = {
		"Assets/modelData/weapon/assault/weapon_assault_fire.tka",
		"Assets/modelData/weapon/shotgun/weapon_shotgun_fire.tka",
		"Assets/modelData/weapon/sniper/weapon_sniper_fire.tka",
	};
	const char* GUN_RELOAD_ANIM_PATHS[3] = {
		"Assets/modelData/weapon/assault/weapon_assault_reload.tka",
		"Assets/modelData/weapon/shotgun/weapon_shotgun_reload.tka",
		"Assets/modelData/weapon/sniper/weapon_sniper_reload.tka",
	};


	//武器ごとの効果音（撃つ音は「1」から3種類並んでいるので、ランダムで1つ選ぶ）
	const EnSE GUN_FIRE_SE_FIRST[3] = { enSE_AssaultFire1, enSE_ShotgunFire1, enSE_SniperFire1 };
	const EnSE GUN_RELOAD_SE[3] = { enSE_AssaultReload, enSE_ShotgunReload, enSE_SniperReload };
	const int GUN_FIRE_SE_NUM = 3;
	const float GUN_FIRE_SE_VOLUME = 1.05f;//撃つ音の大きさ（0.7だと小さかったので1.5倍）


	//視点操作の調整
	const float LOOK_DEADZONE = 0.15f;//これ以下の倒し具合は無視する
	const float LOOK_CURVE = 2.0f;//大きいほど、少し倒したときの動きが遅くなる

	//右スティックの倒し具合を0.0~1.0のなめらかな値で取得する
	//パッドがつながっていない時はfalseを返す
	bool GetAnalogRStick(float& outX, float& outY) {
		XINPUT_STATE state;
		ZeroMemory(&state, sizeof(state));
		if (XInputGetState(0, & state) != ERROR_SUCCESS) {
			return false;//未接続
		}

		//-32768~32767を-1.0~1.0に治す
		float x = state.Gamepad.sThumbRX / 32767.0f;
		float y = state.Gamepad.sThumbRY / 32767.0f;
		if (x > 1.0f) { x = 1.0f; }
		if (x < -1.0f) { x = -1.0f; }
		if (y > 1.0f) { y = 1.0f; }
		if (y < -1.0f) { y = -1.0f; }

		//倒した長さ
		float length = sqrtf(x * x + y * y);
		if (length < LOOK_DEADZONE) {
			outX = 0.0f;
			outY = 0.0f;
			return true;//デッドゾーン内
		}

		//デッドゾーンを引いて、0.0~1.0に伸ばし直す
		float rate = (length - LOOK_DEADZONE) / (1.0f - LOOK_DEADZONE);
		if (rate > 1.0f) { rate = 1.0f; }

		//カーブをかける（2乗すると、小さい入力ほど、より小さく）
		rate = powf(rate, LOOK_CURVE);

		//向きは変えず、長さだけrateにする
		outX = x / length * rate;
		outY = y / length * rate;
		return true;
	}

	//プレイヤー体力
	const int PLAYER_MAX_HP = 100;
	const float DAMAGE_INVINCIBLE_TIME = 2.5f;//ダメージ後の無敵時間

	//ダッシュ
	const float DASH_SPEED = 1500.0f;//ダッシュ中の速さ
	const float DASH_TIME = 0.15f;//ダッシュが続く時間
	const float DASH_COOLDOWN = 0.6f;//ダッシュのCD

	//UIの位置と大きさ
	const float HP_BAR_LEFT_X = -600.0f;
	const float HP_BAR_Y = -290.0f;
	const float HP_BAR_W = 300.0f;
	const float HP_BAR_H = 20.0f;
	const float DASH_BAR_Y = -320.0f;
	const float DASH_BAR_H = 10.0f;

	//倒れたときのカメラ（体はないので、カメラの高さと傾きだけで倒れたように見せる）
	const float DOWN_KNEEL_TIME = 0.45f;//ひざをつくまでの時間
	const float DOWN_KNEEL_WAIT = 0.35f;//ひざをついたまま止まる時間
	const float DOWN_FALL_TIME = 0.55f;//横に倒れるまでの時間
	const float DOWN_FALL_START = DOWN_KNEEL_TIME + DOWN_KNEEL_WAIT;//倒れ始める時間
	const float DOWN_FALL_END = DOWN_FALL_START + DOWN_FALL_TIME;//地面に着く時間
	const float DOWN_BOUNCE_TIME = 0.3f;//地面に着いたときの小さな跳ね返り
	const float DOWN_BOUNCE_HEIGHT = 8.0f;
	const float KNEEL_EYE_HEIGHT = 90.0f;//ひざをついたときの目の高さ
	const float GROUND_EYE_HEIGHT = 22.0f;//地面に倒れたときの目の高さ
	const float KNEEL_PITCH = Math::DegToRad(-20.0f);//ひざをついたときは少し下を見る
	const float GROUND_PITCH = Math::DegToRad(-3.0f);//倒れたら地面すれすれを見る
	const float KNEEL_ROLL = Math::DegToRad(6.0f);//ひざをついたときの少しの傾き
	const float GROUND_ROLL = Math::DegToRad(80.0f);//倒れたときの傾き（ほぼ真横）
	const float DOWN_SIDE_SHIFT = 40.0f;//倒れる方向へ頭がずれる距離
	const float DOWN_FADE_START = DOWN_FALL_END + 1.2f;//倒れたまま少し待ってから暗くする
	const float DOWN_FADE_TIME = 1.0f;//真っ暗になるまでの時間
}



bool Player::Start() {
	//Player（マップの入口側から始めて、ボス（真ん中）の方を向く）
	m_position = PLAYER_START_POS;
	m_yaw = PLAYER_START_YAW;

	//キャラコンの初期化
	m_charaCon.Init(25.0f, 120.0f, m_position);

	//近いものが見切れないように近平面を小さくする
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);
	//前のゲームで倒れてカメラが傾いたままなので、まっすぐに戻す
	g_camera3D->SetUp(Vector3(0.0f, 1.0f, 0.0f));

	//初期体力の代入
	m_hp = PLAYER_MAX_HP;
	InitHpUI();


	//Gun
	m_crosshair.Init("Assets/sprite/maruten.dds", 64.0f, 64.0f);
	m_crosshair.SetPosition(Vector3(0.0f, 0.0f, 0.0f));
	m_crosshair.Update();

	m_bulletManager.Init();
	m_hitEffect.Init();
	m_muzzleFlash.Init();

	InitGunModel();

	//すべての武器をマガジン満タンで始める
	for (int i = 0;i < WEAPON_NUM;i++) {
		m_ammo[i] = WEAPONS[i].magazine;
	}

	UpdateAmmoText();

	m_hud.Init();



	return true;
}


void Player::Update() {

	


	float dt = g_gameTime->GetFrameDeltaTime();

	if (m_invincibleTimer > 0.0f) {
		m_invincibleTimer -= dt;
	}
	if (m_flashAlpha > 0.0f) {
		m_flashAlpha -= dt * 1.5f;//だんだん消えていく
		if (m_flashAlpha < 0.0f) {
			m_flashAlpha = 0.0f;
		}
	}
	//倒れている間は薄い赤で出しっぱなしにする
	if (IsDown()) {
		m_flashAlpha = 0.4f;
	}

	m_damageFlash.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, m_flashAlpha));
	m_damageFlash.Update();

	//HUDの更新（倒れた瞬間の表示も更新したいので、下のreturnより前で呼ぶ）
	float dashRate = 1.0f - m_dashCooldown / DASH_COOLDOWN;
	m_hud.Update(m_hp, PLAYER_MAX_HP, dashRate, m_weaponNo,
		m_ammo[m_weaponNo], WEAPONS[m_weaponNo].magazine, m_isReloading);

	m_bulletManager.Update();
	m_hitEffect.Update();
	//体力が０なら倒れる演出だけして、ここから先はなし
	if (IsDown()) {
		m_downTimer += dt;
		UpdateDownCamera();
		return;
	}

	//順番が大事:向きを決める->その向きで移動->最後にカメラへ反映
	Look();
	UpdateDash();

	Move();
	UpdateCamera();

	UpdateGunModel();

	ChangeWeapon();
	UpdateReload();

	//Gun
	m_fireTimer -= dt;

	//右トリガーを押している間、一定間隔で撃つ
	if (g_pad[0]->IsPress(enButtonRB2) && m_fireTimer <= 0.0f && !m_isReloading) {
		if (m_ammo[m_weaponNo] > 0) {
			Fire();
			PlayGunAnim(enGunAnim_Fire);
			//毎回同じ音だと単調なので、3種類からランダムに鳴らす
			EnSE fireSE = static_cast<EnSE>(GUN_FIRE_SE_FIRST[m_weaponNo] + rand() % GUN_FIRE_SE_NUM);
			SoundManager::PlaySE(fireSE, GUN_FIRE_SE_VOLUME);
			m_recoil = 1.0f;
			m_ammo[m_weaponNo]--;//１発消費
			m_fireTimer = WEAPONS[m_weaponNo].fireInterval;
			UpdateAmmoText();

			if (m_ammo[m_weaponNo] == 0) {
				StartReload();
			}
		}
		else {
			StartReload();
		}
	}

	//銃口の光を、今の銃口に合わせる（撃った後に呼ぶので、撃ったフレームから光る）
	m_muzzleFlash.Update(m_muzzlePos, m_lookDir);
}

void Player::Look() {
	float dt = g_gameTime->GetFrameDeltaTime();

	float stickX = 0.0f;
	float stickY = 0.0f;
	if (!GetAnalogRStick(stickX, stickY)) {
		//パッドがない時は、今まで道理エンジンの値を使う
		stickX = g_pad[0]->GetRStickXF();
		stickY = g_pad[0]->GetRStickYF();
	}

	m_yaw += stickX * LOOK_SPEED * dt;
	m_pitch += stickY * LOOK_SPEED * dt;

	//真上・ましたを向いてひっくり返らないように制限
	const float limit = Math::DegToRad(PITCH_LIMIT);
	if (m_pitch > limit) { m_pitch = limit; }
	if (m_pitch < -limit) { m_pitch = -limit; }
}

void Player::Move() {
	float dt = g_gameTime->GetFrameDeltaTime();

	if (m_isDashing) {
		m_moveSpeed.x = m_dashDir.x * DASH_SPEED;
		m_moveSpeed.z = m_dashDir.z * DASH_SPEED;
	}
	else {
		//移動には「水平方向の向き」だけを使う（上を向いても空には飛ばない）
		Vector3 forward(sinf(m_yaw), 0.0f, cosf(m_yaw));
		Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));

		float stickX = g_pad[0]->GetLStickXF();
		float stickY = g_pad[0]->GetLStickYF();

		//水平方向の速度(Yは重力用に残しておく)
		Vector3 horizontal = forward * (stickY * MOVE_SPEED) + right * (stickX * MOVE_SPEED);

		m_moveSpeed.x = horizontal.x;
		m_moveSpeed.z = horizontal.z;
	}
	
	//重力
	if (m_charaCon.IsOnGround()) {
		m_moveSpeed.y = 0.0f;
	}
	else {
		m_moveSpeed.y -= GRAVITY * dt;
	}

	m_position = m_charaCon.Execute(m_moveSpeed, dt);
}

void Player::UpdateCamera() {
	//角度から「向いている方向」を計算
	m_lookDir.x = cosf(m_pitch) * sinf(m_yaw);
	m_lookDir.y = sinf(m_pitch);
	m_lookDir.z = cosf(m_pitch) * cosf(m_yaw);

	//目の位置にカメラを置いて、向いている方向を見る
	m_eyePos = m_position;
	m_eyePos.y += EYE_HEIGHT;

	g_camera3D->SetPosition(m_eyePos);
	g_camera3D->SetTarget(m_eyePos + m_lookDir);
}

void Player::UpdateDownCamera() {
	float t = m_downTimer;

	//1.ひざをつく：目の高さが下がって、少し下を向く（最初は速く、最後はゆっくり）
	float kneelRate = t / DOWN_KNEEL_TIME;
	if (kneelRate > 1.0f) { kneelRate = 1.0f; }
	kneelRate = 1.0f - (1.0f - kneelRate) * (1.0f - kneelRate);

	float eyeHeight = EYE_HEIGHT + (KNEEL_EYE_HEIGHT - EYE_HEIGHT) * kneelRate;
	float pitch = m_downStartPitch + (KNEEL_PITCH - m_downStartPitch) * kneelRate;
	float roll = KNEEL_ROLL * kneelRate;
	float sideShift = 0.0f;

	//2.横に倒れる：だんだん速く倒れる（重力で倒れる感じ）
	if (t > DOWN_FALL_START) {
		float fallRate = (t - DOWN_FALL_START) / DOWN_FALL_TIME;
		if (fallRate > 1.0f) { fallRate = 1.0f; }
		fallRate = fallRate * fallRate;

		eyeHeight = KNEEL_EYE_HEIGHT + (GROUND_EYE_HEIGHT - KNEEL_EYE_HEIGHT) * fallRate;
		pitch = KNEEL_PITCH + (GROUND_PITCH - KNEEL_PITCH) * fallRate;
		roll = KNEEL_ROLL + (GROUND_ROLL - KNEEL_ROLL) * fallRate;
		sideShift = DOWN_SIDE_SHIFT * fallRate;
	}

	//3.地面に着いたら、小さく1回跳ね返る
	if (t > DOWN_FALL_END && t < DOWN_FALL_END + DOWN_BOUNCE_TIME) {
		float bounceRate = (t - DOWN_FALL_END) / DOWN_BOUNCE_TIME;
		eyeHeight += sinf(bounceRate * Math::PI) * DOWN_BOUNCE_HEIGHT;
	}

	//角度から向きを計算（UpdateCameraと同じ）
	m_lookDir.x = cosf(pitch) * sinf(m_yaw);
	m_lookDir.y = sinf(pitch);
	m_lookDir.z = cosf(pitch) * cosf(m_yaw);
	Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));
	Vector3 up(-sinf(pitch) * sinf(m_yaw), cosf(pitch), -sinf(pitch) * cosf(m_yaw));

	//カメラの「上」を右へ傾ける＝画面が横に倒れる（頭も右へずれる）
	Vector3 rollUp = up * cosf(roll) + right * sinf(roll);

	m_eyePos = m_position + right * sideShift;
	m_eyePos.y += eyeHeight;
	g_camera3D->SetPosition(m_eyePos);
	g_camera3D->SetTarget(m_eyePos + m_lookDir);
	g_camera3D->SetUp(rollUp);

	//倒れたまま少し待ってから、画面を黒くしていく
	float fadeRate = (t - DOWN_FADE_START) / DOWN_FADE_TIME;
	if (fadeRate < 0.0f) { fadeRate = 0.0f; }
	if (fadeRate > 1.0f) { fadeRate = 1.0f; }
	m_fadeSprite.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, fadeRate));
	m_fadeSprite.Update();
}

bool Player::IsGameOverReady() const {
	return IsDown() && m_downTimer >= DOWN_FADE_START + DOWN_FADE_TIME;
}

void Player::Fire() {

	const WeaponData& weapon = WEAPONS[m_weaponNo];

	//視線に垂直な「右」と「上」の方向（ばらつき用）
	Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));
	Vector3 up(-sinf(m_pitch) * sinf(m_yaw), cosf(m_pitch), -sinf(m_pitch) * cosf(m_yaw));

	//弾の数だけレイを撃つ
	for (int i = 0;i < weapon.pellets;i++) {
		Vector3 dir = m_lookDir
			+ right * (RandomSigned() * weapon.spread)
			+ up * (RandomSigned() * weapon.spread);
		dir.Normalize();
		FireRay(dir);
	}

	//銃口の光と煙・火花（弾の数に関係なく1回）
	m_muzzleFlash.Play(m_muzzlePos, m_lookDir, m_weaponNo);
}

void Player::FireRay(const Vector3& dir) {
	//１．壁・床までの距離を調べる
	float wallDist = WEAPONS[m_weaponNo].range;
	Vector3 rayStart = m_eyePos + dir * RAY_OFFSET;
	Vector3 rayEnd = m_eyePos + dir * wallDist;
	Vector3 hitPos;
	bool isWallHit = false;
	if (RayTestStage(rayStart, rayEnd, hitPos)) {
		wallDist = (hitPos - m_eyePos).Length();
		isWallHit = true;
	}

	//２．的の中で、一番近くて、壁より手前の物を探す
	Enemy* nearest = nullptr;
	float nearestDist = wallDist;
	float nearestPartRate = 1.0f;

	QueryGOs<Enemy>("enemy", [&](Enemy* enemy) {
		if (enemy == nullptr || enemy->IsDead()||enemy->IsDefeated()|| !enemy->IsActive()) {
			return true;//次へ
		}
		float dist = 0.0f;
		float partRate = 1.0f;
		if (enemy->IntersectRay(m_eyePos, dir, dist, partRate) && dist < nearestDist) {
			nearestDist = dist;
			nearestPartRate = partRate;
			nearest = enemy;
		}
		
		return true;
		});

	//３．当たったらダメージ
	if (nearest != nullptr) {
		//当たった場所にエフェクトを出す（敵の体なら血、コアなら紫のかけら）
		//コアは戦闘中でも紫にしたいので、コアの球に当たったかを別に調べる
		//（ダメージでコアが壊れると判定できなくなるので、ダメージより先に調べる）
		HitEffectManager::EnHitType hitType = HitEffectManager::enHitType_Flesh;
		float effectDist = nearestDist;
		float coreDist = 0.0f;
		if (nearest->IntersectCore(m_eyePos, dir, coreDist) && coreDist < wallDist) {
			hitType = HitEffectManager::enHitType_Core;
			effectDist = coreDist;
		}

		//ボスのコアに当てたときは、武器ごとの倍率をかける（スナイパーは高く、ショットガンは低く）
		float rate = nearestPartRate;
		if (nearest->IsCoreExposed()) {
			rate *= WEAPONS[m_weaponNo].coreDamageRate;
		}
		nearest->TakeDamage(WEAPONS[m_weaponNo].damage, rate);
		m_hitEffect.Play(hitType, m_eyePos + dir * effectDist, dir, effectDist);
	}
	else if (isWallHit) {
		//敵に当たらず壁や床に当たったときは、石の火花を出す
		m_hitEffect.Play(HitEffectManager::enHitType_Stone, hitPos, dir, wallDist);
	}

	//４．見た目の弾を、銃口から当たった場所まで飛ばす
	Vector3 end = m_eyePos + dir * nearestDist;
	m_bulletManager.Spawn(m_muzzlePos, end, m_weaponNo);
}

void Player::ChangeWeapon() {
	int old = m_weaponNo;

	if (g_pad[0]->IsTrigger(enButtonRB1)) {
		m_weaponNo = (m_weaponNo + 1) % WEAPON_NUM;
	}
	if (g_pad[0]->IsTrigger(enButtonLB1)) {
		m_weaponNo = (m_weaponNo + WEAPON_NUM - 1) % WEAPON_NUM;
	}

	if (m_weaponNo != old) {
		m_isReloading = false;
		UpdateAmmoText();
	}
}

void Player::StartReload() {
	if (m_isReloading) {
		return;//すでにリロード中
	}
	if (m_ammo[m_weaponNo] >= WEAPONS[m_weaponNo].magazine) {
		return;//マガジンが満タンなら不要
	}
	m_isReloading = true;
	m_reloadTimer = WEAPONS[m_weaponNo].reloadTime;
	PlayGunAnim(enGunAnim_Reload);
	SoundManager::PlaySE(GUN_RELOAD_SE[m_weaponNo]);
	UpdateAmmoText();
}

void Player::PlayGunAnim(EnGunAnim anim) {
	//エンジンは「今と同じアニメ」を流そうとすると何もしないので、
	//連射のたびに撃つアニメを最初からにするため、一度もう片方に切り替えてから流す
	//（補間時間0なので、もう片方のアニメは画面には出ない）
	int other = enGunAnim_Fire;
	if (anim == enGunAnim_Fire) {
		other = enGunAnim_Reload;
	}
	m_gunModel[m_weaponNo].PlayAnimation(other, 0.0f);
	m_gunModel[m_weaponNo].PlayAnimation(anim, 0.0f);
}

void Player::UpdateReload() {
	if (!m_isReloading) {
		//手動リロード（Xbutton）
		if (g_pad[0]->IsTrigger(enButtonX)) {
			StartReload();
		}
		return;
	}

	//リロード中：時間がたったらマガジンを満タンに知る
	m_reloadTimer -= g_gameTime->GetFrameDeltaTime();
	if (m_reloadTimer <= 0.0) {
		m_ammo[m_weaponNo] = WEAPONS[m_weaponNo].magazine;//予備弾は無限
		m_isReloading = false;
		UpdateAmmoText();
	}
}

void Player::UpdateAmmoText() {
	//弾数はPlayerHUDが毎フレーム表示するので、ここでは何もしない（呼んでいる所が多いので関数は残す）
}

void Player::InitHpUI() {
	//ダメージを受けたときの赤い画面（最初は透明）
	m_damageFlash.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_damageFlash.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 0.0f));
	m_damageFlash.Update();

	//倒れたあと画面を暗くする黒（最初は透明）
	m_fadeSprite.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_fadeSprite.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.0f));
	m_fadeSprite.Update();

	UpdateHpUI();
}

void Player::UpdateDash() {
	float dt = g_gameTime->GetFrameDeltaTime();

	//CDを減らす
	if (m_dashCooldown > 0.0f) {
		m_dashCooldown -= dt;
	}

	//ダッシュ中：時間がたったら終わる
	if (m_isDashing) {
		m_dashTimer -= dt;
		if (m_dashTimer <= 0.0f) {
			m_isDashing = false;
		}
		return;
	}

	//ダッシュの開始
	if (g_pad[0]->IsTrigger(enButtonB) && m_dashCooldown <= 0.0f) {
		Vector3 forward(sinf(m_yaw), 0.0f, cosf(m_yaw));
		Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));

		//左スティックの方向へダッシュする
		Vector3 dir = forward * g_pad[0]->GetLStickYF() + right * g_pad[0]->GetLStickXF();
		if (dir.LengthSq() < 0.0001f) {
			dir = forward;//スティックを倒してなければ正面に
		}
		dir.Normalize();

		m_dashDir = dir;
		m_isDashing = true;
		m_dashTimer = DASH_TIME;
		m_dashCooldown = DASH_COOLDOWN;
	}
}

void Player::TakeDamage(int damage) {
	if (IsDown()) {
		return;
	}

	//ダッシュ中と。ダメージ直後の無敵時間
	if (m_isDashing || m_invincibleTimer > 0.0f) {
		return;
	}

	m_hp -= damage;
	if (m_hp < 0) {
		m_hp = 0;
	}
	//倒れた瞬間：倒れる演出を最初から始める
	if (IsDown()) {
		m_downTimer = 0.0f;
		m_downStartPitch = m_pitch;
	}

	m_invincibleTimer = DAMAGE_INVINCIBLE_TIME;
	m_flashAlpha = 0.6f;
	UpdateHpUI();
	m_hud.OnDamaged();//赤いダメージ跡を残す（無敵などでreturnした時は呼ばれない）
}

void Player::Kill() {
	if (IsDown()) {
		return;
	}
	//無敵時間もダッシュも関係なく、体力を0にする
	m_hp = 0;
	m_downTimer = 0.0f;
	m_downStartPitch = m_pitch;
	m_flashAlpha = 0.6f;
	UpdateHpUI();
	m_hud.OnDamaged();
}

void Player::UpdateHpUI() {
	//体力はPlayerHUDが毎フレーム表示するので、ここでは何もしない
}

void Player::InitGunModel() {
	for (int i = 0;i < 3;i++) {
		//撃つ・リロードのアニメを読み込む（どちらも1回だけ流す）
		m_gunAnimClips[i][enGunAnim_Fire].Load(GUN_FIRE_ANIM_PATHS[i]);
		m_gunAnimClips[i][enGunAnim_Fire].SetLoopFlag(false);
		m_gunAnimClips[i][enGunAnim_Reload].Load(GUN_RELOAD_ANIM_PATHS[i]);
		m_gunAnimClips[i][enGunAnim_Reload].SetLoopFlag(false);

		m_gunModel[i].Init(GUN_MODEL_PATHS[i], m_gunAnimClips[i], enGunAnim_Num);
		m_gunModel[i].SetShadowCasterFlag(false);
		m_gunModel[i].SetScale(GUN_SCALE, GUN_SCALE, GUN_SCALE);
	}
}

void Player::UpdateGunModel() {
	float dt = g_gameTime->GetFrameDeltaTime();

	m_recoil -= GUN_RECOIL_RECOVER * dt;
	if (m_recoil < 0.0f) {
		m_recoil = 0.0f;
	}

	Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));
	Vector3 up(-sinf(m_pitch) * sinf(m_yaw), cosf(m_pitch), -sinf(m_pitch) * cosf(m_yaw));

	float forwardOffset = GUN_OFFSET_FORWARD - m_recoil * GUN_RECOIL_DISTANCE;
	Vector3 gunPos = m_eyePos
		+ right * GUN_OFFSET_RIGHT
		+ up * GUN_OFFSET_UP
		+ m_lookDir * forwardOffset;

	Quaternion qYaw;
	qYaw.SetRotationY(m_yaw);
	Quaternion qPitch;
	qPitch.SetRotationX(-m_pitch);
	Quaternion qModel;
	qModel.SetRotationY(Math::DegToRad(GUN_MODEL_YAW_DEG));

	Quaternion qRot;
	qRot.Multiply(qModel, qPitch);
	qRot.Multiply(qRot, qYaw);

	m_gunModel[m_weaponNo].SetPosition(gunPos);
	m_gunModel[m_weaponNo].SetRotation(qRot);
	m_gunModel[m_weaponNo].Update();

	//銃口の位置：銃の位置から、銃の右・上・前の向きに、モデルの中の銃口の位置だけずらす
	const Vector3& muzzle = GUN_MUZZLE_LOCAL[m_weaponNo];
	m_muzzlePos = gunPos
		+ right * (muzzle.x * GUN_SCALE)
		+ up * (muzzle.y * GUN_SCALE)
		+ m_lookDir * (muzzle.z * GUN_SCALE);

	//持っていない銃もUpdateしてアニメを進めておく
	//（進めないと、リロード途中で持ち替えた銃に戻したとき、途中から続きが流れてしまう）
	for (int i = 0;i < 3;i++) {
		if (i != m_weaponNo) {
			m_gunModel[i].Update();
		}
	}

}


void Player::Render(RenderContext& rc) {
	//倒れている間は照準・HUD・銃を消して、倒れる演出だけを見せる
	//撮影でUIを消しているときも出さない（GameSetting.h）
	if (!IsDown() && IS_SHOW_GAME_UI) {
		m_crosshair.Draw(rc);
		m_hud.Render(rc);
	}

	//赤い画面はHUDのあとに描く（あとに描いたものが上に重なる）
	m_damageFlash.Draw(rc);

	m_bulletManager.Render(rc);
	m_hitEffect.Render(rc);

	if (!IsDown()) {
		m_gunModel[m_weaponNo].Draw(rc);
		m_muzzleFlash.Render(rc);
	}

	//黒は一番最後に描いて、全部の上にかぶせる
	m_fadeSprite.Draw(rc);

}