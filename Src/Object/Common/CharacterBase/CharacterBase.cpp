#include "CharacterBase.h"

#include <stdexcept>
#include <algorithm>

#include "../../../Application/Application.h"

#include "../../../Manager/Effect/EffectManager.h"
#include "../../../Manager/TimeScale/TimeScale.h"
#include "../../../Manager/Image/ImageManager.h"

#include "CharacterStateBase.h"
#include "../Collider/ColliderBase.h"

#include "../AnimationController/AnimationController.h"

CharacterBase::CharacterBase() :
	ActorBase(),

	state(-1),
	stateMap(),
	invincibleCounter(0.0f),
	anime(nullptr)
{
	// キャラクターは移動範囲を制限する
	isMoveLimit_ = true;
}

CharacterBase::CharacterBase(const std::string& parameterPath):
	ActorBase(parameterPath),

	state(0),
	stateMap(),
	invincibleCounter(0.0f),
	anime(nullptr)
{
	// キャラクターは移動範囲を制限する
	isMoveLimit_ = true;
}

void CharacterBase::InitStatus(int maxHp, int maxMp)
{
	//体力と魔力の初期設定
	status.maxHp = maxHp;
	status.hp = maxHp;

	status.maxMp = maxMp;
	status.mp = maxMp;
}

bool CharacterBase::TakeDamage(int damage)
{
	if (!GetJudgeFlg()) { return false; }

	//無敵中はダメージを受けない
	//無敵中はダメージを受けない（被弾後の無敵時間を使うキャラだけ。敵は今までどおり受ける）
	if (invincibleFrame > 0.0f && IsInvincible()) { return false; }

	//体力減少
	status.hp = status.hp - damage;
	if (status.hp <= 0) { status.hp = 0; }

	//被弾後の無敵時間（設定しているキャラだけ）
	if (invincibleFrame > 0.0f) { StartInvincible(invincibleFrame); }

	return true;
}

void CharacterBase::AddHp(int recovery)
{
	//体力に回復量を加算
	status.hp = status.hp + recovery;
	if (status.hp >= status.maxHp) { status.hp = status.maxHp; }
}

void CharacterBase::AddMp(int recovery)
{
	status.mp = status.mp + recovery;
	if (status.mp >= status.maxMp) { status.mp = status.maxMp; }

	//エフェクトが再生されていな時のみ
	if (!Eff::GetIns().IsPlaying(addMpEffect))
	{
		addMpEffect = Eff::GetIns().Play("AddMp", trans.pos);
	}
}

bool CharacterBase::UseMp(int cost)
{
	//魔力が足りない場合使用不可
	if (status.mp < cost) { return false; }

	status.mp -= cost;
	
	return true;
}

void CharacterBase::BaseUpdate(void)
{
	// ステートの更新（行動停止中は止める）
	if (!stateMap.empty() && !IsActionStop()) {
		stateMap.at(state)->OtherStateConditionsUpdate();
		stateMap.at(state)->Update();
		for (std::pair<const int, CharacterStateBase*>& s : stateMap) { s.second->AlwaysUpdate(); }
	}

	// アニメーション更新（アニメーション停止中は止める）
	if (anime && !IsAnimeStop()) {
		anime->Update();
		trans.animationOffset = anime->GetPositionCorrection();
	}

	//無敵時間の更新と点滅（無敵時間を使うキャラだけ）
	if (invincibleFrame > 0.0f && trans.model != -1 && invincibleCounter > 0.0f)
	{
		invincibleCounter = (std::max)(invincibleCounter - TimeScale::Get(), 0.0f);

		//一定間隔で薄くする・戻すを繰り返す（終わったら必ず元に戻す）
		const bool isBlinkOff_ = static_cast<int>(invincibleCounter / INVINCIBLE_BLINK_INTERVAL) % 2 == 0;
		MV1SetOpacityRate(trans.model, (isBlinkOff_ && invincibleCounter > 0.0f) ? INVINCIBLE_BLINK_ALPHA : 1.0f);
	}

	//ノックバックで動かして、少しずつ止める
	if (knockbackVel != 0.0f)
	{
		trans.pos += knockbackVel * TimeScale::Get();

		const float speed = knockbackVel.Length();
		const float next = speed - KNOCKBACK_DECEL * TimeScale::Get();
		knockbackVel = (next > 0.0f) ? knockbackVel * (next / speed) : Vector3();
	}
}

void CharacterBase::BaseRelease(void)
{
	// ステート管理用マップの解放
	for (auto& s : stateMap) {
		if (s.second) { delete s.second; s.second = nullptr; }
	}
	stateMap.clear();

	// アニメーションコントローラーの解放（使われていたら）
	if (anime) {
		anime->Release();
		delete anime;
		anime = nullptr;
	}
}

void CharacterBase::BaseDraw(void)
{
	//丸影の描画（隠している間は描かない）
	if (!isShadowHide_) { DrawShadow(); }
}

void CharacterBase::DrawShadow(void)
{
	const int handle = Img::GetIns().GetImage("Shadow").handle;
	if (handle == -1) { return; }

	//足元の高さ（地面に接するコライダーの下端）
	const float footY = trans.pos.y + shadowFootY;

	//接地中は足元の高さを地面とする
	if (isGround || !isShadowGroundSet_)
	{
		shadowGroundY = footY;
		isShadowGroundSet_ = true;
	}

	//地面から離れるほど小さく・薄くする
	const float height = (std::max)(footY - shadowGroundY, 0.0f);
	const float rate = (std::max)(1.0f - height / SHADOW_FADE_HEIGHT, SHADOW_MIN_RATE);
	const float half = shadowSize * 0.5f * rate;
	const int alpha = static_cast<int>(SHADOW_ALPHA * rate);

	//地面に水平な四角形
	const float x = trans.pos.x;
	const float y = shadowGroundY + SHADOW_OFFSET_Y;
	const float z = trans.pos.z;

	const VECTOR corner[4] =
	{
		VGet(x - half, y, z + half),	//左奥
		VGet(x + half, y, z + half),	//右奥
		VGet(x - half, y, z - half),	//左手前
		VGet(x + half, y, z - half),	//右手前
	};
	const float uv[4][2] = { {0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f} };
	const int index[6] = { 0, 1, 2, 2, 1, 3 };

	VERTEX3D vertex[6];
	for (int i = 0; i < 6; ++i)
	{
		const int c = index[i];
		vertex[i].pos = corner[c];
		vertex[i].norm = VGet(0.0f, 1.0f, 0.0f);
		vertex[i].dif = GetColorU8(255, 255, 255, 255);
		vertex[i].spc = GetColorU8(0, 0, 0, 0);
		vertex[i].u = uv[c][0];
		vertex[i].v = uv[c][1];
		vertex[i].su = 0.0f;
		vertex[i].sv = 0.0f;
	}

	//影はライトの影響を受けない・奥行きは書き込まない（重なった影やモデルを隠さない）
	SetUseLighting(false);
	SetWriteZBuffer3D(false);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

	DrawPolygon3D(vertex, 2, handle, true);

	//設定を元に戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(true);
	SetUseLighting(true);
}

void CharacterBase::EffectUpdate(void)
{
	//MP回復エフェクト座標更新
	if (Eff::GetIns().IsPlaying(addMpEffect))
	{
		Eff::GetIns().SetPos(addMpEffect, trans.pos);
	}
}

#pragma region ステート管理関数

void CharacterBase::AddState(int stateNum, CharacterStateBase* stateIns)
{
	// 自分の状態に遷移させる関数ポインタをセット
	stateIns->SetOwnChangeStatePtr([this, stateNum]() { ChangeState(stateNum); });

	// 現在自分の状態かどうかを返す関数ポインタをセット
	stateIns->SetIsOwnStatePtr([this, stateNum]() { return state == stateNum; });

	// 格納
	stateMap.emplace(stateNum, stateIns);
}

void CharacterBase::RegisterStateTransition(int beforeState, int afterState)
{
	GetStateIns(beforeState).AddOtherStateCondition([this, afterState]() { GetStateIns(afterState).OwnStateConditionUpdate(); });
}

void CharacterBase::ChangeState(int nextState)
{
	const int prevState = state;

	// 遷移前のステートの終了処理を呼び出す
	if (stateMap.contains(state)) { stateMap.at(state)->Exit(); }

	// 遷移
	state = nextState;

	OnChangeState(prevState, nextState);

	// 遷移後のステートの初期化処理を呼び出す
	if (stateMap.contains(state)) { stateMap.at(state)->Enter(); }
}

CharacterStateBase& CharacterBase::GetStateIns(int state)
{
	auto it = stateMap.find(state);
	if (it != stateMap.end()) { return *(it->second); }
	else { throw std::runtime_error("指定のステートインスタンスが見つかりません"); }
}

#pragma endregion


#pragma region アニメーションコントローラー

void CharacterBase::CreateAnimationController(void) { if (anime == nullptr) anime = new AnimationController(trans.model); }

void CharacterBase::AddInFbxAnimation(int inFbxMaxIndex, float speed, const bool* const loop)
{
	for (int index = 0; index < inFbxMaxIndex; index++) {
		anime->AddInFbx(index, speed, (loop != nullptr) ? loop[index] : true, index);
	}
}

void CharacterBase::AddInFbxAnimation(int inFbxMaxIndex, const float* const speed, const bool* const loop)
{
	for (int index = 0; index < inFbxMaxIndex; index++) {
		anime->AddInFbx(index, speed[index], (loop != nullptr) ? loop[index] : true, index);
	}
}

void CharacterBase::AddAnimation(int index, float speed, bool loop, const char* filePath)
{
	anime->Add(index, speed, loop, filePath);
}

void CharacterBase::AnimePlay(int type, signed char loop)
{
	anime->Play(type, loop);
}

bool CharacterBase::IsAnimeEnd(void) const { return anime->IsAnimEnd(); }

float CharacterBase::GetAnimeRatio(void) const { return anime->GetAnimeRatio(); }

float CharacterBase::GetAnimeTotalTime(void) const { return anime->GetAnimeTotalTime(); }

int CharacterBase::GetAnimePlayType(void)const { return anime->GetAnimePlayType(); }

float CharacterBase::GetAnimeStep(void)const { return anime->GetAnimeStep(); }

void CharacterBase::SetAnimeStep(float step) { anime->SetAnimeStep(step); }

bool CharacterBase::SetPositionCorrectionFrame(const std::string& frameName) { return anime->SetPositionCorrectionFrame(frameName); }

void CharacterBase::SetPositionCorrection(bool enabled) { anime->SetPositionCorrection(enabled); }

#pragma endregion
void CharacterBase::StartKnockback(const Vector3& attackerPos, float power)
{
	if (power <= 0.0f) { return; }

	//押されても動かない状態（弱点硬直中など）は飛ばない
	if (GetPushWeight() == ColliderBase::PUSH_WEIGHT_IMMOVABLE) { return; }

	//水平のみ：攻撃してきた位置から離れる向き
	Vector3 dir = trans.pos - attackerPos;
	dir.y = 0.0f;
	if (dir == 0.0f) { return; }
	dir.Normalize();

	//重さを反映（重いほど飛ばない。プレイヤー（重さ0）と通常の敵は弱めない）
	const float weight = static_cast<float>(GetPushWeight());
	const float rate = (weight > KNOCKBACK_BASE_WEIGHT) ? KNOCKBACK_BASE_WEIGHT / weight : 1.0f;

	knockbackVel = dir * (power * rate);
}
