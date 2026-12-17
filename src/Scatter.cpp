#include "Scatter.hpp"

#include "Scene.hpp"

#include "Math/Math.hpp"

namespace
{
	constexpr float kGlassIor = 1.5f;	// ガラスの屈折率

	// 鏡の反射
	TE::Vector3 Reflect(const TE::Vector3& direction, const TE::Vector3& normal)
	{
		return direction - normal * (2.0f * TE::Vector3::Dot(direction, normal));
	}
}

TE::Ray ScatterSpecular(const TE::Ray& ray, const Hit& hit, TE::RandomGenerator& random)
{
	// 球の法線はいつも外向き。レイと逆向きなら外から入るところ、同じ向きなら中から出るところ
	const bool entering = TE::Vector3::Dot(ray.direction, hit.normal) < 0.0f;
	const TE::Vector3 normal = entering ? hit.normal : -hit.normal;

	const TE::Ray reflected(hit.position + normal * kRayOffset, Reflect(ray.direction, normal));
	if (hit.surface == Surface::Mirror)
	{
		return reflected;
	}

	// スネルの法則。etaは「今いる側の屈折率 / 進む先の屈折率」
	const float eta = entering ? 1.0f / kGlassIor : kGlassIor;
	const float cosIn = -TE::Vector3::Dot(ray.direction, normal);
	const float sinOutSquared = eta * eta * (1.0f - cosIn * cosIn);
	if (sinOutSquared >= 1.0f)
	{
		return reflected;	// 全反射
	}
	const float cosOut = TE::Mathf::Sqrt(1.0f - sinOutSquared);

	// フレネルの式。光のうち、反射する割合を求める
	const float rs = (eta * cosIn - cosOut) / (eta * cosIn + cosOut);
	const float rp = (cosIn - eta * cosOut) / (cosIn + eta * cosOut);
	const float reflectance = 0.5f * (rs * rs + rp * rp);

	// 反射と屈折のどちらか片方を、割合に合わせてランダムに選ぶ
	if (random.Value() < reflectance)
	{
		return reflected;
	}

	// 屈折したレイは面の向こう側へ進むので、始点も向こう側へずらす
	const TE::Vector3 refracted = ray.direction * eta + normal * (eta * cosIn - cosOut);
	return TE::Ray(hit.position - normal * kRayOffset, refracted);
}

TE::Vector3 SampleCosine(const TE::Vector3& normal, TE::RandomGenerator& random)
{
	// 半径1の円の中から一様に点を選び、真上の半球へ持ち上げる
	const float angle = 2.0f * TE::Mathf::PI * random.Value();
	const float radiusSquared = random.Value();
	const float radius = TE::Mathf::Sqrt(radiusSquared);
	const float height = TE::Mathf::Sqrt(1.0f - radiusSquared);

	// 法線と直角に交わる2本の軸を作る。法線とほぼ平行な軸から作ると外積が0になるので避ける
	const TE::Vector3 helper = TE::Mathf::Abs(normal.x) > 0.9f ? TE::Vector3::up : TE::Vector3::right;
	const TE::Vector3 tangent = TE::Vector3::Cross(helper, normal).Normalized();
	const TE::Vector3 bitangent = TE::Vector3::Cross(normal, tangent);

	return tangent * (radius * TE::Mathf::Cos(angle))
		+ bitangent * (radius * TE::Mathf::Sin(angle))
		+ normal * height;
}