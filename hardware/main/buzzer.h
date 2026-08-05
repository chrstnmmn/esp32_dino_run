#ifndef BUZZER_H
#define BUZZER_H

#define BUZZER_GPIO 4

void buzzer_init(void);
void buzzer_play_jump(void);
void buzzer_play_highscore(void);
void buzzer_play_death(void);
void buzzer_stop(void);

#endif