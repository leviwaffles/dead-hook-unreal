#pragma once
#include "GameFramework/HUD.h"
#include "DHHud.generated.h"

/** Speed at the wheel and what E does; nothing else on the screen. */
UCLASS()
class ADHHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
