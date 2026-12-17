#include "EnemyAttackReadyState.h"

#include "../../../Manager/TimeScale/TimeScale.h"

EnemyAttackReadyState::EnemyAttackReadyState(
	std::function<void(void)> onEnter,
	std::function<void(void)> faceTarget,
	std::function<void(void)> changeAttackState,
	float readyFrame)
	:
	onEnter(onEnter),
	faceTarget(faceTarget),
	changeAttackState(changeAttackState),
	readyFrame(readyFrame)
{
}

void EnemyAttackReadyState::Enter(void)
{
	readyCounter = readyFrame;

	//‚»‚Ìê‚Å~‚Ü‚Á‚Ä\‚¦A‘Šè‚Ì•û‚ğŒü‚­
	onEnter();
	faceTarget();
}

void EnemyAttackReadyState::Update(void)
{
	//€”õ’†‚Í‘Šè‚Ì•û‚ğŒü‚«‘±‚¯‚é
	faceTarget();

	//ŠÔ‚ª—ˆ‚½‚çUŒ‚‚Ö
	readyCounter -= TimeScale::Get();
	if (readyCounter <= 0.0f) { changeAttackState(); }
}
