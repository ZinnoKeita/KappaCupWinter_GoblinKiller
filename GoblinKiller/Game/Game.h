#pragma once

#include "Level3DRender/LevelRender.h"
#include "SoundManager.h"

class Player;
class EnemyManager;
class ArrowManager;
class Boss;
class FireballManager;
class TornadoManager;

class Game : public IGameObject
{
public:
	Game() {}
	~Game();

	bool Start()override;
	void Update()override;

	void Render(RenderContext& rc)override;


private:
	Player* m_player = nullptr;
	EnemyManager* m_enemyManager = nullptr;
	ArrowManager* m_arrowManager = nullptr;
	Boss* m_boss = nullptr;
	FireballManager* m_fireballManager = nullptr;
	TornadoManager* m_tornadoManager = nullptr;

	ModelRender m_stageRender;
	PhysicsStaticObject m_stagePhysics;

	std::vector<std::unique_ptr<PointLight>> m_caveLights;//洞窟の明かり（Gameが消えると一緒に消える）

	bool m_isBossSpawned = false;

	bool UpdateClear();//ボスを倒した後の演出。クリア画面に移ったらtrueを返す
	void KillAllMinions();//残っている雑魚敵を全部倒す（クリアの白い画面に入るとき）
	float m_battleTime = 0.0f;//ボスが出てから倒すまでの時間（画面には出さず、クリア画面で見せる）
	bool m_isClearing = false;//クリアの演出中か
	bool m_isClearFadeStarted = false;//白くし始めたか
	float m_clearTimer = 0.0f;//ボスを倒してからの時間（スローでも本当の時間で数える）

	void UpdateBgm();//BGMを鳴らし始める・止める
	LoopSE m_bossBgm;//ボスの第一形態のBGM（Gameが消えると一緒に止まる）
	float m_bgmTimer = 0.0f;//ゲームが始まってからの時間（BGMを少し遅れて鳴らすため）
	bool m_isBgmStarted = false;//BGMを鳴らし始めたか（止めた後にまた鳴らさないように）
	LoopSE m_bossPhase2Bgm;//ボスの第二形態（コアが出ている間）のBGM
	bool m_isPhase2BgmStarted = false;//第二形態のBGMを鳴らし始めたか
};

