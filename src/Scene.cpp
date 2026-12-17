/*****************************************************************//**
 * \file   Scene.cpp
 * \brief  実装
 *********************************************************************/
#include "Scene.hpp"

#include "Shapes.hpp"

namespace
{
	// 物体の配置。このファイルの外からは Intersect を通して使う
	const TE::Color kWhite{ 0.75f, 0.75f, 0.75f };
	const TE::Color kRed{ 0.75f, 0.2f, 0.2f };
	const TE::Color kGreen{ 0.2f, 0.7f, 0.25f };

	const Sphere kSpheres[] =
	{
		{ { -0.45f, -0.6f, 0.3f }, 0.4f,{ 0.95f, 0.95f, 0.95f }, Surface::Mirror },
		{ { 0.45f, -0.6f, -0.3f }, 0.4f,{ 1.0f, 1.0f, 1.0f }, Surface::Glass },
	};

	// 天井より少し下へ置く。法線は下向き
	const Quad kLight{
		{-0.3f,0.999f,-0.3f},
		{0.6f,0.0f,0.0f},
		{0.0f,0.0f,0.6f},
		TE::Color::black,
		{15.0f,15.0f,15.0f}
	};

	const Quad kQuads[] =
	{
		{ { -1.0f, -1.0f, -1.0f },{ 2.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 2.0f }, kWhite },	// 床
		{ { -1.0f, 1.0f, -1.0f },{ 2.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 2.0f }, kWhite },		// 天井
		{ { -1.0f, -1.0f, 1.0f },{ 2.0f, 0.0f, 0.0f },{ 0.0f, 2.0f, 0.0f }, kWhite },		// 奥
		{ { -1.0f, -1.0f, -1.0f },{ 0.0f, 0.0f, 2.0f },{ 0.0f, 2.0f, 0.0f }, kRed },		// 左
		{ { 1.0f, -1.0f, -1.0f },{ 0.0f, 0.0f, 2.0f },{ 0.0f, 2.0f, 0.0f }, kGreen },		// 右
		kLight
	};
}

bool Intersect(const TE::Ray& ray, Hit& hit)
{
	hit = Hit{};
	bool found = false;
	float t = 0.0f;

	for (const Sphere& sphere : kSpheres)
	{
		if (IntersectSphere(ray, sphere, t) && t < hit.t)
		{
			found = true;
			hit.t = t;
			hit.position = ray.GetPoint(t);
			hit.normal = (hit.position - sphere.center) / sphere.radius;
			hit.color = sphere.color;
			hit.surface = sphere.surface;
		}
	}

	for (const Quad& quad : kQuads)
	{
		if (IntersectQuad(ray, quad, t) && t < hit.t)
		{
			found = true;
			hit.t = t;
			hit.position = ray.GetPoint(t);
			hit.normal = QuadNormal(quad);
			hit.color = quad.color;
			hit.emission = quad.emission;

			// 板は両面から見えるので、法線をレイが来た側に向ける
			if (TE::Vector3::Dot(hit.normal, ray.direction) > 0.0f)
			{
				hit.normal = -hit.normal;
			}
		}
	}
	return found;
}

const Quad& GetLight()
{
	return kLight;
}