#include "PhotonMap.hpp"

#include "Scatter.hpp"
#include "Scene.hpp"

#include "Math/Math.hpp"

namespace
{
	constexpr int kMaxBounces = 16;
	constexpr float kMaxPlaneDistance = 1e-2f;	// 同じ面の上とみなす、面からのずれ
}

std::vector<Photon> TracePhotons(int count, TE::RandomGenerator& random)
{
	const Quad& light = GetLight();
	const TE::Vector3 lightNormal = QuadNormal(light);
	const float lightArea = TE::Vector3::Cross(light.edgeU, light.edgeV).Magnitude();

	// 光源全体の光の量を、飛ばす数で等分する
	const TE::Color photonPower = light.emission *
		(TE::Mathf::PI * lightArea / static_cast<float>(count));

	std::vector<Photon> photons;
	for (int i = 0; i < count; ++i)
	{
		// 光源の上のランダムな点から
		// ランダムな向きへ飛ばす
		const TE::Vector3 start = light.corner + light.edgeU * random.Value() + light.edgeV * random.Value();
		TE::Ray ray(start + lightNormal * kRayOffset,
			SampleCosine(lightNormal, random));
		TE::Color power = photonPower;


		for (int bounce = 0; bounce < kMaxBounces; ++bounce)
		{
			// 箱の外へ出たか、光源に戻ったら終わり
			Hit hit;
			if (!Intersect(ray, hit) || hit.emission.MaxColorComponent() > 0.0f)
			{
				break;
			}
			// 鏡とガラスには記録せず、向きだけ変えて進む
			if (hit.surface != Surface::Diffuse)
			{
				power = power * hit.color;
				ray = ScatterSpecular(ray, hit, random);
				continue;
			}

			photons.push_back({ hit.position,-ray.direction,power });

			// ロアシアンルーレット。
			// 反射率の確率で跳ね返り、外れたら吸収されて終わり
			const float survive = hit.color.MaxColorComponent();
			if (random.Value() >= survive)
			{
				break;
			}
			power = power * hit.color / survive;
			ray = TE::Ray(hit.position + hit.normal * kRayOffset,
				SampleCosine(hit.normal, random));
		}
	}

	return photons;
}

TE::Color EstimateRadiance(const std::vector<Photon>& photons, const Hit& hit, float radius)
{
	TE::Color flux = TE::Color::black;
	for (const Photon& photon : photons)
	{
		// 半径の外は数えない。平方根は重いので、２乗のまま比べる
		const TE::Vector3 offset = photon.position - hit.position;
		if (offset.SqrMagnitude() > radius * radius)
		{
			continue;
		}

		// 角の近くで、隣の壁に当たったフォトンまで数えないようにする
		if (TE::Mathf::Abs(TE::Vector3::Dot(offset, hit.normal)) > kMaxPlaneDistance)
		{
			continue;
		}

		// 面の裏側から来たフォトンは数えない
		if (TE::Vector3::Dot(photon.direction, hit.normal) <= 0.0f)
		{
			continue;
		}

		// 最終的な光力を加算
		flux = flux + photon.power;
	}

	// 光の量の合計を円の面積で割り、BRDF(色 / π) を掛ける
	const float area = TE::Mathf::PI * radius * radius;
	const TE::Color BRDF = hit.color / TE::Mathf::PI;
	return BRDF * flux / area;
}
