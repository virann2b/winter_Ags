#pragma once
#include"../Common/ActorBase/ActorBase.h"

class Stage : public ActorBase
{

public:

	Stage();
	~Stage() override = default;

	void Load(void) override;

	//start から end までの線がステージに当たるか（当たったら hitPos に当たった位置）
	bool IsLineHit(const Vector3& start, const Vector3& end, Vector3& hitPos);

private:

	//線の判定の準備ができているか
	bool isCollSetup_ = false;
};

