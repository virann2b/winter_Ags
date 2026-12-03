#pragma once
#include "../UIBase.h"

class FriendManager;

//¢Š«’†‚Ì‚¨—F’B‚Ì“ªã‚ÉHPƒo[‚ğo‚·
class FriendStatusUI : public UIBase
{
public:

	FriendStatusUI(const FriendManager& friendManager);
	~FriendStatusUI(void) override = default;

	//•`‰æ
	void Draw(void) override;

private:

#pragma region ’è”

	//HPƒo[‚Ì‘å‚«‚³
	static constexpr int BAR_WIDTH = 100;
	static constexpr int BAR_HEIGHT = 10;

	//F
	static constexpr unsigned int BACK_COLOR = 0x202020;	//”wŒi
	static constexpr unsigned int HP_COLOR = 0x40e060;		//HPi“G‚ÌÔ‚Æ‹æ•Ê‚µ‚Ä—Îj
	static constexpr unsigned int FRAME_COLOR = 0xffffff;	//˜g

#pragma endregion

	//‚¨—F’B‚ÌŠÇ—
	const FriendManager& friendManager;
};
