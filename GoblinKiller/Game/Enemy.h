#pragma once

class Player;

class Enemy:public IGameObject
{
public:
	Enemy() {}
	virtual ~Enemy() {}

	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc)override;

	void SetPosition(const Vector3& pos) { m_position = pos; }
	const Vector3& GetPosition() const { return m_position; }
	bool IsDefeated() const { return m_hp <= 0; }

	virtual bool IntersectRay(const Vector3& origin, const Vector3& dir,
		float& dist, float& partRate)const;
	void TakeDamage(int damage, float partRate = 1.0f);

	void Spawn(const Vector3& pos);
	void Despawn();
	virtual void OnSpawn() {};

protected:
	virtual void InitStatus() = 0;
	virtual void UpdateAI() = 0;

	virtual void OnDamaged(int finalDamage, float partRate) {}
	virtual void OnDefeated(); //{ Despawn(); }

	virtual void MoveWithCollision(const Vector3& movespeed);

protected:
	ModelRender m_modelRender;
	Player* m_player = nullptr;

	const char* m_modelPath = "Assets/modelData/target.tkm";
	Vector3 m_modelScale = Vector3::One;
	int m_maxHp = 100;
	int m_hp = 100;
	float m_damageRate = 1.0f;

	Vector3 m_boxHalfSize = Vector3(50.0f, 50.0f, 50.0f);
	float m_boxCenterHeight = 50.0f;

	Vector3 m_position = Vector3::Zero;

	Quaternion m_rotation;

	CharacterController m_charaCon;
	float m_colliderRadius = 40.0f;
	float m_colliderHeight = 20.0f;
	Vector3 m_moveSpeed = Vector3::Zero;

	enum EnAnimClip
	{
		enAnimClip_Idle,
		enAnimClip_Walk,
		enAnimClip_Attack,
		enAnimClip_Death,
		enAnimClip_Num
	};

	AnimationClip m_animClips[enAnimClip_Num];
	const char* m_animPaths[enAnimClip_Num]={ nullptr };

	void PlayAnim(EnAnimClip);

	bool m_isDying = false;
	float m_deathTimer = 0.0f;

};

