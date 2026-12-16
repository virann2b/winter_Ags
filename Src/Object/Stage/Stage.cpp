#include "Stage.h"
#include "../Common/Collider/MeshCollider.h"

#include <DxLib.h>

Stage::Stage()
{
}

void Stage::Load(void)
{
	//モデル読み込み
	trans.LoadModel("Stage/Stage2");
	trans.pos = Vector3( 0,-150,0 );
	trans.scale = 4.0f;

	//描画ON
	SetIsDraw(true);

	//重力・移動OFF
	SetGravityFlg(false);
	SetDynamicFlg(false);

	//押し出しON
	SetPushFlg(true);

	//描画限定判定
	SetIgnoreDrawFocus(true);
	//デバッグ表示OFF
	SetColliderDebugDraw(false);

	//コライダー追加
	AddCollider(new MeshCollider(COLLIDER_TAG::Stage, trans.model));
}

bool Stage::IsLineHit(const Vector3& start, const Vector3& end, Vector3& hitPos)
{
	if (trans.model < 0) { return false; }

	//初めて使うときに当たり判定の準備をする（ステージは動かないので1回だけ）
	if (!isCollSetup_)
	{
		MV1SetupCollInfo(trans.model, -1, 8, 8, 8);
		isCollSetup_ = true;
	}

	//線とステージのポリゴンの当たり判定
	const MV1_COLL_RESULT_POLY hit = MV1CollCheck_Line(trans.model, -1, start.ToVECTOR(), end.ToVECTOR());
	if (!hit.HitFlag) { return false; }

	hitPos = Vector3(hit.HitPosition);
	return true;
}
