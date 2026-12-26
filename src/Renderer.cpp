/*****************************************************************//**
 * \file   Renderer.cpp
 * \brief  実装。画素ごとに Trace を呼んで色を決める
 *********************************************************************/
#include "Renderer.hpp"

#include "Image.hpp"
#include "PhotonMap.hpp"
#include "Scatter.hpp"
#include "Scene.hpp"
#include "Shapes.hpp"

#include "Core/JobSystem.hpp"
#include "Math/Math.hpp"

#include <cstdint>

namespace
{
	constexpr float kEstimateRadius = 0.05f;	// フォトンを集める半径
	constexpr float kCausticRadius  = 0.03f;	// 集光のフォトンを集める半径。小さいほど輪郭がくっきりする
	constexpr int kMaxDepth = 16;				// 反射と屈折を追う回数の上限
	const TE::Vector3 kEye{ 0.0f,0.0f,-3.0f };
	constexpr float kHalfFov = 0.5f;			// 画角。tan(画角 / 2)

	TE::Color DirectLight(const Hit& hit,
		TE::RandomGenerator& random)
	{
		// 光源の上の点をランダムに一つ選ぶ
		const Quad& light = GetLight();
		const TE::Vector3 lightPoint = light.corner +
			light.edgeU * random.Value() + light.edgeV * random.Value();
		const TE::Vector3 lightNormal = QuadNormal(light);
		const float lightArea = TE::Vector3::Cross(light.edgeU, light.edgeV).Magnitude();

		// 交点から光源への向きと距離
		const TE::Vector3 toLight = lightPoint - hit.position;
		const float distance = toLight.Magnitude();
		const TE::Vector3 direction = toLight / distance;

		// 面と光源がどれだけ向き合ってるか
		// 0以下なら裏側なので届かない
		const float cosSurface = TE::Vector3::Dot(hit.normal, direction);
		const float cosLight = TE::Vector3::Dot(lightNormal, -direction);
		if (cosSurface <= 0.0f || cosLight <= 0.0f)
		{
			return TE::Color::black;
		}

		// 途中に物体があれば影
		// 自分の面に当たらないように
		// 始点を少し浮かせる
		const TE::Vector3 origin = hit.position + hit.normal * kRayOffset;
		const TE::Ray shadowRay(origin, lightPoint - origin);
		Hit blocker;
		if (Intersect(shadowRay, blocker) && blocker.t < distance - kRayOffset * 2.0f)
		{
			return TE::Color::black;
		}

		const TE::Color brdf = hit.color / TE::Mathf::PI;
		return brdf * light.emission * (cosSurface * cosLight * lightArea / (distance * distance));
	}

	// 他の面で跳ね返ってから届く光(間接光)を求める
	TE::Color FinalGather(const Hit& hit,
		TE::RandomGenerator& random, const PhotonMap& photonMap)
	{
		// 面から周りへランダムな向きに
		// 一本だけレイを飛ばす
		TE::Ray ray(hit.position + hit.normal * kRayOffset,
			SampleCosine(hit.normal, random));

		// 選ばれやすさで割ると、cosとπが約分されて反射率だけが残る
		TE::Color throughput = hit.color;
		for (int depth = 0; depth < kMaxDepth; ++depth)
		{
			// 光源に当たった分は、直接光と集光でもう数えているので足さない
			Hit next;
			if (!Intersect(ray, next) ||
				next.emission.MaxColorComponent() > 0.0f)
			{
				return TE::Color::black;
			}

			// 当たった面がこちらへ出している明るさを
			// フォトンマップで調べる
			if (next.surface == Surface::Diffuse)
			{
				return throughput *
					photonMap.EstimateRadiance(next, kEstimateRadius);
			}

			// 鏡とガラスは通り抜けて、その先の面を見る
			throughput = throughput * next.color;
			ray = ScatterSpecular(ray, next, random);
		}
		return TE::Color::black;
	}

	/// @brief 画面上の 1 点の色を求める
	TE::Color Trace(float u, float v, TE::RandomGenerator& random,
		const PhotonMap* photonMap, const PhotonMap* causticMap)
	{
		// カメラからレイを作る。
		// エンジンの座標は左手系で、X が右、Y が上、Z が奥。v は下向きなので、上下を反転する
		const float px = (u * 2.0f - 1.0f) * kHalfFov;
		const float py = (1.0f - v * 2.0f) * kHalfFov;
		TE::Ray ray(kEye, { px, py, 1.0f });

		TE::Color throughput = TE::Color::white;
		for (int depth = 0; depth < kMaxDepth; ++depth)
		{
			Hit hit;
			if (!Intersect(ray, hit))
			{
				return TE::Color::black;
			}

			// 光源が見えているときは、その明るさをそのまま返す
			if (hit.emission.MaxColorComponent() > 0.0f)
			{
				return throughput * hit.emission;
			}

			if (hit.surface == Surface::Diffuse)
			{
				// 両方のマップがあれば、光を通り道で三つに分けて求め、最後に足す
				if (photonMap != nullptr && causticMap != nullptr)
				{
					const TE::Color direct = DirectLight(hit, random);
					const TE::Color caustic = causticMap->EstimateRadiance(hit, kCausticRadius);
					const TE::Color indirect = FinalGather(hit, random, *photonMap);
					return throughput * (direct + caustic + indirect);
				}


				if (photonMap != nullptr)
				{
					return throughput * photonMap->EstimateRadiance(hit, kEstimateRadius);
				}
				return throughput * DirectLight(hit, random);
			}

			throughput = throughput * hit.color;
			ray = ScatterSpecular(ray, hit, random);
		}
		return TE::Color::black;
	}
}

void Render(Image& image, int samples, const PhotonMap* photonMap, const PhotonMap* causticMap)
{
	// 行ごとにスレッドへ配る。自分の行にしか書かないので、ロックは要らない
	TE::ParallelFor(static_cast<std::uint32_t>(image.Height()), 1, [&](std::uint32_t begin, std::uint32_t end)
		{
			for (std::uint32_t y = begin; y < end; ++y)
			{
				// 行番号をシードにすると、スレッドの割り当てが変わっても毎回同じ絵になる
				TE::RandomGenerator random(y);

				for (int x = 0; x < image.Width(); ++x)
				{
					// 画素の中で少しずつ位置をずらして平均すると、輪郭のギザギザが消える
					TE::Color sum = TE::Color::black;
					for (int i = 0; i < samples; ++i)
					{
						const float u = (static_cast<float>(x) + random.Value()) / static_cast<float>(image.Width());
						const float v = (static_cast<float>(y) + random.Value()) / static_cast<float>(image.Height());
						sum = sum + Trace(u, v, random, photonMap,causticMap);
					}
					image.At(x, static_cast<int>(y)) = sum / static_cast<float>(samples);
				}
			}
		});
}


void RenderPhotons(Image& image, const std::vector<Photon>& photons)
{
	for (const Photon& photon : photons)
	{
		// カメラから見て、フォトンとの間に物体があれば見えない
		const TE::Vector3 toPhoton = photon.position - kEye;
		const TE::Ray ray(kEye, toPhoton);
		Hit hit;
		if (Intersect(ray, hit) && hit.t < toPhoton.Magnitude() - kRayOffset * 2.0f)
		{
			continue;
		}

		// Trace でレイを作ったときの逆の計算をして、画面のどこに写るかを求める
		const float u = (toPhoton.x / toPhoton.z / kHalfFov + 1.0f) * 0.5f;
		const float v = (1.0f - toPhoton.y / toPhoton.z / kHalfFov) * 0.5f;
		const int x = TE::Mathf::FloorToInt(u * static_cast<float>(image.Width()));
		const int y = TE::Mathf::FloorToInt(v * static_cast<float>(image.Height()));
		if (x < 0 || x >= image.Width() || y < 0 || y >= image.Height())
		{
			continue;
		}

		// 放射束はとても小さいので、色味だけ取り出して見やすい明るさにする。重なるほど明るくなる
		const TE::Color tint = photon.power / photon.power.MaxColorComponent();
		image.At(x, y) = image.At(x, y) + tint * 0.2f;
	}
}