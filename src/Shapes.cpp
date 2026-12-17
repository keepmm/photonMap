/*****************************************************************//**
 * \file   Shapes.cpp
 * \brief  実装
 *********************************************************************/
#include "Shapes.hpp"

bool IntersectSphere(const TE::Ray& ray, const Sphere& sphere, float& t)
{
	const TE::Vector3 oc = ray.origin - sphere.center;
	const float b = TE::Vector3::Dot(oc, ray.direction);
	const float c = TE::Vector3::Dot(oc, oc) - sphere.radius * sphere.radius;
	const float discriminant = b * b - c;
	if (discriminant < 0.0f)
	{
		return false;
	}

	// 解は二つあるが、手前の交点がほしいのでマイナスの方を使う
	const float root = TE::Mathf::Sqrt(discriminant);
	t = -b - root;
	if (t <= 0.0f)
	{
		// 手前の交点が後ろにあるなら
		// 球の中にいる。出ていく側の交点を使う
		t = -b + root;
	}
	return t > 0.0f;
}

bool IntersectQuad(const TE::Ray& ray, const Quad& quad, float& t)
{
	// レイが板と並行なら当たらない
	const TE::Vector3 normal = QuadNormal(quad);
	const float denominator = TE::Vector3::Dot(normal, ray.direction);
	if (TE::Mathf::Abs(denominator) < 1e-6f)
	{
		return false;
	}

	// 板を無限に広げた平面との交点
	t = TE::Vector3::Dot(quad.corner - ray.origin, normal) / denominator;
	if (t <= 0.0f)
	{
		return false;
	}

	// 交点が辺のどのあたりか。両方とも０～１なら板の中
	const TE::Vector3 local = ray.GetPoint(t) - quad.corner;
	const float a = TE::Vector3::Dot(local, quad.edgeU) /
		quad.edgeU.SqrMagnitude();
	const float b = TE::Vector3::Dot(local, quad.edgeV) /
		quad.edgeV.SqrMagnitude();
	return a >= 0.0f && a <= 1.0f && b >= 0.0f && b <= 1.0f;
}

TE::Vector3 QuadNormal(const Quad& quad)
{
	return TE::Vector3::Cross(quad.edgeU, quad.edgeV).Normalized();
}
