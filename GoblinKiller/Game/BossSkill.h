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

protected:
	virtual void OnInit() {}

	Boss* m_owner = nullptr;
	float m_cooldown = 0.0f;//CDの長さ
	float m_cooldownTimer = 0.0f;//次に使えるまでの残り時間
	//Player* m_player = FindGO<Player>("player");
};

