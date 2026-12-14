#pragma once


class Boss;
//class Player;

class BossSkill
{
public:
	virtual ~BossSkill(){}
	void Init(Boss* owner) { 
		m_owner = owner;
		OnInit();
	}
	virtual void Begin() = 0;
	virtual void Update() = 0;
	virtual bool IsFinished() const = 0;
	virtual void Cancel() {}
	virtual void OnDamaged(int damage, float partRate) {}
	virtual void Render(RenderContext& rc) {}
	//技が終わった後も残るエフェクト（最後の雷など）を動かす。ボスが毎フレーム全部の技で呼ぶ
	virtual void UpdateEffect() {}

	//CD関係
	bool IsReady() const { return m_cooldownTimer <= 0.0f; }
	void StartCooldown() { m_cooldownTimer = m_cooldown; }
	void UpdateCooldown(float dt) {
		if (IsCooldownPaused()) {
			return;//止める条件のときは減らさない
		}
		m_cooldownTimer -= dt;
		if (m_cooldownTimer < 0.0f) {
			m_cooldownTimer = 0.0f;
		}
	}
	virtual bool IsCooldownPaused() const { return false; }//止めたい技だけoverrideする

	//射程：プレイヤーとの距離がこの範囲に入っているときだけ使える
	bool IsInRange(float distance) const {
		if (distance < m_minRange) {
			return false;//近すぎる
		}
		if (m_maxRange < 0.0f) {
			return true;//マイナスは射程無限
		}
		return distance <= m_maxRange;
	}

	//発射した後など、ボスの向きを固定したいときにtrueを返す
	virtual bool IsRotationLocked() const { return false; }
	//trueのとき、ボスはほかの技より優先してこの技を選ぶ（突進：遠いとき）
	virtual bool IsPreferred(float distance) const { return false; }
	//trueのとき、技の最中のボスの移動は技が自分で行う（突進）
	virtual bool IsControllingMove() const { return false; }

protected:
	virtual void OnInit() {}

	Boss* m_owner = nullptr;
	float m_cooldown = 0.0f;//CDの長さ
	float m_cooldownTimer = 0.0f;//次に使えるまでの残り時間
	float m_maxRange = -1.0f;//射程（マイナスなら無限。召喚・雷はこのまま）
	float m_minRange = 0.0f;//これより近いと使わない
	//Player* m_player = FindGO<Player>("player");
};

