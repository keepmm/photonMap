#pragma once

#include "Math/Color.hpp"
#include "Math/Random.hpp"
#include "Math/Vector3.hpp"

#include <vector>

// 面に当たったフォトン一個の記録
struct Photon
{
	TE::Vector3 position;
	TE::Vector3 direction;	// フォトンが来た方向・、面から外へ向かう向き
	TE::Color power;		// 運んでいる光の量(放射束)
};

struct Hit;

// 光源からCount個のフォトンを飛ばし、ざらざらした面に当たった記録を全部返す
std::vector<Photon> TracePhotons(int count,
	TE::RandomGenerator& random);

// hitのまわりradiusのなかにあるフォトンから、その場所の明るさを求める
TE::Color EstimateRadiance(const std::vector<Photon>& photons, const Hit& hit, float radius);
