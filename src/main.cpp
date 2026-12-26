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
	constexpr int kCausticCount = 1000000;	// 集光用に飛ばすフォトンの数

	void FAILED(const char* path)
	{
		std::fprintf(stderr, "failed to write %s\n", path);
	}

	void SUCCESS(const char* path)
	{
		std::printf("wrote %s\n", path);
	}
}

int main()
{
	// 既定のワーカー数はゲーム向けに 7 本までなので、レンダリングでは全部のコアを使うように指定する
	const std::uint32_t cores = std::max(2u, std::thread::hardware_concurrency());
	TE::JobSystemScope jobs(cores - 1);

	Image image(kWidth, kHeight);
	const auto start = std::chrono::steady_clock::now();
	Render(image,64);
	const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
	std::printf("render: %.3f s (%u threads)\n", elapsed.count(), TE::JobSystem::ThreadCount());

	const char* path = PM_OUTPUT_DIR "/out.bmp";
	if (!image.SaveBmp(path))
	{
		FAILED(path);
		return 1;
	}
	SUCCESS(path);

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
		FAILED(photonPath);
		return 1;
	}
	SUCCESS(photonPath);

	// フォトンをkd-treeに並べる
	const auto buildStart = std::chrono::steady_clock::now();
	const PhotonMap photonMap(photons);
	const std::chrono::duration<double> buildElapsed =
		std::chrono::steady_clock::now() - buildStart;
	std::printf("build : %.3f s\n", buildElapsed.count());

	// フォトンから明るさを求めた絵
	Image estimateImage(kWidth, kHeight);
	const auto estimateStart = std::chrono::steady_clock::now();
	// Imageを描画
	Render(estimateImage, 4, &photonMap);
	const std::chrono::duration<double> estimateElapsed = std::chrono::steady_clock::now() - estimateStart;
	std::printf("estimate: %.3f s\n", estimateElapsed.count());

	// ファイル名指定
	const char* estimatePath = PM_OUTPUT_DIR "/estimate.bmp";
	// 指定したPathにImageで焼いたBMPを保存
	if (!estimateImage.SaveBmp(estimatePath))
	{
		// 失敗出力
		FAILED(estimatePath);
		return 1;
	}

	// 集光だけのフォトンマップを作る
	const std::vector<Photon> causticPhotons =
		TracePhotons(kCausticCount, random,
			PhotonKind::Caustic);
	std::printf("caustics: %zu\n", causticPhotons.size());
	const PhotonMap causticMap(causticPhotons);

	// 直接光、集光、間接光を足した、仕上げの絵
	Image finalImage(kWidth, kHeight);
	const auto finalStart = std::chrono::steady_clock::now();
	Render(finalImage, 64, &photonMap, &causticMap);
	const std::chrono::duration<double> finalElapsed = std::chrono::steady_clock::now() - finalStart;
	std::printf("final: %.3f s\n", finalElapsed.count());

	const char* finalPath = PM_OUTPUT_DIR "/final.bmp";
	if (!finalImage.SaveBmp(finalPath))
	{
		FAILED(finalPath);
		return 1;
	}
	SUCCESS(finalPath);

	// 成功出力
	SUCCESS(estimatePath);
	return 0;
}
