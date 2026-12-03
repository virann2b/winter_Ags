#include "PlayerRecruitState.h"

PlayerRecruitState::PlayerRecruitState(
	std::function<void(void)> RecruitStart,
	std::function<void(void)> RecruitUpdate,
	std::function<void(void)> RecruitRelease
)
	:
	RecruitStart(RecruitStart),
	RecruitUpdate(RecruitUpdate),
	RecruitRelease(RecruitRelease)
{
}

void PlayerRecruitState::Enter(void)
{
	RecruitStart();
}

void PlayerRecruitState::Update(void)
{
	RecruitUpdate();
}

void PlayerRecruitState::Exit(void)
{
	//“r’†‚Å’†’f‚³‚ê‚Ä‚à•K‚¸ŒãŽn––‚·‚é
	RecruitRelease();
}
