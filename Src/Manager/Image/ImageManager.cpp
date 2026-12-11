#include "ImageManager.h"

#include <fstream>
#include <algorithm>
#include <cstdlib>

#include "../../pch.h"
#include "../../Utility/Utility.h"

ImageManager* ImageManager::ins = nullptr;

ImageManager::ImageManager(void) :
	images(),
	emptyImage(),
	missingIds()
{
}

void ImageManager::Init(void)
{
	std::ifstream ifs(TABLE_PATH);

	if (!ifs)
	{
	#ifdef _DEBUG
		printfDx("画像テーブルの読み込みに失敗しました : %s\n", TABLE_PATH);
	#endif
		return;
	}

	std::string line;
	while (std::getline(ifs, line))
	{
		// 改行コードの\rが残っていたら消す
		if (!line.empty() && line.back() == '\r') { line.pop_back(); }

		// 空行は飛ばす
		if (line.empty()) { continue; }

		std::vector<std::string> cols = Split(line, ',');

		// 列が足りない行は飛ばす
		if ((int)cols.size() < COL_MAX) { continue; }
		if (cols[COL_ID].empty() || cols[COL_PATH].empty()) { continue; }

		const int divX = std::max(1, std::atoi(cols[COL_DIV_X].c_str()));
		const int divY = std::max(1, std::atoi(cols[COL_DIV_Y].c_str()));

		LoadImageData(cols[COL_ID], cols[COL_PATH], cols[COL_TYPE], divX, divY);
	}
}

void ImageManager::LoadImageData(const std::string& id, const std::string& path, const std::string& type, int divX, int divY)
{
	// 同じIDは後から読み込まない
	if (images.contains(id)) { return; }

	ImageData data;

	if (type == "Div")
	{
		// 画像全体の大きさから1コマの大きさを求める
		const int whole = LoadGraph(path.c_str());
		int wholeX = 0, wholeY = 0;
		if (whole != -1)
		{
			GetGraphSize(whole, &wholeX, &wholeY);
			DeleteGraph(whole);
		}

		const int num = divX * divY;
		data.divX = divX;
		data.divY = divY;
		data.sizeX = wholeX / divX;
		data.sizeY = wholeY / divY;
		data.divHandles.assign(num, -1);

		if (whole != -1 && data.sizeX > 0 && data.sizeY > 0)
		{
			LoadDivGraph(path.c_str(), num, divX, divY, data.sizeX, data.sizeY, data.divHandles.data());
			data.handle = data.divHandles[0];
		}
	}
	else
	{
		// Single
		data.handle = LoadGraph(path.c_str());
		if (data.handle != -1) { GetGraphSize(data.handle, &data.sizeX, &data.sizeY); }
	}

#ifdef _DEBUG
	// 読み込み失敗（パスの間違いなど）
	if (data.handle == -1) { printfDx("画像の読み込みに失敗しました : %s\n", path.c_str()); }
#endif

	images.emplace(id, std::move(data));
}

const ImageManager::ImageData& ImageManager::GetImage(const std::string& id) const
{
	auto it = images.find(id);
	if (it == images.end())
	{
	#ifdef _DEBUG
		// 同じIDは1回だけ表示する
		if (missingIds.insert(id).second) { printfDx("画像IDが見つかりません : %s\n", id.c_str()); }
	#endif
		return emptyImage;
	}
	return it->second;
}

void ImageManager::Release(void)
{
	for (auto& [id, data] : images)
	{
		if (data.divHandles.empty())
		{
			if (data.handle != -1) { DeleteGraph(data.handle); }
		}
		else
		{
			for (int h : data.divHandles) { if (h != -1) { DeleteGraph(h); } }
		}
	}
	images.clear();
}
