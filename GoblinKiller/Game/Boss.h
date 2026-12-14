#pragma once
#include "Enemy.h"
#include "BossSkill.h"
#include "StaffChargeEffect.h"
#include "SoundManager.h"
#include "EffectModel.h"
#include <vector>
#include <memory>

class Boss:public Enemy
{
public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc)override;
	Player* GetPlayer() const { return m_player; }

	//体力が0になっても、コアを壊すまでは倒されていない
	bool IsDefeated() const override { return m_phase == enPhase_CoreBroken; }
	bool IsCoreExposed() const override { return m_phase == enPhase_Core; }
	//体力の残りの割合（1.0で満タン、0.0で空。BGMを小さくしていくのに使う）
	float GetHpRate() const { return static_cast<float>(m_hp) / static_cast<float>(m_maxHp); }
	//技のダメージ（最後のあがき中は倍率をかける）
	int CalcSkillDamage(int baseDamage) const;
	//コアが出ている間は、コアにしか弾が当たらない
	bool IntersectRay(const Vector3& origin, const Vector3& dir,
		float& dist, float& partRate)const override;
	//コアの球にレイが当たるか（戦闘中でも判定する。自爆した後・壊れた後は当たらない）
	bool IntersectCore(const Vector3& origin, const Vector3& dir, float& dist)const override;

	enum EnBossAnim {
		enBossAnim_Idle,
		enBossAnim_Walk,
		enBossAnim_Cast,      //杖を振り下ろす（技を撃つ瞬間）
		enBossAnim_Charge,    //溜め（杖を振り上げる）。終わったら自動で溜めループにつながる
		enBossAnim_ChargeLoop,//溜めループ（杖を振り上げたまま）
		enBossAnim_Death,     //倒れる（コアを壊されたとき。最後の形で止まる）
		enBossAnim_Num
	};
	void PlayBossAnim(EnBossAnim anim);
	//同じアニメーションが流れていても、最初から流し直す（1発ごとに杖を振り下ろすため）
	void RestartBossAnim(EnBossAnim anim);
	//振り下ろしアニメーションを最初から流して、杖を振り下ろしきるまでの時間
	//（boss_cast.tkaは0.2秒まで振り上げたまま、0.2〜0.4秒で振り下ろす）
	static constexpr float CAST_SWING_TIME = 0.35f;
	//撃った後、振り下ろしを少し見せてから、次の1発のために杖を振り上げ直すまでの時間
	static constexpr float SWING_FOLLOW_TIME = 0.25f;

	//技（突進）からボスを動かす。yも含めた速度で動かす（波に乗って浮くため）
	void MoveBySkill(const Vector3& velocity);
	//柱や岩などの障害物はすり抜けて動かす（闘技場の壁からは出ない）。壁に当たったらtrueを返す
	bool MoveThroughObstacles(const Vector3& velocity);
	//障害物に重なっているか（すり抜けた後、障害物の中で止まらないようにするため）
	bool IsOverlappingObstacle() const;
	//障害物に重なっていたら、横に押し出す
	void PushOutOfObstacles();
	bool IsOnGround() const { return m_charaCon.IsOnGround(); }
	float GetColliderRadius() const { return m_colliderRadius; }
	const Quaternion& GetRotation() const { return m_rotation; }
	//杖の先（光っている玉）のワールド座標。アニメーションで杖が動くと一緒に動く
	Vector3 GetStaffTipPosition() const;

	//胸のコアを光らせる明かりの準備と、置く場所の計算（タイトルのボスでも使う）
	//エンジンのモデルは自分で光れないので、コアのすぐ前に紫の明かりを置いて光っているように見せる
	static void InitCoreLight(PointLight& light);
	static Vector3 CalcCoreLightPosition(const ModelRender& bodyModel, const Quaternion& rotation);
	//コアの中心のワールド座標（弾の当たり判定と、爆発の場所に使う）
	Vector3 GetCorePosition() const;
	//杖の先に光を集めるエフェクト（技を撃つ前に呼ぶ。撃った瞬間にStopする）
	void StartStaffCharge(const Vector3& color, float chargeTime);
	void StopStaffCharge();//光と溜めの音を止める（技の最後の1発や、技が終わったとき）
	//溜めの音だけ止める（何発も撃つ技で、撃った瞬間に呼ぶ。光はすぐ次の1発のために集め直す）
	//溜めの音は、杖を振り上げたとき（溜め・溜めループのアニメーション）にまた鳴り始める
	void StopChargeSE();
protected:
	void InitStatus()override;
	void InitModel()override;
	void UpdateAI()override;

	void OnDamaged(int finalDamage, float partRate)override;
	void OnDefeated()override;

	void OnSpawn() override;
	

private:
	void InitHpUI();

	void UpdateSkill(float distance);
	void UpdateMove(const Vector3& toPlayerDir, float distance);
	//歩く（雑魚敵は無視して通り抜ける。柱や岩はよけて、闘技場の壁からは出ない）
	void MoveOnGround(const Vector3& velocity);
	//キャラコンを使わずに位置を変えたとき、当たり判定の体（剛体）も同じ場所に動かす
	void SyncRigidBody();

	//モデルのファイルの中の点を、今のアニメーションの胸の位置（ワールド座標）に直す
	static Vector3 CalcChestPoint(const ModelRender& bodyModel, const Quaternion& rotation, const Vector3& modelPos);

	//戦いの段階
	enum EnPhase {
		enPhase_Battle,      //ふつうの戦い
		enPhase_Core,        //体力が0になってコアが出ている（時間内に壊さないと自爆）
		enPhase_SelfDestruct,//自爆の溜め
		enPhase_Exploded,    //自爆した（ボスは消える）
		enPhase_CoreBroken,  //コアを壊された（倒された）
	};
	void StartCorePhase();
	void UpdateCorePhase(const Vector3& toPlayerDir, float distance);
	void UpdateBattle(const Vector3& toPlayer, float distance);//歩いて技を使う（戦闘中とコアが出ている間）
	void StopCurrentSkill();//使っている技をやめる
	void StartSelfDestruct();
	void UpdateSelfDestruct();
	void Explode();//自爆の爆発：プレイヤーも雑魚敵もみんな倒れる
	void BreakCore();//コアを壊された
	void UpdateCoreLight();//コアの明かり（段階によって色と明るさを変える）
	void UpdateExplosionEffect();//自爆の光の玉
	void SetHpBar(float rate);
	void ResetHpBar();//体力バーを満タンに戻す（減った分も消す）
	void UpdateHpTrail();//減った分のバーを、少し待ってから今の体力まで縮める
	//生きている雑魚敵を数えて、ボスの守り（受けるダメージを減らす）と、自爆までの時間の追加を行う
	void UpdateMinionShield();

	EnPhase m_phase = enPhase_Battle;
	int m_minionCount = 0;//前のフレームで生きていた雑魚敵の数（減ったら倒されたと分かる）
	FontRender m_shieldText;//雑魚敵に守られているときの表示
	FontRender m_timeBonusText;//雑魚敵を倒して自爆までの時間が増えたときの表示
	float m_timeBonusTextTimer = 0.0f;//時間が増えた表示を出している残り時間
	float m_coreTimer = 0.0f;//自爆までの残り時間
	int m_coreHp = 0;//コアの体力
	float m_selfDestructTimer = 0.0f;//自爆の溜めを始めてからの時間
	FontRender m_coreTimerText;//自爆までの残り時間の表示
	ModelRender m_brokenCoreModel;//壊れたコア
	EffectModel m_explosion;//自爆の光の玉
	float m_explosionTimer = -1.0f;//爆発してからの時間（マイナスのときは出ていない）
	bool m_isFlashing = false;//爆発の白い光を出しているか
	bool m_isWalking = false;//歩いているか（止まる距離と歩き出す距離を分けるため）

	SpriteRender m_hpBarBack;//体力バーの後ろ（暗い）
	SpriteRender m_hpTrail;//減った分（オレンジ。少し遅れて縮む）
	SpriteRender m_hpBar;//今の体力（赤。コアの間は紫）
	SpriteRender m_hpFrame;//体力バーの枠
	SpriteRender m_nameSprite;//ボスの名前の画像
	SpriteRender m_coreIcon;//コアのアイコン（コアが出ている間）
	SpriteRender m_coreIconBroken;//壊れたコアのアイコン
	float m_hpRate = 1.0f;//今の体力バーの長さ（0〜1）
	float m_hpTrailRate = 1.0f;//減った分のバーの長さ（0〜1）
	float m_hpTrailWaitTimer = 0.0f;//減った分のバーが縮み始めるまでの残り時間
	FontRender m_fontName;//コアが出ている間の「コアを壊せ！」
	FontRender m_fontState;

	AnimationClip m_bossAnimClips[enBossAnim_Num];
	EnBossAnim m_currentAnim = enBossAnim_Idle;//今流しているアニメーション
	float m_animTimer = 0.0f;//今のアニメーションを流し始めてからの時間
	int m_staffBoneNo = -1;//杖の骨の番号
	StaffChargeEffect m_staffCharge;//杖の先に光が集まるエフェクト
	StaffChargeEffect m_coreCharge;//胸のコアに自爆の魔力が集まるエフェクト
	OneShotSE m_chargeStartSE;//杖に光が集まり始める音（撃った瞬間に途中で止めたいので、止められる音にする）
	LoopSE m_chargeLoopSE;//杖に光が集まっている間の音
	void PlayChargeSE();//溜めの音を鳴らす（もう鳴っていたら何もしない）

	ModelRender m_coreModel;//胸のコア（あとで壊れたコアに差し替える予定）
	PointLight m_coreLight;//コアを光って見せるための紫の明かり
	EffectModel m_coreGlow;//コアそのものが光って見える板（明かりと違ってまわりの体は照らさない）
	EffectModel m_coreCube;//仮のコア（光るキューブ。コアのモデルが見えるようになるまでの代わり）
	float m_cubeSpinAngle = 0.0f;//仮のコアの回転の角度

	std::vector<std::unique_ptr<BossSkill>> m_skills;

	float m_idelTimer = 0.0f;
	float m_recoveryTimer = 0.0f;//技の後隙の残り時間（この間は止まって向きも固定）
	float m_startWaitTimer = 0.0f;//戦いが始まってから動き出すまでの残り時間
	BossSkill* m_currentSkill = nullptr;
	BossSkill* m_summonSkill = nullptr;//雑魚敵召喚の技（形態変化した直後に必ず使う）
	bool m_isForceSummon = false;//次に選ぶ技を必ず雑魚敵召喚にするか（形態変化したときにtrue）

};

