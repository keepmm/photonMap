/*****************************************************************//**
 * \file   main.cpp
 * \brief  フォトンマッピングの入口。描画して、時間を測り、画像を保存する
 *********************************************************************/
#include "Image.hpp"
#include "PhotonMap.hpp"
#include "Scatter.hpp"
#include "Renderer.hpp"

#include "Core/JobSystem.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

namespace
{
	constexpr int kWidth = 512;
	constexpr int kHeight = 512;
	constexpr int kPhotonCount = 200000;
}

int main()
{
	// 既定のワーカー数はゲーム向けに 7 本までなので、レンダリングでは全部のコアを使うように指定する
	const std::uint32_t cores = std::max(2u, std::thread::hardware_concurrency());
	TE::JobSystemScope jobs(cores - 1);

	Image image(kWidth, kHeight);
	const auto start = std::chrono::steady_clock::now();
	Render(image);
	const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
	std::printf("render: %.3f s (%u threads)\n", elapsed.count(), TE::JobSystem::ThreadCount());

	const char* path = PM_OUTPUT_DIR "/out.bmp";
	if (!image.SaveBmp(path))
	{
		std::fprintf(stderr, "failed to write %s\n", path);
		return 1;
	}
	std::printf("wrote %s\n", path);

	// フォトンを飛ばして、当たった場所を別の画像に描く
	TE::RandomGenerator random(12345);
	const std::vector<Photon> photons =
		TracePhotons(kPhotonCount, random);
	std::printf("photons: %zu\n", photons.size());

	Image photonImage(kWidth, kHeight);
	RenderPhotons(photonImage, photons);
	const char* photonPath = PM_OUTPUT_DIR "/photons.bmp";
	if (!photonImage.SaveBmp(photonPath))
	{
		std::fprintf(stderr, "failed to write %s\n", photonPath);
		return 1;
	}
	std::printf("wrote %s\n", photonPath);
	return 0;
}
