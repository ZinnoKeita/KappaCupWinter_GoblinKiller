#include "stdafx.h"
#include "ArenaObstacles.h"

namespace {
	//闘技場の壁（cave_arena_layout_k2.json の Arena_Boundary。真ん中から半径2950の円）
	const float ARENA_RADIUS = 2950.0f;

	//障害物（cave_arena_layout_k2.json の colliders から作った）
	//上から見て「線分に太さをつけた形」で表す。柱・石筍のような円は、始まりと終わりを同じ点にする
	struct Obstacle {
		Vector2 start;//線分の始まり（x, z）
		Vector2 end;  //線分の終わり（x, z）
		float radius; //太さ（半径）
	};
	const Obstacle OBSTACLES[] = {
		{ { -672.9f, 2511.4f }, { -672.9f, 2511.4f }, 130.0f },//Pillar_01
		{ { -1838.5f, 1838.5f }, { -1838.5f, 1838.5f }, 130.0f },//Pillar_02
		{ { -2511.4f, 672.9f }, { -2511.4f, 672.9f }, 130.0f },//Pillar_03
		{ { -2511.4f, -672.9f }, { -2511.4f, -672.9f }, 130.0f },//Pillar_04
		{ { -1838.5f, -1838.5f }, { -1838.5f, -1838.5f }, 130.0f },//Pillar_05
		{ { -672.9f, -2511.4f }, { -672.9f, -2511.4f }, 130.0f },//Pillar_06
		{ { 672.9f, -2511.4f }, { 672.9f, -2511.4f }, 130.0f },//Pillar_07
		{ { 1838.5f, -1838.5f }, { 1838.5f, -1838.5f }, 130.0f },//Pillar_08
		{ { 2511.4f, -672.9f }, { 2511.4f, -672.9f }, 130.0f },//Pillar_09
		{ { 2511.4f, 672.9f }, { 2511.4f, 672.9f }, 130.0f },//Pillar_10
		{ { 1838.5f, 1838.5f }, { 1838.5f, 1838.5f }, 130.0f },//Pillar_11
		{ { 672.9f, 2511.4f }, { 672.9f, 2511.4f }, 130.0f },//Pillar_12
		{ { -900.0f, -1300.0f }, { -250.0f, -1950.0f }, 110.0f },//Fallen_Pillar_1
		{ { 1250.0f, 400.0f }, { 1550.0f, 1250.0f }, 110.0f },//Fallen_Pillar_2
		{ { -1700.0f, 600.0f }, { -1100.0f, 950.0f }, 110.0f },//Fallen_Pillar_3
		{ { 600.0f, -600.0f }, { 600.0f, -600.0f }, 260.0f },//Cover_Rock_1（楕円なので、横に一番広い半径の円にする）
		{ { -1400.0f, -400.0f }, { -1400.0f, -400.0f }, 320.0f },//Cover_Rock_2（楕円なので、横に一番広い半径の円にする）
		{ { 300.0f, 1500.0f }, { 300.0f, 1500.0f }, 300.0f },//Cover_Rock_3（楕円なので、横に一番広い半径の円にする）
		{ { 1800.0f, -1200.0f }, { 1800.0f, -1200.0f }, 280.0f },//Cover_Rock_4（楕円なので、横に一番広い半径の円にする）
		{ { -600.0f, 2100.0f }, { -600.0f, 2100.0f }, 200.0f },//Cover_Rock_5（楕円なので、横に一番広い半径の円にする）
		{ { 2383.6f, -1704.2f }, { 2383.6f, -1704.2f }, 83.0f },//Stalagmite_01
		{ { -2528.9f, -1373.1f }, { -2528.9f, -1373.1f }, 83.0f },//Stalagmite_02
		{ { 2402.7f, 1787.6f }, { 2402.7f, 1787.6f }, 63.0f },//Stalagmite_03
		{ { 1850.9f, 2290.0f }, { 1850.9f, 2290.0f }, 78.0f },//Stalagmite_04
		{ { 2384.1f, 1683.8f }, { 2384.1f, 1683.8f }, 77.0f },//Stalagmite_05
		{ { 1577.8f, 2515.6f }, { 1577.8f, 2515.6f }, 69.0f },//Stalagmite_06
		{ { 2895.9f, -283.5f }, { 2895.9f, -283.5f }, 59.0f },//Stalagmite_07
		{ { 494.8f, -2931.9f }, { 494.8f, -2931.9f }, 67.0f },//Stalagmite_08
		{ { -2580.5f, 1292.4f }, { -2580.5f, 1292.4f }, 77.0f },//Stalagmite_09
		{ { 1442.0f, -2572.0f }, { 1442.0f, -2572.0f }, 48.0f },//Stalagmite_10
		{ { -1463.4f, -2601.8f }, { -1463.4f, -2601.8f }, 82.0f },//Stalagmite_11
		{ { -2935.3f, 33.6f }, { -2935.3f, 33.6f }, 48.0f },//Stalagmite_12
		{ { -1451.5f, 2622.5f }, { -1451.5f, 2622.5f }, 67.0f },//Stalagmite_13
		{ { 1368.5f, -2575.5f }, { 1368.5f, -2575.5f }, 59.0f },//Stalagmite_14
		{ { 2884.4f, 112.6f }, { 2884.4f, 112.6f }, 72.0f },//Stalagmite_15
		{ { 458.8f, -2952.5f }, { 458.8f, -2952.5f }, 63.0f },//Stalagmite_16
		{ { -2660.1f, -1362.2f }, { -2660.1f, -1362.2f }, 49.0f },//Stalagmite_17
		{ { 2536.1f, 1568.2f }, { 2536.1f, 1568.2f }, 49.0f },//Stalagmite_18
	};

	const float PUSH_MARGIN = 10.0f;//押し出すとき、ぴったりではなく少し余分に離す
	const int PUSH_LOOP_NUM = 4;//押し出した先で別の障害物に重なることがあるので、何回かくり返す

	//点pから線分abの一番近い点
	Vector2 ClosestPointOnSegment(const Vector2& p, const Vector2& a, const Vector2& b) {
		Vector2 ab(b.x - a.x, b.y - a.y);
		float lengthSq = ab.x * ab.x + ab.y * ab.y;
		if (lengthSq < 0.0001f) {
			return a;//円の障害物（始まりと終わりが同じ点）
		}
		//abの上のどこが一番近いかを0〜1で出す
		float t = ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / lengthSq;
		if (t < 0.0f) { t = 0.0f; }
		if (t > 1.0f) { t = 1.0f; }
		return Vector2(a.x + ab.x * t, a.y + ab.y * t);
	}
}

namespace ArenaObstacles {
	bool ClampInsideArena(Vector3& pos, float radius) {
		float maxDistance = ARENA_RADIUS - radius;
		float distance = sqrtf(pos.x * pos.x + pos.z * pos.z);
		if (distance <= maxDistance) {
			return false;
		}
		//壁の内側に戻す（真ん中からの向きはそのままで、距離だけ縮める）
		pos.x *= maxDistance / distance;
		pos.z *= maxDistance / distance;
		return true;
	}

	bool IsOverlapping(const Vector3& pos, float radius) {
		Vector2 p(pos.x, pos.z);
		for (const auto& obstacle : OBSTACLES) {
			Vector2 closest = ClosestPointOnSegment(p, obstacle.start, obstacle.end);
			float dx = p.x - closest.x;
			float dz = p.y - closest.y;
			float minDistance = obstacle.radius + radius;
			if (dx * dx + dz * dz < minDistance * minDistance) {
				return true;
			}
		}
		return false;
	}

	void PushOut(Vector3& pos, float radius) {
		for (int loop = 0;loop < PUSH_LOOP_NUM;loop++) {
			bool isPushed = false;
			for (const auto& obstacle : OBSTACLES) {
				Vector2 p(pos.x, pos.z);
				Vector2 closest = ClosestPointOnSegment(p, obstacle.start, obstacle.end);
				float dx = p.x - closest.x;
				float dz = p.y - closest.y;
				float distance = sqrtf(dx * dx + dz * dz);
				float minDistance = obstacle.radius + radius;
				if (distance >= minDistance) {
					continue;
				}
				//障害物の一番近い点から離れる向きに、ちょうど重ならない距離まで押し出す
				if (distance < 0.001f) {
					//ちょうど真ん中にいて向きが決まらないときは、闘技場の真ん中の方へ押す
					dx = -pos.x;
					dz = -pos.z;
					distance = sqrtf(dx * dx + dz * dz);
					if (distance < 0.001f) { dx = 1.0f; dz = 0.0f; distance = 1.0f; }
				}
				float push = minDistance + PUSH_MARGIN;
				pos.x = closest.x + dx / distance * push;
				pos.z = closest.y + dz / distance * push;
				isPushed = true;
			}
			ClampInsideArena(pos, radius);
			if (!isPushed) {
				return;
			}
		}
	}
}