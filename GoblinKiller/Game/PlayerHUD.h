#pragma once
class PlayerHUD
{
public:
	void Init();
	void Update(int hp, int maxHp, float dashRatio, int weaponNo, int ammo, int magazine, bool reload);
	void OnDamaged();
	void Render(RenderContext& rc);

private:
	void UpdateWeaponLayout(int weaponNo);//武器が変わったときに、アイコンと名前を並べ直す
	void UpdateAmmo(int ammo, int magazine, bool reload);//残弾の表示

private:
	SpriteRender m_hpPanel;
	SpriteRender m_hpTrail;
	SpriteRender m_hpFillNormal;
	SpriteRender m_hpFillLow;
	SpriteRender m_dashBar;
	FontRender m_hpText;
	FontRender m_hpMaxText;

	bool m_isLowHp = false;

	float m_trailRate = 1.0f;
	float m_trailWaitTimer = 0.0f;

	//武器パネル
	static const int HUD_WEAPON_NUM = 3;
	SpriteRender m_weaponPanel;
	SpriteRender m_weaponIcons[HUD_WEAPON_NUM];//武器ごとに1つ（役割に合わせて位置を変える）
	FontRender m_weaponNames[HUD_WEAPON_NUM];
	FontRender m_ammoText;//残弾
	FontRender m_magText;//「/ 30」
	int m_currentWeaponNo = -1;//-1にしておくと、最初のフレームで必ず並べ直す
};

