#include "EnemySkillCastState.h"

EnemySkillCastState::EnemySkillCastState(
	std::function<void(void)> onEnter,
	std::function<void(void)> faceTarget,
	std::function<bool(void)> isCasting,
	std::function<void(void)> changeIdleState)
	:
	onEnter(onEnter),
	faceTarget(faceTarget),
	isCasting(isCasting),
	changeIdleState(changeIdleState)
{
}

void EnemySkillCastState::Enter(void)
{
	//‚»‚Ìê‚Å~‚Ü‚Á‚ÄA‘Šè‚Ì•û‚ğŒü‚­
	onEnter();
	faceTarget();
}

void EnemySkillCastState::Update(void)
{
	//Œ‚‚¿I‚í‚Á‚½‚ç‘Ò‹@‚Ö
	if (!isCasting())
	{
		changeIdleState();
		return;
	}

	//‰r¥’†‚Í‘Šè‚Ì•û‚ğŒü‚«‘±‚¯‚é
	faceTarget();
}
