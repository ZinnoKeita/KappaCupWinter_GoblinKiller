#include "stdafx.h"
#include "PlayerHUD.h"

namespace {
	//HPパネルの大きさ（READMEの等倍=1.0。この1つを変えると、パネルの中身も全部一緒に大きさが変わる）
	const float HP_HUD_SCALE = 1.0f;

	const float HP_PANEL_W = 640.0f * HP_HUD_SCALE;
	const float HP_PANEL_H = 110.0f * HP_HUD_SCALE;
	const float HP_PANEL_X = -960.0f;
	const float HP_PANEL_Y = -540.0f + HP_PANEL_H;//左下（パネルの下端を画面の下端に合わせる）

	//バー（READMEの (78, 30) 幅500 高さ26）
	const float HP_BAR_X = HP_PANEL_X + 78.0f * HP_HUD_SCALE;
	const float HP_BAR_Y = HP_PANEL_Y - 30.0f * HP_HUD_SCALE;
	const float HP_BAR_W = 500.0f * HP_HUD_SCALE;
	const float HP_BAR_H = 26.0f * HP_HUD_SCALE;

	//文字（拡大率 = READMEのpx ÷ 45 × 大きさ、上端 = READMEのy − 0.8 × px）
	const float HP_TEXT_SCALE = 30.0f / 45.0f * HP_HUD_SCALE;//HPの数字（30px）
	const float HP_MAX_TEXT_SCALE = 20.0f / 45.0f * HP_HUD_SCALE;//「/100」（20px）
	const float WEAPON_PANEL_X = 480.0f;
	const float WEAPON_PANEL_Y = -360.0f;

	const float LOW_HP_RATE = 0.25f;     
	const float HP_TEXT_RIGHT_X = HP_PANEL_X + 532.0f * HP_HUD_SCALE;//HPの数字の右端
	const float HP_TEXT_Y = HP_PANEL_Y - 70.0f * HP_HUD_SCALE;       //HPの数字の上端
	const float HP_MAX_TEXT_X = HP_PANEL_X + 540.0f * HP_HUD_SCALE;  //「/100」の左端
	const float HP_MAX_TEXT_Y = HP_PANEL_Y - 78.0f * HP_HUD_SCALE;   //「/100」の上端
	const float DIGIT_WIDTH = 22.0f;

	const float TRAIL_WAIT_TIME = 0.5f;
	const float TRAIL_SHRINK_SPEED = 0.5f;

	//武器パネル（番号はPlayerのWEAPONSと同じ順番：0ライフル 1ショットガン 2スナイパー）
	const char* WEAPON_ICON_PATHS[] = {
		"Assets/sprite/weapon_parts/icon_assault.dds",
		"Assets/sprite/weapon_parts/icon_shotgun.dds",
		"Assets/sprite/weapon_parts/icon_sniper.dds",
	};
	const wchar_t* WEAPON_NAMES[] = { L"RIFLE", L"SHOTGUN", L"SNIPER" };
	const float WEAPON_NAME_WIDTHS[] = { 115.0f, 158.0f, 137.0f };//拡大1.0のときの文字の幅

	const float ICON_W = 225.0f;
	const float ICON_H = 75.0f;
	const float SUB_ICON_SCALE = 0.36f;//左右の小さいアイコン
	const Vector4 SUB_COLOR = { 1.0f, 1.0f, 1.0f, 0.55f };
	const Vector4 MAIN_NAME_COLOR = { 1.0f, 0.76f, 0.1f, 1.0f };

	//今の武器
	const Vector3 MAIN_ICON_POS = { 502.5f, -424.5f, 0.0f };
	const Vector3 MAIN_NAME_POS = { 510.0f, -511.0f, 0.0f };
	const float MAIN_NAME_SCALE = 0.43f;
	//L側（1つ前）
	const Vector3 PREV_ICON_POS = { 565.5f, -375.0f, 0.0f };
	const Vector3 PREV_NAME_POS = { 652.5f, -384.0f, 0.0f };
	//R側（1つ後）。名前は右揃えなので、xは右端
	const Vector3 NEXT_ICON_POS = { 813.0f, -375.0f, 0.0f };
	const float NEXT_NAME_RIGHT_X = 805.5f;
	const float NEXT_NAME_Y = -384.0f;
	const float SUB_NAME_SCALE = 0.25f;

	//残弾
	const float AMMO_RIGHT_X = 870.0f;
	const float AMMO_Y = -453.0f;
	const float AMMO_SCALE = 1.87f;
	const float AMMO_LOW_RATE = 0.25f;//マガジンのこれ以下で赤くする
	const Vector4 AMMO_LOW_COLOR = { 0.9f, 0.22f, 0.21f, 1.0f };
	const float RELOAD_SCALE = 0.9f;
	const float RELOAD_WIDTH = 137.0f;//「RELOAD」の幅（拡大1.0）
	const float RELOAD_Y = -470.0f;
	const Vector3 MAG_POS = { 877.5f, -495.0f, 0.0f };
	const float MAG_SCALE = 0.67f;
}

void PlayerHUD::Init() {
	m_hpPanel.Init("Assets/sprite/hp_parts/hp_panel_base.dds", HP_PANEL_W, HP_PANEL_H);
	m_hpPanel.SetPosition(Vector3(HP_PANEL_X, HP_PANEL_Y, 0));
	m_hpPanel.SetPivot(Vector2(0, 1));
	
	m_hpTrail.Init("Assets/sprite/hp_parts/hp_fill_damage_trail.dds", HP_BAR_W, HP_BAR_H);
	m_hpTrail.SetPosition(Vector3(HP_BAR_X, HP_BAR_Y, 0));
	m_hpTrail.SetPivot(Vector2(0, 1));

	m_hpFillNormal.Init("Assets/sprite/hp_parts/hp_fill_normal.dds", HP_BAR_W, HP_BAR_H);
	m_hpFillNormal.SetPosition(Vector3(HP_BAR_X, HP_BAR_Y, 0));
	m_hpFillNormal.SetPivot(Vector2(0, 1));

	m_hpFillLow.Init("Assets/sprite/hp_parts/hp_fill_low.dds", HP_BAR_W, HP_BAR_H);
	m_hpFillLow.SetPosition(Vector3(HP_BAR_X, HP_BAR_Y, 0));
	m_hpFillLow.SetPivot(Vector2(0, 1));

	m_dashBar.Init("Assets/sprite/hpbar.dds", 195.0f, 6.0f);
	m_dashBar.SetPosition(Vector3(-901.5f, 490.5f, 0));
	m_dashBar.SetPivot(Vector2(0, 1));
	m_dashBar.SetMulColor(Vector4(0.3f, 0.7f, 1.0f, 1.0f));

	m_hpText.SetScale(HP_TEXT_SCALE);
	m_hpText.SetPosition(Vector3(HP_TEXT_RIGHT_X, HP_TEXT_Y, 0));

	m_hpMaxText.SetText(L"/100");
	m_hpMaxText.SetScale(HP_MAX_TEXT_SCALE);
	m_hpMaxText.SetPosition(Vector3(HP_MAX_TEXT_X, HP_MAX_TEXT_Y, 0));
	m_hpMaxText.SetColor(1, 1, 1, 0.55);

	//武器パネル
	m_weaponPanel.Init("Assets/sprite/weapon_parts/panel_base.dds", 480.0f, 180.0f);
	m_weaponPanel.SetPosition(Vector3(WEAPON_PANEL_X, WEAPON_PANEL_Y, 0.0f));
	m_weaponPanel.SetPivot(Vector2(0.0f, 1.0f));
	m_weaponPanel.Update();

	for (int i = 0; i < HUD_WEAPON_NUM; i++) {
		m_weaponIcons[i].Init(WEAPON_ICON_PATHS[i], ICON_W, ICON_H);
		m_weaponIcons[i].SetPivot(Vector2(0.0f, 1.0f));
		m_weaponNames[i].SetText(WEAPON_NAMES[i]);
	}

	m_ammoText.SetScale(AMMO_SCALE);
	m_magText.SetPosition(MAG_POS);
	m_magText.SetScale(MAG_SCALE);
	m_magText.SetColor(SUB_COLOR);
}

void PlayerHUD::Update(int hp, int maxHp, float dashRatio, int weaponNo, int ammo, int magazine, bool reload) {
	
	float hpRate = 0.0f;
	if (maxHp > 0) {
		hpRate = static_cast<float>(hp) / static_cast<float>(maxHp);
	}
	if (hpRate < 0.0f) { hpRate = 0.0f; }
	if (hpRate > 1.0f) { hpRate = 1.0f; }

	
	m_hpFillNormal.SetScale(Vector3(hpRate, 1.0f, 1.0f));
	m_hpFillLow.SetScale(Vector3(hpRate, 1.0f, 1.0f));

	
	m_isLowHp = (hpRate <= LOW_HP_RATE);


	float dt = g_gameTime->GetFrameDeltaTime();
	if (m_trailWaitTimer > 0.0f) {
		m_trailWaitTimer -= dt;
	}
	else {
		m_trailRate -= TRAIL_SHRINK_SPEED * dt;
	}

	if (hpRate >= m_trailRate) {
		m_trailRate = hpRate;
	}

	m_hpTrail.SetScale(Vector3(m_trailRate, 1.0f, 1.0f));

	
	if (dashRatio < 0.0f) { dashRatio = 0.0f; }
	if (dashRatio > 1.0f) { dashRatio = 1.0f; }
	m_dashBar.SetScale(Vector3(dashRatio, 1.0f, 1.0f));

	wchar_t text[16];
	swprintf_s(text, L"%d", hp);
	int digits = static_cast<int>(wcslen(text));
	float textX = HP_TEXT_RIGHT_X - digits * DIGIT_WIDTH * HP_TEXT_SCALE;
	m_hpText.SetText(text);
	m_hpText.SetPosition(Vector3(textX, HP_TEXT_Y, 0.0f));

	
	m_hpPanel.Update();
	m_hpTrail.Update();
	m_hpFillNormal.Update();
	m_hpFillLow.Update();
	m_dashBar.Update();

	//武器パネル：武器が変わったときだけ並べ直す
	if (weaponNo != m_currentWeaponNo) {
		UpdateWeaponLayout(weaponNo);
		m_currentWeaponNo = weaponNo;
	}
	UpdateAmmo(ammo, magazine, reload);
}

void PlayerHUD::UpdateWeaponLayout(int weaponNo) {
	//今・L側（1つ前）・R側（1つ後）は、いつも3つとも違う武器になる
	int prevNo = (weaponNo + HUD_WEAPON_NUM - 1) % HUD_WEAPON_NUM;
	int nextNo = (weaponNo + 1) % HUD_WEAPON_NUM;

	//今の武器：大きく・白・名前は黄色
	m_weaponIcons[weaponNo].SetPosition(MAIN_ICON_POS);
	m_weaponIcons[weaponNo].SetScale(Vector3(1.0f, 1.0f, 1.0f));
	m_weaponIcons[weaponNo].SetMulColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	m_weaponNames[weaponNo].SetPosition(MAIN_NAME_POS);
	m_weaponNames[weaponNo].SetScale(MAIN_NAME_SCALE);
	m_weaponNames[weaponNo].SetColor(MAIN_NAME_COLOR);

	//L側：小さく・半透明・名前は左揃え
	m_weaponIcons[prevNo].SetPosition(PREV_ICON_POS);
	m_weaponIcons[prevNo].SetScale(Vector3(SUB_ICON_SCALE, SUB_ICON_SCALE, 1.0f));
	m_weaponIcons[prevNo].SetMulColor(SUB_COLOR);
	m_weaponNames[prevNo].SetPosition(PREV_NAME_POS);
	m_weaponNames[prevNo].SetScale(SUB_NAME_SCALE);
	m_weaponNames[prevNo].SetColor(SUB_COLOR);

	//R側：小さく・半透明・名前は右揃え（右端から文字の幅だけ左に置く）
	m_weaponIcons[nextNo].SetPosition(NEXT_ICON_POS);
	m_weaponIcons[nextNo].SetScale(Vector3(SUB_ICON_SCALE, SUB_ICON_SCALE, 1.0f));
	m_weaponIcons[nextNo].SetMulColor(SUB_COLOR);
	float nameX = NEXT_NAME_RIGHT_X - WEAPON_NAME_WIDTHS[nextNo] * SUB_NAME_SCALE;
	m_weaponNames[nextNo].SetPosition(Vector3(nameX, NEXT_NAME_Y, 0.0f));
	m_weaponNames[nextNo].SetScale(SUB_NAME_SCALE);
	m_weaponNames[nextNo].SetColor(SUB_COLOR);

	for (int i = 0; i < HUD_WEAPON_NUM; i++) {
		m_weaponIcons[i].Update();
	}
}

void PlayerHUD::UpdateAmmo(int ammo, int magazine, bool reload) {
	wchar_t text[32];

	if (reload) {
		//リロード中は数字の代わりに「RELOAD」を小さめに出す
		swprintf_s(text, L"RELOAD");
		m_ammoText.SetText(text);
		m_ammoText.SetScale(RELOAD_SCALE);
		m_ammoText.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
		m_ammoText.SetPosition(Vector3(AMMO_RIGHT_X - RELOAD_WIDTH * RELOAD_SCALE, RELOAD_Y, 0.0f));
	}
	else {
		//残弾（右揃え：桁数×1文字の幅だけ、右端から左に置く）
		swprintf_s(text, L"%d", ammo);
		int digits = static_cast<int>(wcslen(text));
		m_ammoText.SetText(text);
		m_ammoText.SetScale(AMMO_SCALE);
		m_ammoText.SetPosition(Vector3(AMMO_RIGHT_X - digits * DIGIT_WIDTH * AMMO_SCALE, AMMO_Y, 0.0f));

		//残りが少ないときは赤
		if (ammo <= magazine * AMMO_LOW_RATE) {
			m_ammoText.SetColor(AMMO_LOW_COLOR);
		}
		else {
			m_ammoText.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
		}
	}

	swprintf_s(text, L"/ %d", magazine);
	m_magText.SetText(text);
}

void PlayerHUD::OnDamaged() {
	m_trailWaitTimer = TRAIL_WAIT_TIME;
}

void PlayerHUD::Render(RenderContext& rc) {
	m_hpPanel.Draw(rc);
	m_hpTrail.Draw(rc);
	if (m_isLowHp) {
		m_hpFillLow.Draw(rc);
	}
	else {
		m_hpFillNormal.Draw(rc);
	}
	//m_dashBar.Draw(rc);//ダッシュのクールタイムは表示しない
	m_hpText.Draw(rc);
	m_hpMaxText.Draw(rc);

	//武器パネル
	m_weaponPanel.Draw(rc);
	for (int i = 0; i < HUD_WEAPON_NUM; i++) {
		m_weaponIcons[i].Draw(rc);
		m_weaponNames[i].Draw(rc);
	}
	m_ammoText.Draw(rc);
	m_magText.Draw(rc);
}