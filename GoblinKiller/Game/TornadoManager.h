#pragma once

class Player;
class TornadoManager:public IGameObject
{
public:
	bool Start();
	void SpawnSpiral(Vector3 position, float angle);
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
		Vector3 center = Vector3::Zero;
		float angle = 0.0f;
		float radius = 0.0f;
		float rotate = 0.0f;
	};

	//回転型の位置を「中心・角度・半径」から計算する
	Vector3 CalcSpiralPos(const Tornados& tornado) const;
	//no番目のモデルに位置・回転を入れて更新する
	void UpdateModel(int no);

	ModelRender m_modelTornado[MAX_TORNADO];
	Tornados m_tornados[MAX_TORNADO];

	Player* m_player = nullptr;
};

