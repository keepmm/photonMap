#include "PhotonMap.hpp"

#include "Scatter.hpp"
#include "Scene.hpp"

#include "Math/Math.hpp"

#include <algorithm>
#include <utility>

namespace
{
	constexpr int kMaxBounces = 16;
	constexpr float kMaxPlaneDistance = 1e-2f;	// 同じ面の上とみなす、面からのずれ

	// hitの明るさに数えてよいフォトンか
	bool IsNearby(const Photon& photon, const Hit& hit, float radius)
	{
		// 半径の外は数えない。平方根は重いので、二乗のまま比べる
				// 半径の外は数えない。平方根は重いので、２乗のまま比べる
		const TE::Vector3 offset = photon.position - hit.position;
		if (offset.SqrMagnitude() > radius * radius)
		{
			return false;
		}

		// 角の近くで、隣の壁に当たったフォトンまで数えないようにする
		if (TE::Mathf::Abs(TE::Vector3::Dot(offset, hit.normal)) > kMaxPlaneDistance)
		{
			return false;
		}

		// 面の裏側から来たフォトンは数えない
		return TE::Vector3::Dot(photon.direction, hit.normal) > 0.0f;
	}

	TE::Color ToRadiance(const TE::Color& flux, const Hit& hit, float radius)
	{
		const float area = TE::Mathf::PI * radius * radius;
		const TE::Color brdf = hit.color / TE::Mathf::PI;
		return brdf * flux / area;
	}
}

std::vector<Photon> TracePhotons(int count, TE::RandomGenerator& random, PhotonKind kind)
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
		bool passedSpecular = false;	// 鏡かガラスを通ったか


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
				passedSpecular = true;
				continue;
			}

			// 集光用は、鏡やガラスを通って当たった面で終わり
			// 一度も通っていなければただの直接光だから記録しない
			if (kind == PhotonKind::Caustic)
			{
				if (passedSpecular)
				{
					photons.push_back({ hit.position,-ray.direction,power });
				}
				break;
			}

			photons.push_back({ hit.position,-ray.direction,power });

			// ロシアンルーレット。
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

PhotonMap::PhotonMap(std::vector<Photon> photons)
	: m_Photons(std::move(photons))
{
	Build(0, static_cast<int>(m_Photons.size()));
}

// beginからend - 1までを木にする。真ん中が節、その左が左の子、右が右の子になる
void PhotonMap::Build(int begin, int end)
{
	if (end - begin <= 1)
	{
		return;
	}

	// 範囲を囲む箱を求める
	TE::Vector3 boxMin = m_Photons[begin].position;
	TE::Vector3 boxMax = boxMin;
	for (int i = begin + 1; i < end; ++i)
	{
		boxMin = TE::Vector3::Min(boxMin, m_Photons[i].position);
		boxMax = TE::Vector3::Max(boxMax, m_Photons[i].position);
	}

	// 一番長い軸で分ける
	const TE::Vector3 size = boxMax - boxMin;
	int axis = 0;
	if (size[1] > size[axis]) { axis = 1; }
	if (size[2] > size[axis]) { axis = 2; }

	// 真ん中の順位のフォトンを中央に置き、小さいものを左、大きいものを右に集める
	const int middle = (begin + end) / 2;
	std::nth_element(
		m_Photons.begin() + begin, m_Photons.begin() + middle, m_Photons.begin() + end,
		[axis](const Photon& a, const Photon& b) { return a.position[axis] < b.position[axis]; });
	m_Photons[middle].splitAxis = axis;

	Build(begin, middle);
	Build(middle + 1, end);
}

void PhotonMap::Gather(int begin, int end, const Hit& hit, float radius, TE::Color& flux) const
{
	if (begin >= end)
	{
		return;
	}

	const int middle = (begin + end) / 2;
	const Photon& photon = m_Photons[middle];
	if (IsNearby(photon, hit, radius))
	{
		flux = flux + photon.power;
	}

	// 分けた面までの距離。半径の範囲が面をまたがなければ、反対側は見なくてよい
	const float distance = hit.position[photon.splitAxis] - photon.position[photon.splitAxis];
	if (distance <= radius)
	{
		Gather(begin, middle, hit, radius, flux);
	}
	if (distance >= -radius)
	{
		Gather(middle + 1, end, hit, radius, flux);
	}
}

TE::Color PhotonMap::EstimateRadiance(const Hit& hit, float radius) const
{
	TE::Color flux = TE::Color::black;
	Gather(0, static_cast<int>(m_Photons.size()), hit, radius, flux);
	return ToRadiance(flux, hit, radius);
}