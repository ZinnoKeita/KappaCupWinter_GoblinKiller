#pragma once
class Player;

class ArrowManager:public IGameObject
{
public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc)override;

	void Fire(const Vector3& start, const Vector3& dir);

public:
	

	struct ArrowData {
		bool active = false;
		Vector3 pos = Vector3::Zero;
		Vector3 dir = Vector3::AxisZ;

		float LifeTime = 0.0f;
	};
private:
	static const int MAX_ARROW = 16;

	Player* m_player = nullptr;

	ModelRender m_models[MAX_ARROW];
	ArrowData m_arrows[MAX_ARROW];
};

