#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "EnemyManager.h"
#include "ArrowManager.h"
#include "Boss.h"
#include "Clear.h"
#include "GameOver.h"
#include "SoundManager.h"
#include "FireballManager.h"
#include "TornadoManager.h"
#include "CaveLighting.h"
#include "Fade.h"
#include "Enemy.h"

namespace {
	//クリアの演出
	const float CLEAR_SLOW_RATE = 0.3f;//ボスを倒した後のスローの速さ（1.0で普通の速さ）
	const float CLEAR_SLOW_TIME = 1.5f;//スローにしている時間（本当の時間で何秒か）
	const float CLEAR_FADE_TIME = 1.5f;//白くなるまでの時間
	const Vector3 CLEAR_FADE_COLOR = { 1.0f, 1.0f, 1.0f };//白
	const float START_FADE_IN_TIME = 1.0f;//始まったとき、暗いところから明るくなるまでの時間
	const int MINION_KILL_DAMAGE = 999999;//クリアのときに雑魚敵を必ず倒すダメージ

	//BGM
	const float BOSS_BGM_START_TIME = 1.5f;//ゲームが始まってから、ボスのBGMを鳴らすまでの時間
	const float BOSS_BGM_VOLUME = 0.6f;    //ボスのBGMの大きさ（効果音が聞こえるように少し小さく）
	//ボスの体力がこの割合になったら、第一形態のBGMを小さくし始める
	const float BGM_FADE_START_HP_RATE = 0.1f;
	//ボスの体力がこの割合になったら、無音にする（第二形態になる少し前に静かになる）
	const float BGM_SILENT_HP_RATE = 0.03f;

	//ボスの出現位置（洞窟の真ん中。プレイヤーは入口側のz=2200から始まる）
	const Vector3 BOSS_SPAWN_POS = { 0.0f, 0.0f, 0.0f };
}


Game::~Game() {
	//Gameが消えるときに、自分が作ったものも消す
	if (m_player != nullptr) {
		DeleteGO(m_player);
		m_player = nullptr;
	}
	if (m_enemyManager != nullptr) {
		DeleteGO(m_enemyManager);
		m_enemyManager = nullptr;
	}
	if (m_arrowManager != nullptr) {
		DeleteGO(m_arrowManager);
		m_arrowManager = nullptr;
	}
	if (m_fireballManager != nullptr) {
		DeleteGO(m_fireballManager);
		m_fireballManager = nullptr;
	}
	if (m_tornadoManager != nullptr) {
		DeleteGO(m_tornadoManager);
		m_tornadoManager = nullptr;
	}
	if (m_boss != nullptr) {
		DeleteGO(m_boss);
		m_boss = nullptr;
	}
	//スローのまま次の画面に行かないように、必ず元の速さに戻す
	//（ゲームを閉じたときは、エンジンが先にg_gameTimeをnullptrにしてからGameを消すので、そのときは何もしない）
	if (g_gameTime != nullptr) {
		g_gameTime->DisableFixedFrameDeltaTime();
	}
}


bool Game::Start()
{
	//効果音を読み込む（2回目からは読み込み済みなので何もしない）
	SoundManager::Init();

	//洞窟の明るさと結晶の明かり（タイトルと同じ）
	CaveLighting::Init(m_caveLights);

	//本マップ（洞窟の闘技場）。仮マップに戻すときは karisute3_inside.tkm
	m_stageRender.Init("Assets/modelData/stage/cave_arena.tkm");
	m_stageRender.SetPosition(0.0f, 0.0f, 0.0f);
	m_stageRender.Update();

	m_stagePhysics.CreateFromModel(
		m_stageRender.GetModel(),
		m_stageRender.GetModel().GetWorldMatrix()
	);



	m_player = NewGO<Player>(0, "player");

	m_arrowManager = NewGO<ArrowManager>(0, "arrowManager");

	m_enemyManager = NewGO<EnemyManager>(0, "enemyManager");

	m_fireballManager = NewGO<FireballManager>(0, "fireballManager");

	//ボスの技がFindGOで探すので、ボスより前に作る
	m_tornadoManager = NewGO<TornadoManager>(0, "tornadoManager");

	m_boss = NewGO<Boss>(0, "enemy");

	//タイトルから暗くなって来たので、明るくしていく
	Fade::GetInstance()->StartFadeIn(START_FADE_IN_TIME);

	return true;
}

void Game::Update()
{

	//ボスのStartが終わってから出す（Start前にSpawnするとモデルが準備できていない）
	if (!m_isBossSpawned && m_boss->IsStart()) {
		m_boss->Spawn(BOSS_SPAWN_POS);
		m_isBossSpawned = true;
	}

	UpdateBgm();

	//討伐時間を裏で測る（ボスが出てから、倒すまで）
	if (m_isBossSpawned && !m_boss->IsDefeated()) {
		m_battleTime += g_gameTime->GetFrameDeltaTime();
	}

	//ボスを倒したら、スロー→白くなる→クリア画面
	if (m_isBossSpawned && m_boss->IsDefeated()) {
		if (UpdateClear()) {
			return;
		}
	}
	//プレイヤーが倒れる演出が終わったら、ゲームオーバー画面へ
	//（ここではボタンを見ない。リトライかタイトルかはゲームオーバー画面で選ぶ）
	//（ボスを倒した後は、やられてもゲームオーバーにしない）
	else if (m_player->IsGameOverReady()) {
		NewGO<GameOver>(0, "gameOver");
		DeleteGO(this);
		return;
	}
	////当たり判定を可視化する。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	m_stageRender.Update();
}

bool Game::UpdateClear() {
	//倒した瞬間：スローにする（1フレームの時間を短く固定すると、全部の動きが遅くなる）
	if (!m_isClearing) {
		m_isClearing = true;
		m_clearTimer = 0.0f;
		g_gameTime->EnableFixedFrameDeltaTime(CLEAR_SLOW_RATE / 60.0f);
	}

	//スロー中はdtも遅くなっているので、本当の時間に直して数える
	float dt = g_gameTime->GetFrameDeltaTime();
	if (!m_isClearFadeStarted) {
		dt /= CLEAR_SLOW_RATE;
	}
	m_clearTimer += dt;

	//スローが終わったら元の速さに戻して、白くしていく
	if (!m_isClearFadeStarted && m_clearTimer >= CLEAR_SLOW_TIME) {
		g_gameTime->DisableFixedFrameDeltaTime();
		Fade::GetInstance()->StartFadeOut(CLEAR_FADE_COLOR, CLEAR_FADE_TIME);
		m_isClearFadeStarted = true;
		//白くなっていく間に、残っている雑魚敵も倒れる
		KillAllMinions();
	}

	//真っ白になったらクリア画面へ（測った討伐時間を渡す）
	if (m_isClearFadeStarted && !Fade::GetInstance()->IsFading()) {
		Clear* clear = NewGO<Clear>(0, "clear");
		clear->SetBattleTime(m_battleTime);
		DeleteGO(this);
		return true;
	}
	return false;
}

void Game::UpdateBgm() {
	//ゲームが始まって少ししてから、ボスのBGMを鳴らす（明るくなりきってから始まるように）
	if (!m_isBgmStarted) {
		m_bgmTimer += g_gameTime->GetFrameDeltaTime();
		if (m_bgmTimer >= BOSS_BGM_START_TIME) {
			m_bossBgm.Play(enSE_BgmBossPhase1, BOSS_BGM_VOLUME);
			m_isBgmStarted = true;
		}
		return;
	}
	//プレイヤーが倒れたら止める（ゲームオーバーの黒い画面で、ゲームオーバーのBGMにかわる）
	//ボスを倒したら止める（倒れるスローの演出を静かに見せる）
	if (m_player->IsDown() || m_boss->IsDefeated()) {
		m_bossBgm.Stop();
		m_bossPhase2Bgm.Stop();
		return;
	}

	//第二形態になった（コアが出た）ら、第一形態のBGMを止めて、第二形態のBGMを鳴らす
	if (m_boss->IsCoreExposed()) {
		if (!m_isPhase2BgmStarted) {
			m_bossBgm.Stop();
			m_bossPhase2Bgm.Play(enSE_BgmBossPhase2, BOSS_BGM_VOLUME);
			m_isPhase2BgmStarted = true;
		}
		return;
	}

	//第一形態：体力が残り少なくなったら、だんだん小さくして、第二形態になる少し前に無音にする
	//rateは、BGM_FADE_START_HP_RATEのとき1、BGM_SILENT_HP_RATEのとき0になる
	float rate = (m_boss->GetHpRate() - BGM_SILENT_HP_RATE) / (BGM_FADE_START_HP_RATE - BGM_SILENT_HP_RATE);
	if (rate > 1.0f) { rate = 1.0f; }
	if (rate < 0.0f) { rate = 0.0f; }
	m_bossBgm.SetVolume(BOSS_BGM_VOLUME * rate);
}

void Game::KillAllMinions() {
	//雑魚敵もボスも"enemy"という名前なので、ボスはとばす
	QueryGOs<Enemy>("enemy", [&](Enemy* enemy) {
		if (enemy != m_boss && enemy->IsActive() && !enemy->IsDefeated()) {
			enemy->TakeDamage(MINION_KILL_DAMAGE);
		}
		return true;
	});
}

void Game::Render(RenderContext& rc) {
	//ライトの「カメラから見た位置」を毎フレーム計算し直す
	//（エンジンは画面を16×16のマスに分けて、マスごとに届くライトを選んでいる。
	//　古いカメラの位置のままだと、マスの選び方がずれて光がモザイクのようになる）
	//カメラはプレイヤーのUpdateで動くので、全部のUpdateが終わったあとのRenderで行う
	for (auto& light : m_caveLights) {
		light->Update();
	}

	m_stageRender.Draw(rc);
}