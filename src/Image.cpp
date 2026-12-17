/*****************************************************************//**
 * \file   Image.cpp
 * \brief  実装
 *********************************************************************/
#include "Image.hpp"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <system_error>

namespace
{
	// BMP の数値は下の桁から並べる決まり
	void Put32(std::vector<std::uint8_t>& buffer, std::size_t offset, std::uint32_t value)
	{
		for (int i = 0; i < 4; ++i)
		{
			buffer[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
		}
	}

	TE::Color32 ToDisplayColor(const TE::Color& color)
	{
		// 0 割りなどで壊れた画素は、黒に紛れると気付けないので目立つ色にする
		if (!std::isfinite(color.r) || !std::isfinite(color.g) || !std::isfinite(color.b))
		{
			return TE::Color32::FromColor(TE::Color::magenta);
		}
		return TE::Color32::FromColor(color.Gamma());
	}
}

Image::Image(int width, int height)
	: m_Width(width)
	, m_Height(height)
	, m_Pixels(static_cast<std::size_t>(width) * height, TE::Color::black)
{
}

bool Image::SaveBmp(const std::filesystem::path& path) const
{
	// 1 行のバイト数は 4 の倍数に切り上げる決まり
	constexpr std::size_t kHeaderSize = 54;
	const std::size_t rowSize = (static_cast<std::size_t>(m_Width) * 3 + 3) / 4 * 4;
	const std::size_t dataSize = rowSize * m_Height;
	std::vector<std::uint8_t> buffer(kHeaderSize + dataSize, 0);

	// ファイルヘッダーと情報ヘッダー。書かない項目は 0 のままでよい
	buffer[0] = 'B';
	buffer[1] = 'M';
	Put32(buffer, 2, static_cast<std::uint32_t>(buffer.size()));
	Put32(buffer, 10, static_cast<std::uint32_t>(kHeaderSize));
	Put32(buffer, 14, 40);
	Put32(buffer, 18, static_cast<std::uint32_t>(m_Width));
	Put32(buffer, 22, static_cast<std::uint32_t>(m_Height));
	buffer[26] = 1;		// プレーン数
	buffer[28] = 24;	// 1 画素のビット数
	Put32(buffer, 34, static_cast<std::uint32_t>(dataSize));

	// BMP は下の行から、色は青・緑・赤の順に並ぶ
	for (int y = 0; y < m_Height; ++y)
	{
		std::uint8_t* row = buffer.data() + kHeaderSize + rowSize * (m_Height - 1 - y);
		for (int x = 0; x < m_Width; ++x)
		{
			const TE::Color32 color = ToDisplayColor(At(x, y));
			row[x * 3 + 0] = color.b;
			row[x * 3 + 1] = color.g;
			row[x * 3 + 2] = color.r;
		}
	}

	// フォルダが作れなかったときは、この後のファイルを開くところで失敗する
	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);

	std::ofstream file(path, std::ios::binary);
	file.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
	file.close();
	return !file.fail();
}
