#pragma once

#include "Math/Random.hpp"
#include "Math/Ray.hpp"
#include "Math/Vector3.hpp"

struct Hit;

inline constexpr float kRayOffset = 1e-3f;

// 鏡かガラスに当たったレイの、次のレイを作る
TE::Ray ScatterSpecular(const TE::Ray& ray, const Hit& hit,
	TE::RandomGenerator& random);

// 法線のまわりのランダムな向き。法線に近い向きほど選ばれやすい
TE::Vector3 SampleCosine(const TE::Vector3& normal,
	TE::RandomGenerator& random);
