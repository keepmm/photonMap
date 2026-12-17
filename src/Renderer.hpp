/*****************************************************************//**
 * \file   Renderer.hpp
 * \brief  カメラからレイを飛ばして、シーンを画像にする
 *********************************************************************/
#pragma once

#include <vector>

class Image;
struct Photon;

/// @brief 画像の全部の画素を計算する
/// @note  先に TE::JobSystem を開始しておくと、全部のスレッドで手分けする
void Render(Image& image);


// フォトンが当たった場所を点で描く。確認用
void RenderPhotons(Image& image, const std::vector<Photon>& photons);