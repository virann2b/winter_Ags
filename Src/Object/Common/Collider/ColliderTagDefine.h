#pragma once

// 形状列挙型定義
enum class COLLIDER_SHAPE
{
	None = -1,

	Line,
	Sphere,
	Capsule,
	Box,
	Mesh,
	XzCircle,
	Screen,
};

// コライダータグ列挙型定義
enum class COLLIDER_TAG
{
	None = -1,

	Player,
	PlayerSword,
	PlayerLargeAttack,

	Enemy,
	Enemy_ChilbiPunch,

	PlayerSkill,
	EnemySkill,

	Stage,

	DebugObject,

	Friend,			//お友達の体（プレイヤー系）
	FriendPunch,	//お友達のパンチ（プレイヤー系）
};