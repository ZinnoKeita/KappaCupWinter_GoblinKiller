#include "stdafx.h"
#include "TornadoManager.h"

namespace {
	float SPIRAL_START_RADIUS = 300.0f;
	float SPIRAL_ANGULAR_SPEED = 1.0f;
	float SPIRAL_EXPAND_SPEED = 150.0f;
	float SPIRAL_MAX_RADIUS = 2500.0f;

	float HPMING_SPEED = 180.0f;
	float TORNADO_LIFETIME = 8.0f;
	float TORNADO_RADIUS = 120.0f;
	int TORNADO_DAMAGE = 15;
	float TORNADO_SCALE = 1.0f;
}

bool TornadoManager::Start() {
	for (int i = 0;i < MAX_TORNADO;i++) {
		m_modelTornado[i].Init("Assets/modelData/entyuu.tkm");

	}
	return true;
}