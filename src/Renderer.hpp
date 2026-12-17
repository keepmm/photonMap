/*****************************************************************//**
 * \file   Renderer.hpp
 * \brief  カメラからレイを飛ばして、シーンを画像にする
 *********************************************************************/
#pragma once

#include <vector>

class Image;
struct Photon;

/// @brief 画像の全部の画素を計算する
/// @param samples 1 画素あたりの回数
/// @param photons 渡すとフォトンから明るさを求める。nullptr なら直接光だけ
void Render(Image& image,int samples, const std::vector<Photon>* photons = nullptr);


// フォトンが当たった場所を点で描く。確認用
void RenderPhotons(Image& image, const std::vector<Photon>& photons);