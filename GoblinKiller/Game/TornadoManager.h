#pragma once
#include "EffectModel.h"
#include "SoundManager.h"

class Player;
class TornadoManager:public IGameObject
{
public:
	bool Start();
	void SpawnSpiral(Vector3 position, float angle);
	void SpawnHoming(Vector3 position);
	void Update();
	void Render(RenderContext& rc);
	//ダメージの倍率（ボスの最後のあがき中は上げる）
	void SetDamageRate(float rate) { m_damageRate = rate; }

	static const int LAYER_NUM = 4;//見た目の層の数（砂ぼこり・芯・風・煙）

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

	EffectModel m_modelTornado[MAX_TORNADO][LAYER_NUM];//竜巻1個は4枚の層を重ねて作る
	Tornados m_tornados[MAX_TORNADO];
	LoopSE m_tornadoSE;//竜巻が出ている間の音（何個出ていても1つだけ鳴らす）
	float m_damageRate = 1.0f;//ダメージの倍率

	Player* m_player = nullptr;
};

