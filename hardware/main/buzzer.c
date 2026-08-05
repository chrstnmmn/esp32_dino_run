#include "buzzer.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include <stddef.h>
#include <stdint.h>

#define BUZZER_TIMER LEDC_TIMER_0
#define BUZZER_CHANNEL LEDC_CHANNEL_0
#define BUZZER_MODE LEDC_LOW_SPEED_MODE
#define BUZZER_DUTY_RES LEDC_TIMER_10_BIT
#define BUZZER_DUTY_50 512 // 50% of 2^10, gives a clean square wave

typedef struct
{
  uint16_t freq_hz; // 0 = rest/silence
  uint16_t duration_ms;
} buzzer_note_t;

// --- Melodies ---
static const buzzer_note_t melody_jump[] = {
    {1400, 40},
};

static const buzzer_note_t melody_highscore[] = {
    {880, 80},
    {0, 20},
    {1175, 80},
    {0, 20},
    {1568, 140},
};

static const buzzer_note_t melody_death[] = {
    {600, 100},
    {450, 100},
    {300, 180},
};

static esp_timer_handle_t buzzer_timer;
static const buzzer_note_t *current_melody = NULL;
static int current_len = 0;
static int current_idx = 0;

static void tone_on(uint16_t freq_hz)
{
  if (freq_hz == 0)
  {
    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, 0);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
    return;
  }
  ledc_set_freq(BUZZER_MODE, BUZZER_TIMER, freq_hz);
  ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, BUZZER_DUTY_50);
  ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

static void tone_off(void)
{
  ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, 0);
  ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

static void buzzer_timer_cb(void *arg)
{
  current_idx++;
  if (current_melody == NULL || current_idx >= current_len)
  {
    tone_off();
    current_melody = NULL;
    return;
  }

  const buzzer_note_t *note = &current_melody[current_idx];
  tone_on(note->freq_hz);
  esp_timer_start_once(buzzer_timer, (uint64_t)note->duration_ms * 1000);
}

static void play_melody(const buzzer_note_t *melody, int len)
{
  // Stop whatever is currently playing so the new sound takes priority.
  // (Returns an error if nothing was running - that's fine, ignore it.)
  esp_timer_stop(buzzer_timer);

  current_melody = melody;
  current_len = len;
  current_idx = 0;

  tone_on(melody[0].freq_hz);
  esp_timer_start_once(buzzer_timer, (uint64_t)melody[0].duration_ms * 1000);
}

void buzzer_init(void)
{
  ledc_timer_config_t timer_cfg = {
      .speed_mode = BUZZER_MODE,
      .duty_resolution = BUZZER_DUTY_RES,
      .timer_num = BUZZER_TIMER,
      .freq_hz = 1000, // placeholder, overwritten per-note
      .clk_cfg = LEDC_AUTO_CLK,
  };
  ledc_timer_config(&timer_cfg);

  ledc_channel_config_t channel_cfg = {
      .gpio_num = BUZZER_GPIO,
      .speed_mode = BUZZER_MODE,
      .channel = BUZZER_CHANNEL,
      .intr_type = LEDC_INTR_DISABLE,
      .timer_sel = BUZZER_TIMER,
      .duty = 0,
      .hpoint = 0,
  };
  ledc_channel_config(&channel_cfg);

  const esp_timer_create_args_t timer_args = {
      .callback = &buzzer_timer_cb,
      .name = "buzzer_note",
  };
  esp_timer_create(&timer_args, &buzzer_timer);
}

void buzzer_play_jump(void)
{
  play_melody(melody_jump, sizeof(melody_jump) / sizeof(melody_jump[0]));
}

void buzzer_play_highscore(void)
{
  play_melody(melody_highscore, sizeof(melody_highscore) / sizeof(melody_highscore[0]));
}

void buzzer_play_death(void)
{
  play_melody(melody_death, sizeof(melody_death) / sizeof(melody_death[0]));
}

void buzzer_stop(void)
{
  esp_timer_stop(buzzer_timer);
  tone_off();
  current_melody = NULL;
}