#include "stdafx.h"
#include "Player.h"
#include "Enemy.h"

namespace {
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
	};

	const int WEAPON_NUM = 3;
	const WeaponData WEAPONS[WEAPON_NUM] = {
		{L"RIFLE",0.10f,9,1,0.01f,30,1.5f,1500.0f},
		{L"SHOTGUN",0.80f,9,8,0.08f,6,2.5f,800.0f},
		{L"SNIPER",1.50f,100,1,0.00f,5,2.0f,8000.0f},
	};

	//-1.0~1.0のランダムな値
	float RandomSigned() {
		return(static_cast<float>(rand()) / RAND_MAX) * 2.0f - 1.0f;
	}


	//銃のモデル
	const float GUN_OFFSET_RIGHT = 20.0f;//視線から見て右へのずれ
	const float GUN_OFFSET_UP = -25.0f;//視線から見て下へのずれ
	const float GUN_OFFSET_FORWARD = 50.0f;//視線から見て前へのずれ
	//const float GUN_SCALE = 2.5f;//銃の大きさ
	//const float GUN_MODEL_YAW_DEG = -90.0f;//モデルの向きの修正
	const float GUN_SCALE = 0.7f;//銃の大きさ（新モデルはスケール1で長さ約110〜160あるので小さくする）
	const float GUN_MODEL_YAW_DEG = 0.0f;//モデルの向きの修正（新モデルは最初から銃口が+Zを向いているので回さない）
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
	const float DASH_COOLDOWN = 0.8f;//ダッシュのCD

	//UIの位置と大きさ
	const float HP_BAR_LEFT_X = -600.0f;
	const float HP_BAR_Y = -290.0f;
	const float HP_BAR_W = 300.0f;
	const float HP_BAR_H = 20.0f;
	const float DASH_BAR_Y = -320.0f;
	const float DASH_BAR_H = 10.0f;
}



bool Player::Start() {
	//Player
	m_position = Vector3(0.0f, 0.0f, 0.0f);

	//キャラコンの初期化
	m_charaCon.Init(25.0f, 120.0f, m_position);

	//近いものが見切れないように近平面を小さくする
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);

	//初期体力の代入
	m_hp = PLAYER_MAX_HP;
	InitHpUI();


	//Gun
	m_crosshair.Init("Assets/sprite/maruten.dds", 64.0f, 64.0f);
	m_crosshair.SetPosition(Vector3(0.0f, 0.0f, 0.0f));
	m_crosshair.Update();

	m_hitText.SetText(L"HIT");
	m_hitText.SetPosition(40.0f, -30.0f, 0.0f);
	m_hitText.SetColor(1.0f, 0.2f, 0.2f, 1.0f);


	//古いUI（PlayerHUDに置き換え）
	//m_weaponText.SetText(WEAPONS[m_weaponNo].name);
	//m_weaponText.SetPosition(300.0f, -300.0f, 0.0f);

	m_bulletManager.Init();

	InitGunModel();

	//すべての武器をマガジン満タンで始める
	for (int i = 0;i < WEAPON_NUM;i++) {
		m_ammo[i] = WEAPONS[i].magazine;
	}

	//m_ammoText.SetPosition(300.0f, -340.0f, 0.0f);//武器名の下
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
	//体力が０ならここから先はなし
	if (IsDown()) {
		return;
	}

	/*if (g_pad[0]->IsTrigger(enButtonY)) {
		TakeDamage(20);
	}*/

	//順番が大事:向きを決める->その向きで移動->最後にカメラへ反映
	Look();
	UpdateDash();

	//古いダッシュバー（PlayerHUDに置き換え）
	/*float dashRate = 1.0f - m_dashCooldown / DASH_COOLDOWN;
	if (dashRate < 0.0f) {
		dashRate = 0.0f;
	}
	m_dashBar.SetScale(Vector3(dashRate, 1.0f, 1.0f));
	m_dashBar.Update();*/

	Move();
	UpdateCamera();

	UpdateGunModel();

	ChangeWeapon();
	UpdateReload();

	//Gun
	m_fireTimer -= dt;
	m_hitTimer -= dt;

	//右トリガーを押している間、一定間隔で撃つ
	if (g_pad[0]->IsPress(enButtonRB2) && m_fireTimer <= 0.0f && !m_isReloading) {
		if (m_ammo[m_weaponNo] > 0) {
			Fire();
			PlayGunAnim(enGunAnim_Fire);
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
		
		/*Fire();
		m_fireTimer = WEAPONS[m_weaponNo].fireInterval;*/
		//m_fireTimer = FIRE_INTERVAL;
	}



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


	//m_yaw += g_pad[0]->GetRStickXF() * LOOK_SPEED * dt;
	//m_pitch += g_pad[0]->GetRStickYF() * LOOK_SPEED * dt;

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

}

void Player::FireRay(const Vector3& dir) {
	//１．壁・床までの距離を調べる
	float wallDist = WEAPONS[m_weaponNo].range;
	Vector3 rayStart = m_eyePos + dir * RAY_OFFSET;
	Vector3 rayEnd = m_eyePos + dir * wallDist;
	Vector3 hitPos;
	if (PhysicsWorld::GetInstance()->RayTest(rayStart, rayEnd, hitPos)) {
		wallDist = (hitPos - m_eyePos).Length();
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
		//nearest->TakeDamage(FIRE_DAMAGE);

		nearest->TakeDamage(WEAPONS[m_weaponNo].damage,nearestPartRate);
		m_hitTimer = 0.2f;
	}

	//４．見た目の玉を飛ばす
	//Vector3 end = m_eyePos + dir * nearestDist;

	//重工の位置：目から少し右・下・前にずらす
	/*Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));
	Vector3 muzzle = m_eyePos + right * 15.0f + Vector3(0.0f, -12.0f, 0.0f) + m_lookDir * 40.0f;*/

	Vector3 end = m_eyePos + dir * nearestDist;
	Vector3 right(cosf(m_yaw), 0.0f, -sinf(m_yaw));
	Vector3 muzzle = m_eyePos + right * 15.0f + Vector3(0.0f, -12.0f, 0.0f) + m_lookDir * 40.0f;

	m_bulletManager.Spawn(muzzle, end);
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
		//m_weaponText.SetText(WEAPONS[m_weaponNo].name);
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
	//古い弾数表示（PlayerHUDが毎フレーム表示するので中身は止めておく。呼んでいる所が多いので関数は残す）
	/*wchar_t text[64];
	if (m_isReloading) {
		swprintf_s(text, L"RELOADING...");
	}
	else {
		swprintf_s(text, L"%d/%d", m_ammo[m_weaponNo], WEAPONS[m_weaponNo].magazine);
	}
	m_ammoText.SetText(text);*/
}

void Player::InitHpUI() {
	//古い体力バー（PlayerHUDに置き換え）
	/*m_hpBarBack.Init("Assets/sprite/hpbar.dds", HP_BAR_W, HP_BAR_H);
	m_hpBarBack.SetPivot(Vector2(0.0f, 0.5f));//左端を基準にする
	m_hpBarBack.SetPosition(Vector3(HP_BAR_LEFT_X, HP_BAR_Y, 0.0f));
	m_hpBarBack.SetMulColor(Vector4(0.2f, 0.2f, 0.2f, 1.0f));//色の設定
	m_hpBarBack.Update();

	m_hpBar.Init("Assets/sprite/hpbar.dds", HP_BAR_W, HP_BAR_H);
	m_hpBar.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBar.SetPosition(Vector3(HP_BAR_LEFT_X, HP_BAR_Y, 0.0f));
	m_hpBar.SetMulColor(Vector4(0.2f, 0.9f, 0.3f, 1.0f));
	m_hpBar.Update();

	m_dashBar.Init("Assets/sprite/hpbar.dds", HP_BAR_W, DASH_BAR_H);
	m_dashBar.SetPivot(Vector2(0.0f, 0.5f));
	m_dashBar.SetPosition(Vector3(HP_BAR_LEFT_X, DASH_BAR_Y, 0.0f));
	m_dashBar.SetMulColor(Vector4(0.3f, 0.7f, 1.0f, 1.0f));
	m_dashBar.Update();

	m_hpText.SetPosition(HP_BAR_LEFT_X, HP_BAR_Y + 30.0f, 0.0f);
	m_hpText.SetPivot(0.0f, 0.5f);*/

	m_damageFlash.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_damageFlash.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 0.0f));
	m_damageFlash.Update();

	m_gameOverText.SetText(L"GAME OVER");
	//文字は左上が基準なので、幅の半分だけ左にずらして中央にする（幅203×拡大2）
	m_gameOverText.SetPosition(-203.0f, 87.0f, 0.0f);
	m_gameOverText.SetScale(2.0f);
	m_gameOverText.SetColor(1.0f, 0.1f, 0.1f, 1.0f);

	m_retryText.SetText(L"A : RETRY   B : TITLE");
	m_retryText.SetPosition(-233.0f, -31.0f, 0.0f);//幅467、高さ37
	m_retryText.SetColor(1.0f, 1.0f, 1.0f, 1.0f);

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

	m_invincibleTimer = DAMAGE_INVINCIBLE_TIME;
	m_flashAlpha = 0.6f;
	UpdateHpUI();
	m_hud.OnDamaged();//赤いダメージ跡を残す（無敵などでreturnした時は呼ばれない）
}

void Player::UpdateHpUI() {
	//古い体力バー（PlayerHUDが毎フレーム表示するので中身は止めておく）
	/*float rate = static_cast<float>(m_hp) / static_cast<float>(PLAYER_MAX_HP);
	m_hpBar.SetScale(Vector3(rate, 1.0f, 1.0f));
	m_hpBar.Update();

	wchar_t text[32];
	swprintf_s(text, L"HP%d/%d", m_hp, PLAYER_MAX_HP);
	m_hpText.SetText(text);*/
}

void Player::InitGunModel() {
	for (int i = 0;i < 3;i++) {
		//撃つ・リロードのアニメを読み込む（どちらも1回だけ流す）
		m_gunAnimClips[i][enGunAnim_Fire].Load(GUN_FIRE_ANIM_PATHS[i]);
		m_gunAnimClips[i][enGunAnim_Fire].SetLoopFlag(false);
		m_gunAnimClips[i][enGunAnim_Reload].Load(GUN_RELOAD_ANIM_PATHS[i]);
		m_gunAnimClips[i][enGunAnim_Reload].SetLoopFlag(false);

		//m_gunModel[i].Init(GUN_MODEL_PATHS[i]);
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

	//持っていない銃もUpdateしてアニメを進めておく
	//（進めないと、リロード途中で持ち替えた銃に戻したとき、途中から続きが流れてしまう）
	for (int i = 0;i < 3;i++) {
		if (i != m_weaponNo) {
			m_gunModel[i].Update();
		}
	}

}


void Player::Render(RenderContext& rc) {
	//m_damageFlash.Draw(rc);//HUDの上に重ねたいので、HUDのあとに移動
	m_crosshair.Draw(rc);
	//m_weaponText.Draw(rc);
	//m_ammoText.Draw(rc);
	if (m_hitTimer > 0.0f) {
		m_hitText.Draw(rc);
	}

	//体力とダッシュ（古いUI。PlayerHUDに置き換え）
	//m_hpBarBack.Draw(rc);
	//m_hpBar.Draw(rc);
	//m_dashBar.Draw(rc);
	//m_hpText.Draw(rc);
	m_hud.Render(rc);

	//赤い画面はHUDのあとに描く（あとに描いたものが上に重なる）
	//→ゲームオーバーの薄い赤がHUDの上にかかり、その上に文字が出る
	m_damageFlash.Draw(rc);

	if (IsDown()) {
		m_gameOverText.Draw(rc);
		m_retryText.Draw(rc);
	}

	m_bulletManager.Render(rc);

	if (!IsDown()) {
		m_gunModel[m_weaponNo].Draw(rc);
	}
	
}