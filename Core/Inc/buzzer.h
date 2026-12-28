#ifndef __BUZZER_H
#define __BUZZER_H

#include <stdint.h>

#define MELODY_FEED  0U
#define MELODY_PLAY  1U
#define MELODY_REMIND 2U
#define MELODY_HUNGRY 3U
#define MELODY_OK    4U
#define MELODY_MODE  5U

void Buzzer_Init(void);
void Buzzer_Play(uint8_t melody_id);
void Buzzer_Stop(void);
void Buzzer_Tick(void);
uint8_t Buzzer_IsPlaying(void);

#endif
