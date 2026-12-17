/*****************************************************************//**
 * \file   Image.hpp
 * \brief  レンダリング結果をためて、BMP に書き出す
 *********************************************************************/
#pragma once

#include "Math/Color.hpp"

#include <filesystem>
#include <vector>

/// @brief リニアな色の画像。左上が (0, 0)
class Image
{
public:
	Image(int width, int height);

	int Width() const { return m_Width; }
	int Height() const { return m_Height; }

	TE::Color& At(int x, int y) { return m_Pixels[static_cast<std::size_t>(y) * m_Width + x]; }
	const TE::Color& At(int x, int y) const { return m_Pixels[static_cast<std::size_t>(y) * m_Width + x]; }

	/// @brief sRGB に直して 24 ビットの BMP で保存する。フォルダが無ければ作る
	/// @note  1 より明るい色は白に張り付く。計算に失敗した画素（NaN や無限大）はマゼンタになる
	bool SaveBmp(const std::filesystem::path& path) const;

private:
	int m_Width;
	int m_Height;
	std::vector<TE::Color> m_Pixels;
};
