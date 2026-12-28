#ifndef __PET_ANIM_H
#define __PET_ANIM_H

#include <stdint.h>

#define PET_STATE_IDLE    0U
#define PET_STATE_HAPPY   1U
#define PET_STATE_EATING  2U
#define PET_STATE_HUNGRY  3U
#define PET_STATE_SLEEP   4U
#define PET_STATE_REMIND  5U
#define PET_STATE_SETTING 6U

void Anim_Init(void);
void Anim_Render(uint32_t frame);

#endif
