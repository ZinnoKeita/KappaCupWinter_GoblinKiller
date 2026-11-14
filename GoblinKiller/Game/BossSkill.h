#pragma once


class Boss;
//class Player;

class BossSkill
{
public:
	virtual ~BossSkill(){}
	void Init(Boss* owner) { m_owner = owner; }
	virtual void Begin() = 0;
	virtual void Update() = 0;
	virtual bool IsFinished() const = 0;
	virtual void Cancel() {}
	virtual void OnDamaged(int damage, float partRate) {}
protected:
	Boss* m_owner = nullptr;
	//Player* m_player = FindGO<Player>("player");
};

