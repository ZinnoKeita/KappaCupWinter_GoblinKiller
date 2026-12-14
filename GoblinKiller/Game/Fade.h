#pragma once
//画面全体を1色でおおって、だんだん暗く（白く）したり明るくしたりする
//画面が切り替わっても消えずに残るので、「暗くなる→次の画面で明るくなる」がつながる
class Fade :public IGameObject
{
public:
	//どの画面からでも同じFadeを使えるように、探して、なければ作る
	static Fade* GetInstance();

	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc)override;

	void StartFadeOut(const Vector3& color, float time);//timeかけて、colorでおおう
	void StartFadeIn(float time);//timeかけて、透明に戻す
	bool IsFading() const { return m_state != enState_Idle; }

private:
	enum EnState {
		enState_Idle,   //止まっている
		enState_FadeOut,//だんだんおおう
		enState_FadeIn  //だんだん透明にする
	};

	SpriteRender m_sprite;
	EnState m_state = enState_Idle;
	Vector3 m_color = Vector3::Zero;
	float m_alpha = 0.0f;//0で透明、1で完全におおう
	float m_speed = 1.0f;//1秒でalphaがどれだけ変わるか
};

