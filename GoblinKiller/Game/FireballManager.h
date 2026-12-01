#pragma once

class Player;

class FireballManager: public IGameObject
{

public:
	bool Start() override;
	void Fire(const Vector3& start, const Vector3& dir);
	void Update()override;
	void Render(RenderContext& rc)override;

public:
	struct FireData {
		bool active = false;
		Vector3 pos = Vector3::Zero;
		Vector3 dir = Vector3::AxisZ;

		float LifeTime = 0.0f;
	};
private:
	static const int MAX_FIREBALL = 8;

	ModelRender m_models[MAX_FIREBALL];
	FireData m_fireballs[MAX_FIREBALL];

	Player* m_player = nullptr;

};

