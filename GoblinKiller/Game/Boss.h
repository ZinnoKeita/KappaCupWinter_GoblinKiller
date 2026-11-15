#pragma once
#include "Enemy.h"
#include "BossSkill.h"
#include <vector>
#include <memory>

class Boss:public Enemy
{
public:
	bool Start()override;
	void Render(RenderContext& rc)override;
	Player* GetPlayer() const { return m_player; }
protected:
	void InitStatus()override;
	void UpdateAI()override;

	void OnDamaged(int finalDamage, float partRate)override;
	void OnDefeated()override;

	void OnSpawn() override;
	

private:
	void InitHpUI();

	void UpdateSkill();
	
	SpriteRender m_hpBarBack;
	SpriteRender m_hpBar;
	FontRender m_fontName;
	FontRender m_fontState;

	bool m_isDefeatedShown = false;

	std::vector<std::unique_ptr<BossSkill>> m_skills;

	enum BossState {
		Idel,
		Chanting
	};
	float m_idelTimer = 0.0f;
	BossSkill* m_currentSkill = nullptr;

};

