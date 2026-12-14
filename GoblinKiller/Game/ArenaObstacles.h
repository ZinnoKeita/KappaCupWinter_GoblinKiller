#pragma once
//闘技場の壁と障害物（柱・倒れた柱・岩・石筍）の位置
//突進のように「障害物はすり抜けるけど、壁からは出ない」動きをするときに使う
//（マップの当たり判定は1つのモデルなので、壁と障害物を分けられない。そのためマップのデータから位置を持っておく）
namespace ArenaObstacles {
	//壁の外に出ていたら内側に戻す。戻したら（壁に当たったら）trueを返す
	bool ClampInsideArena(Vector3& pos, float radius);
	//半径radiusの円が、どれかの障害物に重なっているか（上から見て、高さは見ない）
	bool IsOverlapping(const Vector3& pos, float radius);
	//障害物に重なっていたら、重ならない場所まで横に押し出す
	void PushOut(Vector3& pos, float radius);
}