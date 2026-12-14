#pragma once
#include <chrono>

//効果音の番号（エンジンの波形バンクにこの番号で登録する）
enum EnSE {
	//ボス
	enSE_BossCast,             //杖を振り下ろす
	enSE_BossChargeStart,      //杖に光が集まり始める
	enSE_BossChargeLoop,       //杖に光が集まっている間
	enSE_FireballLoop,         //火の玉が飛んでいる間
	enSE_FireballExplode,      //火の玉が当たった
	enSE_LightningWarningLoop, //雷の予告（バチバチ）の間
	enSE_LightningStrike,      //雷が落ちた
	enSE_TornadoLoop,          //竜巻が出ている間
	enSE_WaveRushStart,        //波に乗って走り出す
	enSE_WaveRushLoop,         //波に乗って走っている間
	//武器（撃つ音は3種類からランダム）
	enSE_AssaultFire1,
	enSE_AssaultFire2,
	enSE_AssaultFire3,
	enSE_AssaultReload,
	enSE_ShotgunFire1,
	enSE_ShotgunFire2,
	enSE_ShotgunFire3,
	enSE_ShotgunReload,
	enSE_SniperFire1,
	enSE_SniperFire2,
	enSE_SniperFire3,
	enSE_SniperReload,
	//BGM（効果音と同じしくみで鳴らす）
	enSE_BgmBossPhase1,        //ボスの第一形態
	enSE_BgmGameOver,          //ゲームオーバー
	enSE_BgmTitle,             //タイトル
	enSE_BgmBossPhase2,        //ボスの第二形態（コアが出ている間）
	enSE_BgmClear,             //クリア
	enSE_Num
};

//効果音を鳴らすための関数
namespace SoundManager {
	//全部の効果音を読み込む（2回呼んでも、読み込み済みなら何もしない）
	void Init();
	//1回だけ鳴らす（鳴り終わったら勝手に消える）
	void PlaySE(EnSE se, float volume = 1.0f);
	//posの場所で1回だけ鳴らす（カメラから遠いほど小さくなる）
	void PlaySEAt(EnSE se, const Vector3& pos, float volume = 1.0f);
	//カメラからの距離で音量の倍率を計算する（近いと1.0、遠いと小さく）
	float CalcDistanceRate(const Vector3& pos);
}

//ループする効果音（止めるまで鳴り続ける）
//持っている側が消えるとき、一緒に音も消える
class LoopSE {
public:
	~LoopSE();
	void Play(EnSE se, float volume = 1.0f);//鳴らす（もう鳴っていたら何もしない）
	void Stop();//止める
	void SetVolume(float volume);
	bool IsPlaying() const { return m_source != nullptr; }

private:
	SoundSource* m_source = nullptr;
};

//1回だけ鳴らす効果音だけど、途中で止められるもの
//（PlaySEの音は鳴り終わると勝手に消えるので、あとから止められない）
class OneShotSE {
public:
	~OneShotSE();
	void Play(EnSE se, float volume = 1.0f);//最初から鳴らす（鳴っていたら止めてから）
	void Stop();//途中で止める
	void SetVolume(float volume);

private:
	//まだ鳴っているか（鳴り終わった音は勝手に消えるので、そのあとは触らない）
	bool IsAlive();

	SoundSource* m_source = nullptr;
	//鳴り終わる時刻（パソコンの本当の時計で数える。スローや重いフレームでもずれないように）
	std::chrono::steady_clock::time_point m_endTime;
};

