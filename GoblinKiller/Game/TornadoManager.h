#pragma once

class Player;
class TornadoManager:public IGameObject
{
public:
	bool Start();
	void SpawnSpiral(float center, float angle);
	void SpawnHoming(Vector3 position);
	void Update();
	void Render(RenderContext& rc);

private:
	static const int MAX_TORNADO = 6;

	enum EnTornadoType
	{
		enSpiral,
		enHoming
	};

	struct Tornados
	{
		bool active = false;
		EnTornadoType type = enSpiral;
		Vector3 pos = Vector3::Zero;
		float LifeTime = 0.0f;
		float center = 0.0f;
		float angle = 0.0f;
		float radius = 0.0f;
		float rotate = 0.0f;
	};

	ModelRender m_modelTornado[MAX_TORNADO];

	Player* m_player = nullptr;
};

