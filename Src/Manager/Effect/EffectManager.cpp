#include "EffectManager.h"

#include <algorithm>
#include <fstream>
#include <cstdlib>

#include "../../pch.h"

#include "../TimeScale/TimeScale.h"
#include "../../Utility/Utility.h"

EffectManager* EffectManager::ins = nullptr;

EffectManager::EffectManager(void) :
	resources(),
	missingIds(),
	playHandles()
{
}

void EffectManager::Init(void)
{
	std::ifstream ifs(TABLE_PATH);

	if (!ifs)
	{
	#ifdef _DEBUG
		printfDx("エフェクトテーブルの読み込みに失敗しました : %s\n", TABLE_PATH);
	#endif
		return;
	}

	std::string line;
	while (std::getline(ifs, line))
	{
		//改行コードの\rが残っていたら消す
		if (!line.empty() && line.back() == '\r') { line.pop_back(); }

		//空行は飛ばす
		if (line.empty()) { continue; }

		std::vector<std::string> cols = Split(line, ',');

		//IDとパスが無い行は飛ばす
		if ((int)cols.size() <= COL_PATH) { continue; }
		const std::string& id = cols[COL_ID];
		const std::string& path = cols[COL_PATH];
		if (id.empty() || path.empty()) { continue; }

		//同じIDは後から読み込まない
		if (resources.contains(id)) { continue; }

		//大きさ（書かれていなければ初期値）
		float size = DEFAULT_SIZE;
		if ((int)cols.size() > COL_SIZE && !cols[COL_SIZE].empty())
		{
			size = (float)std::atof(cols[COL_SIZE].c_str());
			if (size <= 0.0f) { size = DEFAULT_SIZE; }
		}

		//読み込み（大きさもここで反映）
		const int res = LoadEffekseerEffect(path.c_str(), size);

	#ifdef _DEBUG
		//読み込み失敗（パスの間違いなど）
		if (res == -1) { printfDx("エフェクトの読み込みに失敗しました : %s\n", path.c_str()); }
	#endif

		resources.emplace(id, res);
	}
}

void EffectManager::Release(void)
{
	//再生中のものを止める
	StopAll();

	//読み込んだエフェクトを削除
	for (auto& [id, res] : resources)
	{
		if (res != -1) { DeleteEffekseerEffect(res); }
	}
	resources.clear();
}

int EffectManager::Play(const std::string& id, const Vector3& pos, const Vector3& rot, float scale)
{
	//表に無いIDは再生しない
	auto it = resources.find(id);
	if (it == resources.end())
	{
	#ifdef _DEBUG
		//同じIDは1回だけ表示する
		if (missingIds.insert(id).second) { printfDx("エフェクトIDが見つかりません : %s\n", id.c_str()); }
	#endif
		return -1;
	}

	//読み込みに失敗しているものは再生しない
	const int res = it->second;
	if (res == -1) { return -1; }

	//再生
	const int handle = PlayEffekseer3DEffect(res);
	if (handle == -1) { return -1; }

	//位置・回転・大きさ
	SetPosPlayingEffekseer3DEffect(handle, pos.x, pos.y, pos.z);
	SetRotationPlayingEffekseer3DEffect(handle, rot.x, rot.y, rot.z);
	SetScalePlayingEffekseer3DEffect(handle, scale, scale, scale);

	//今の時間倍率で再生
	SetSpeedPlayingEffekseer3DEffect(handle, TimeScale::Get());

	//管理リストに追加
	playHandles.emplace_back(handle);

	return handle;
}

void EffectManager::SetPos(int playHandle, const Vector3& pos)
{
	if (playHandle == -1) { return; }
	SetPosPlayingEffekseer3DEffect(playHandle, pos.x, pos.y, pos.z);
}

void EffectManager::SetRot(int playHandle, const Vector3& rot)
{
	if (playHandle == -1) { return; }
	SetRotationPlayingEffekseer3DEffect(playHandle, rot.x, rot.y, rot.z);
}

void EffectManager::SetScale(int playHandle, float scale)
{
	if (playHandle == -1) { return; }
	SetScalePlayingEffekseer3DEffect(playHandle, scale, scale, scale);
}

bool EffectManager::IsPlaying(int playHandle) const
{
	if (playHandle == -1) { return false; }

	//0なら再生中
	return IsEffekseer3DEffectPlaying(playHandle) == 0;
}

void EffectManager::Stop(int playHandle)
{
	if (playHandle == -1) { return; }

	StopEffekseer3DEffect(playHandle);

	//管理リストから外す
	playHandles.erase(std::remove(playHandles.begin(), playHandles.end(), playHandle), playHandles.end());
}

void EffectManager::StopAll(void)
{
	//管理リストに関係なく、再生中のエフェクトをすべて止める
	Effekseer::ManagerRef manager = GetEffekseer3DManager();
	if (manager != nullptr) { manager->StopAllEffects(); }
	playHandles.clear();

	//停止はUpdateEffekseer3Dで反映されるので、一時停止中でもここで1回進めて確実に消す
	UpdateEffekseer3D();

	//シーンをまたいで一時停止が残らないように解除
	isPause_ = false;
}

void EffectManager::Update(void)
{
	if (isPause_) { return; }

	//再生が終わったものを管理リストから外す
	playHandles.erase(
		std::remove_if(playHandles.begin(), playHandles.end(),
			[](int handle) { return IsEffekseer3DEffectPlaying(handle) != 0; }),
		playHandles.end());

	//時間倍率（スロー・ヒットストップ）を反映
	const float speed = TimeScale::Get();
	for (int handle : playHandles) { SetSpeedPlayingEffekseer3DEffect(handle, speed); }

	//全エフェクトを進める
	UpdateEffekseer3D();
}

void EffectManager::Draw(void)
{
	DrawEffekseer3D();
}
