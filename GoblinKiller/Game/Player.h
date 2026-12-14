#pragma once
#include "BulletManager.h"
#include "PlayerHUD.h"
#include "HitEffectManager.h"
#include "MuzzleFlash.h"
class Player : public IGameObject
{
public:
	Player() {};
	~Player() {};

	bool Start()override;
	void Update()override;

	const Vector3& GetPosition() const { return m_position; }
	const Vector3& GetLoosDirection() const { return m_lookDir; }

	void Render(RenderContext& rc)override;

	void TakeDamage(int damage);
	void Kill();//無敵時間やダッシュ中でも、必ず倒れる（ボスの自爆）
	bool IsDown()const { return m_hp <= 0; }
	int GetHp()const { return m_hp; }
	bool IsGameOverReady()const;//倒れる演出が終わって、ゲームオーバー画面に移ってよいか

private:
	void Look();
	void Move();
	void UpdateCamera();
	void UpdateDownCamera();//倒れたときのカメラ（ひざをつく→横に倒れる）

	void Fire();//射撃

	void ChangeWeapon();//武器の切り替え
	void FireRay(const Vector3& dir);//１本のレイを撃つ

	void UpdateReload();
	void StartReload();
	void UpdateAmmoText();

	void UpdateDash();//ダッシュの更新
	void UpdateHpUI();//体力バーの更新

	void InitHpUI();

	void InitGunModel();
	void UpdateGunModel();

	//銃のアニメの番号
	enum EnGunAnim {
		enGunAnim_Fire,//撃つ
		enGunAnim_Reload,//リロード
		enGunAnim_Num
	};
	void PlayGunAnim(EnGunAnim anim);//今持っている銃のアニメを最初から流す

private:
	CharacterController m_charaCon;//キャラコン
	Vector3 m_position = Vector3::Zero;//足元の位置
	Vector3 m_moveSpeed = Vector3::Zero;//移動速度
	Vector3 m_lookDir = Vector3::AxisZ;//視線の向き
	float m_yaw = 0.0f;//左右の角度
	float m_pitch = 0.0f;//上下の角度

	SpriteRender m_crosshair;//標準
	Vector3 m_eyePos = Vector3::Zero;//目の位置
	float m_fireTimer = 0.0f;//次に打てるまでの時間

	int m_weaponNo = 0;//今持っている武器の番号
	FontRender m_weaponText;//武器名の表示

	BulletManager m_bulletManager;//オブジェクトプール用
	HitEffectManager m_hitEffect;//弾が当たった場所のエフェクト
	MuzzleFlash m_muzzleFlash;//銃口の光と煙・火花
	Vector3 m_muzzlePos = Vector3::Zero;//今持っている銃の銃口の位置（銃を動かすたびに計算する）

	int m_ammo[3] = { 0,0,0 };//武器ごとの残弾（武器の数と同じ３つ）
	bool m_isReloading = false;//リロード中かの判定
	float m_reloadTimer = 0.0f;//リロードの残り時間
	FontRender m_ammoText;//弾数の表示

	int m_hp = 100;
	float m_invincibleTimer = 0.0f;
	float m_flashAlpha = 0.0f;

	bool m_isDashing = false;//ダッシュ中かの判定
	float m_dashTimer = 0.0f;//ダッシュの残り時間
	float m_dashCooldown = 0.0f;//ダッシュCD
	Vector3 m_dashDir = Vector3::AxisZ;//ダッシュ方向

	SpriteRender m_hpBarBack;
	SpriteRender m_hpBar;
	SpriteRender m_dashBar;
	SpriteRender m_damageFlash;
	FontRender m_hpText;

	float m_downTimer = 0.0f;//倒れてからの時間
	float m_downStartPitch = 0.0f;//倒れた瞬間の上下の角度
	SpriteRender m_fadeSprite;//倒れたあと画面を暗くする黒い画像

	//銃のモデル
	/*ModelRender m_Rifle;
	ModelRender m_ShotGun;
	ModelRender m_Sniper;*/

	ModelRender m_gunModel[3];
	AnimationClip m_gunAnimClips[3][enGunAnim_Num];//銃ごとの撃つ・リロードのアニメ
	float m_recoil = 0.0f;

	PlayerHUD m_hud;//HPと武器のUI
};

