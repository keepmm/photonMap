/*****************************************************************//**
 * \file   Scene.hpp
 * \brief  置いてある物体と、レイが最初に当たる場所の検索
 *********************************************************************/
#pragma once

#include "Math/Mathf.hpp"
#include "Math/Ray.hpp"
#include "Math/Vector3.hpp"
#include "Math/Color.hpp"
#include "Shapes.hpp"

// レイが当たった場所の情報
struct Hit
{
	float t = TE::Mathf::Infinity;
	TE::Vector3 position;
	TE::Vector3 normal;
	TE::Color color;
	TE::Color emission;
	Surface surface = Surface::Diffuse;
};

const Quad& GetLight();

// 一番近い交点をhitに入れる。何にも当たらなければfalse
bool Intersect(const TE::Ray& ray, Hit& hit);
