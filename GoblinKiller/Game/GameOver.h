#pragma once
#include "SoundManager.h"
//ゲームオーバー画面
//黒い背景に「GAME OVER」がゆっくり浮かび上がり、そのあとリトライかタイトルかを選ぶ
class GameOver :public IGameObject
{
private:
	//選べる項目
	enum EnMenu {
		enMenu_Retry,//もう一度
		enMenu_Title,//タイトルへ
		enMenu_Num
	};

	void UpdateSelect();//上下で選ぶ
	void UpdateText();//文字の色と位置の更新

private:
	SpriteRender m_background;//黒い背景
	FontRender m_gameOverText;//GAME OVERの文字
	FontRender m_menuText[enMenu_Num];//RETRY・TITLE
	FontRender m_cursorText;//選んでいる項目の横に出す「>」

	float m_timer = 0.0f;//画面が出てからの時間
	int m_selectNo = enMenu_Retry;//選んでいる項目
	bool m_isButtonReleased = false;//一度ボタンを離したか（押しっぱなしで決定されないように）
	bool m_isStickNeutral = true;//スティックを戻したか（1回倒すと1つだけ動くように）
	bool m_isDecided = false;//決定したか
	float m_decideTimer = 0.0f;//決定してから画面が変わるまでの時間
	OneShotSE m_bgm;//ゲームオーバーのBGM（リトライ・タイトルで画面が消えると一緒に止まる）

public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc);
};

