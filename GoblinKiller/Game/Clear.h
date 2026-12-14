#pragma once
#include "SoundManager.h"
class Clear:public IGameObject
{
private:
	SpriteRender m_background;
	FontRender m_clearText;
	FontRender m_pressText;
	FontRender m_timeLabelText;//「討伐時間」
	FontRender m_timeText;//タイム（例 03:25.48）
	float m_battleTime = 0.0f;//ゲームで測った討伐時間（秒）

	float m_timer = 0.0f;//画面が出てからの時間
	bool m_isButtonReleased = false;//一度ボタンを離したか（押しっぱなしで進まないように）
	bool m_isReturning = false;//Aを押して、暗くなっているところか
	OneShotSE m_bgm;//クリアのBGM（タイトルに戻って画面が消えると一緒に止まる）

public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc);
	//討伐時間を受け取る（NewGOのすぐ後に呼ぶ。Startより先に呼ばれる）
	void SetBattleTime(float time) { m_battleTime = time; }
};

