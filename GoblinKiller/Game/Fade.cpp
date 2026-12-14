#include "stdafx.h"
#include "Fade.h"

namespace {
	//ゲームオブジェクトは優先度の小さい順に描かれるので、大きくして一番上に描く
	const int FADE_PRIORITY = 10;
}

Fade* Fade::GetInstance() {
	Fade* fade = FindGO<Fade>("fade");
	if (fade == nullptr) {
		fade = NewGO<Fade>(FADE_PRIORITY, "fade");
	}
	return fade;
}

bool Fade::Start() {
	//白い画像に色をかけて使う
	m_sprite.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	return true;
}

void Fade::StartFadeOut(const Vector3& color, float time) {
	m_color = color;
	m_speed = 1.0f / time;
	m_state = enState_FadeOut;
}

void Fade::StartFadeIn(float time) {
	if (m_alpha <= 0.0f) {
		return;//もう透明なので何もしない
	}
	m_speed = 1.0f / time;
	m_state = enState_FadeIn;
}

void Fade::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	if (m_state == enState_FadeOut) {
		m_alpha += m_speed * dt;
		if (m_alpha >= 1.0f) {
			m_alpha = 1.0f;
			m_state = enState_Idle;
		}
	}
	else if (m_state == enState_FadeIn) {
		m_alpha -= m_speed * dt;
		if (m_alpha <= 0.0f) {
			m_alpha = 0.0f;
			m_state = enState_Idle;
		}
	}
	m_sprite.SetMulColor(Vector4(m_color.x, m_color.y, m_color.z, m_alpha));
	m_sprite.Update();
}

void Fade::Render(RenderContext& rc) {
	if (m_alpha > 0.0f) {
		m_sprite.Draw(rc);
	}
}
