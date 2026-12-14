#pragma once

//撮影用の設定

//ゲーム中のUI（体力バー・弾数・照準・ボスの体力バーなど）を出すか
#define SHOW_GAME_UI

#ifdef SHOW_GAME_UI
const bool IS_SHOW_GAME_UI = true;
#else
const bool IS_SHOW_GAME_UI = false;
#endif
