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
	int splitAxis = 0;		// kd-treeで、どの軸で左右に分けたか
};

struct Hit;

// 光源からCount個のフォトンを飛ばし、ざらざらした面に当たった記録を全部返す
std::vector<Photon> TracePhotons(int count,
	TE::RandomGenerator& random);

class PhotonMap
{
public:
	explicit PhotonMap(std::vector<Photon> photons);

	// hitのまわりradiusのなかにあるフォトンから、その場所の明るさを求める
	TE::Color EstimateRadiance(const Hit& hit, float radius) const;
private:
	void Build(int begin, int end);
	void Gather(int begin, int end, const Hit& hit,
		float radius, TE::Color& flux) const;

	std::vector<Photon> m_Photons;
};
