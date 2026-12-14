#include "stdafx.h"
#include "SoundManager.h"

namespace {
	//EnSEと同じ順番に並べる
	const char* SE_PATHS[enSE_Num] = {
		"Assets/sound/boss/boss_cast.wav",
		"Assets/sound/boss/boss_charge_start.wav",
		"Assets/sound/boss/boss_charge_loop.wav",
		"Assets/sound/boss/fireball_loop.wav",
		"Assets/sound/boss/fireball_explode.wav",
		"Assets/sound/boss/lightning_warning_loop.wav",
		"Assets/sound/boss/lightning_strike.wav",
		"Assets/sound/boss/tornado_loop.wav",
		"Assets/sound/boss/wave_rush_start.wav",
		"Assets/sound/boss/wave_rush_loop.wav",
		"Assets/sound/weapon/assault/assault_fire_1.wav",
		"Assets/sound/weapon/assault/assault_fire_2.wav",
		"Assets/sound/weapon/assault/assault_fire_3.wav",
		"Assets/sound/weapon/assault/assault_reload.wav",
		"Assets/sound/weapon/shotgun/shotgun_fire_1.wav",
		"Assets/sound/weapon/shotgun/shotgun_fire_2.wav",
		"Assets/sound/weapon/shotgun/shotgun_fire_3.wav",
		"Assets/sound/weapon/shotgun/shotgun_reload.wav",
		"Assets/sound/weapon/sniper/sniper_fire_1.wav",
		"Assets/sound/weapon/sniper/sniper_fire_2.wav",
		"Assets/sound/weapon/sniper/sniper_fire_3.wav",
		"Assets/sound/weapon/sniper/sniper_reload.wav",
		//BGM（エンジンはwavしか読めないので、mp3はwavに変換して使う）
		"Assets/sound/BGM/BOSSdaiiti.wav",
		"Assets/sound/BGM/GameOver.wav",
		"Assets/sound/BGM/titleBGM.wav",
		"Assets/sound/BGM/dai2keitai.wav",
		//ClearBGM.wavは小数の形式（32bit float）で、エンジンが正しく読めないので、16bitに変換したものを使う
		"Assets/sound/BGM/ClearBGM_16bit.wav",
	};

	//距離による音量（NEAR以内は最大、FARで最小）
	const float SE_NEAR_DISTANCE = 1000.0f;
	const float SE_FAR_DISTANCE = 6000.0f;
	const float SE_MIN_RATE = 0.2f;//遠くても少しは聞こえるようにする

	//途中で止められる音を「鳴り終わった」ことにする余裕（秒）
	//（本当に鳴り終わると音が勝手に消えるので、それより前に手を放す）
	const float SE_END_MARGIN = 0.1f;

	//音を作る。読み込みに失敗していたらnullptrを返す
	SoundSource* CreateSource(EnSE se) {
		SoundSource* source = NewGO<SoundSource>(0);
		source->Init(se);
		//ファイルがなかったときは音の本体が作られないので、消しておく
		if (source->GetXAudio2SourceVoice() == nullptr) {
			DeleteGO(source);
			return nullptr;
		}
		return source;
	}
}

namespace SoundManager {
	void Init() {
		for (int i = 0;i < enSE_Num;i++) {
			g_soundEngine->ResistWaveFileBank(i, SE_PATHS[i]);
		}
	}

	void PlaySE(EnSE se, float volume) {
		SoundSource* source = CreateSource(se);
		if (source == nullptr) {
			return;
		}
		source->SetVolume(volume);
		source->Play(false);//ループしない音は、鳴り終わると自動で消える
	}

	void PlaySEAt(EnSE se, const Vector3& pos, float volume) {
		PlaySE(se, volume * CalcDistanceRate(pos));
	}

	float CalcDistanceRate(const Vector3& pos) {
		Vector3 diff = pos - g_camera3D->GetPosition();
		float rate = 1.0f - (diff.Length() - SE_NEAR_DISTANCE) / (SE_FAR_DISTANCE - SE_NEAR_DISTANCE);
		if (rate > 1.0f) { rate = 1.0f; }
		if (rate < SE_MIN_RATE) { rate = SE_MIN_RATE; }
		return rate;
	}
}

LoopSE::~LoopSE() {
	Stop();
}

void LoopSE::Play(EnSE se, float volume) {
	if (m_source != nullptr) {
		return;//もう鳴っている
	}
	m_source = CreateSource(se);
	if (m_source == nullptr) {
		return;
	}
	m_source->SetVolume(volume);
	m_source->Play(true);
}

void LoopSE::Stop() {
	if (m_source == nullptr) {
		return;
	}
	//ループする音は勝手に消えないので、ここで消す
	m_source->Stop();
	DeleteGO(m_source);
	m_source = nullptr;
}

void LoopSE::SetVolume(float volume) {
	if (m_source != nullptr) {
		m_source->SetVolume(volume);
	}
}

OneShotSE::~OneShotSE() {
	Stop();
}

void OneShotSE::Play(EnSE se, float volume) {
	Stop();
	m_source = CreateSource(se);
	if (m_source == nullptr) {
		return;
	}
	//音の長さ（秒）＝データの大きさ÷1秒あたりのデータの大きさ
	auto waveFile = g_soundEngine->GetWaveFileBank().FindWaveFile(se);
	float length = static_cast<float>(waveFile->GetSize()) / waveFile->GetFormat()->nAvgBytesPerSec;
	//鳴り終わる少し前を「終わる時刻」にする（本当に終わると音が勝手に消えるので、その前に手を放す）
	float aliveTime = length - SE_END_MARGIN;
	m_endTime = std::chrono::steady_clock::now()
		+ std::chrono::milliseconds(static_cast<long long>(aliveTime * 1000.0f));
	m_source->SetVolume(volume);
	m_source->Play(false);
}

bool OneShotSE::IsAlive() {
	if (m_source == nullptr) {
		return false;
	}
	if (std::chrono::steady_clock::now() >= m_endTime) {
		//もうすぐ鳴り終わって勝手に消えるので、手を放すだけ（DeleteGOしない）
		m_source = nullptr;
		return false;
	}
	return true;
}

void OneShotSE::Stop() {
	if (!IsAlive()) {
		return;
	}
	//途中で止めた音は鳴り終わらないので勝手に消えない。ここで消す
	m_source->Stop();
	DeleteGO(m_source);
	m_source = nullptr;
}

void OneShotSE::SetVolume(float volume) {
	if (IsAlive()) {
		m_source->SetVolume(volume);
	}
}
