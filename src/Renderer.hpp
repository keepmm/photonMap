/*****************************************************************//**
 * \file   Renderer.hpp
 * \brief  カメラからレイを飛ばして、シーンを画像にする
 *********************************************************************/
#pragma once

#include <vector>

class Image;
class PhotonMap;
struct Photon;

/// @param photonMap 渡すとフォトンから明るさを求める。nullptr なら直接光だけ
/// @param causticMap photonMap と一緒に渡すと、直接光、集光、間接光を分けて求めて足す
void Render(Image& image, int samples, const PhotonMap* photonMap = nullptr,
	const PhotonMap* causticMap = nullptr);

// フォトンが当たった場所を点で描く。確認用
void RenderPhotons(Image& image, const std::vector<Photon>& photons);