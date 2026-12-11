#include "iwdg.h"
IWDG_HandleTypeDef hiwdg;

void iwdg_init(uint32_t Prescaler, uint32_t Reload)
{
	hiwdg.Instance = IWDG;
	hiwdg.Init.Prescaler = Prescaler;
	hiwdg.Init.Reload = Reload;
	HAL_IWDG_Init(&hiwdg);
	return;
}
