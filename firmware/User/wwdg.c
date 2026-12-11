#include "wwdg.h"
WWDG_HandleTypeDef hwwdg;

void wwdg_init(void)
{
	__HAL_RCC_WWDG_CLK_ENABLE();

	hwwdg.Instance = WWDG;
	hwwdg.Init.Counter = 0x7fU;
	hwwdg.Init.Window = 0x5fU;
	hwwdg.Init.EWIMode = WWDG_EWI_DISABLE;
	hwwdg.Init.Prescaler = WWDG_PRESCALER_8;
	HAL_WWDG_Init(&hwwdg);
	return;
}
