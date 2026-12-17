/*****************************************************************//**
 * \file   Shapes.hpp
 * \brief  物体の形と、レイとの交差判定
 *********************************************************************/
#pragma once

#include "Math/Color.hpp"
#include "Math/Ray.hpp"
#include "Math/Vector3.hpp"

#include <cstdint>

enum class Surface : std::uint8_t
{
	Diffuse,	// ざらざらした面
	Mirror,		// 鏡
	Glass,		// ガラス
};

struct Sphere
{
	TE::Vector3 center;
	float radius;
	TE::Color color;
	Surface surface = Surface::Mirror;
};

// 長方形の板。角の一点と、そこから延びる直角な二辺で表す
struct Quad
{
	TE::Vector3 corner;
	TE::Vector3 edgeU;
	TE::Vector3 edgeV;
	TE::Color color;
	TE::Color emission; // 自分で出す光の強さ。書かなければ0
};

// 当たったらtrueを返し、tに交点までの距離を入れる
bool IntersectSphere(const TE::Ray& ray, const Sphere& sphere, float& t);

bool IntersectQuad(const TE::Ray& ray, const Quad& quad, float& t);

TE::Vector3 QuadNormal(const Quad& quad);
