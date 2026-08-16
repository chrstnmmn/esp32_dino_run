## main.c

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "u8g2.h"
#include "esp_mac.h"

#include "controls.h"
#include "display.h"
#include "title_screen.h"
#include "game_over.h"
#include "buzzer.h"
#include "wifi_app.h"
#include "ws_client.h"
#include "main_game.h"

typedef enum
{
    STATE_TITLE,
    STATE_PLAYING,
    STATE_GAME_OVER
} game_state_t;

void app_main(void)
{
    printf("Starting Spawner-based Game Engine...\n");

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    printf("\n========================================\n");
    printf("  ESP32 Wi-Fi MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    printf("========================================\n\n");

    // Initialize Wi-Fi Connection to Laptop Hotspot
    wifi_init_sta();

    // Wait until Wi-Fi obtains an IP address
    printf("Waiting for Wi-Fi IP address...\n");
    while (!wifi_is_connected()) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    // Start WebSocket Client Task
    ws_client_start();

    printf("Starting Spawner-based Game Engine...\n");

    controls_init();
    buzzer_init();

    u8g2_t u8g2;
    display_init(&u8g2);

    game_state_t state = STATE_TITLE;
    GameSession session = {.score = 0, .highscore = 0, .new_highscore_played = false};

    while (1)
    {
        bool jump = controls_is_jump_pressed();
        bool crouch = controls_is_crouch_pressed();

        // --- State: Title Screen ---
        if (state == STATE_TITLE)
        {
            title_screen_draw(&u8g2);
            if (jump)
            {
                state = STATE_PLAYING;
                main_game_start(&session);
                vTaskDelay(pdMS_TO_TICKS(300));
            }
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        // --- State: Game Over ---
        if (state == STATE_GAME_OVER)
        {
            game_over_draw(&u8g2);

            if (jump)
            {
                // Restart immediately
                state = STATE_PLAYING;
                main_game_start(&session);
                vTaskDelay(pdMS_TO_TICKS(300));
            }
            else if (crouch)
            {
                // Return to Title Screen
                state = STATE_TITLE;
                vTaskDelay(pdMS_TO_TICKS(300));
            }

            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        // --- State: Playing ---
        bool hit = main_game_update(&u8g2, &session, jump, crouch);
        if (hit)
        {
            state = STATE_GAME_OVER;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
```

## main_game.h

```c
#ifndef MAIN_GAME_H
#define MAIN_GAME_H

#include <stdbool.h>
#include "u8g2.h"

/* Tracks score/highscore for the current run. main.c owns the instance
 * (so highscore survives across restarts) and passes a pointer in. */
typedef struct
{
    int score;
    int highscore;
    bool new_highscore_played;
} GameSession;

/* Call once when transitioning TITLE/GAME_OVER -> PLAYING.
 * Resets the player + spawner + per-run score.
 * NOTE: session->highscore is intentionally left untouched so it
 * persists across runs — initialize it to 0 exactly once at startup. */
void main_game_start(GameSession *session);

/* Advances physics/spawner/score/collision by one tick and renders the frame.
 * Returns true if the player was hit this frame (caller should switch to
 * STATE_GAME_OVER). */
bool main_game_update(u8g2_t *u8g2, GameSession *session, bool jump_pressed, bool crouch_pressed);

#endif // MAIN_GAME_H

```

## main_game.c

```c
#include "main_game.h"

#include <stdio.h>

#include "player.h"
#include "spawner.h"
#include "spike.h"
#include "bird.h"
#include "display.h"
#include "buzzer.h"

/* ==========================================================================
 * Gameplay module.
 *
 * Owns the Player instance and drives one tick of STATE_PLAYING: physics,
 * spawning, scoring, difficulty scaling, collision checks, and rendering.
 * main.c never touches Player/Spike/Bird directly anymore — it only calls
 * main_game_start() and main_game_update().
 * ========================================================================== */

static Player s_player;
static int s_last_difficulty;

void main_game_start(GameSession *session)
{
    session->score = 0;
    session->new_highscore_played = false;
    // session->highscore deliberately NOT reset here — see main_game.h.

    s_last_difficulty = -1;

    player_init(&s_player);
    spawner_init();
}

static void update_score_and_difficulty(GameSession *session)
{
    Spike *spikes = spawner_get_spikes();
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active && !spikes[i].scored &&
            spikes[i].x + spikes[i].w < s_player.x)
        {
            spikes[i].scored = true;
            session->score++;
        }
    }

    Bird *birds = spawner_get_birds();
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active && !birds[i].scored &&
            birds[i].x + birds[i].w < s_player.x)
        {
            birds[i].scored = true;
            session->score++;
        }
    }

    int difficulty = session->score / 5;
    if (difficulty != s_last_difficulty)
    {
        spawner_set_difficulty(difficulty);
        s_last_difficulty = difficulty;
        printf("Score: %d, Difficulty: %d\n", session->score, difficulty);
    }

    if (session->score > session->highscore)
    {
        session->highscore = session->score;
        if (!session->new_highscore_played)
        {
            buzzer_play_highscore();
            session->new_highscore_played = true;
        }
    }
}

static bool check_collisions(void)
{
    Spike *spikes = spawner_get_spikes();
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active && spike_check_collision(&spikes[i], &s_player))
        {
            printf("\n>>> FATAL HIT! Player hit Spike [%d] <<<\n", i);
            return true;
        }
    }

    Bird *birds = spawner_get_birds();
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active && bird_check_collision(&birds[i], &s_player))
        {
            printf("\n>>> FATAL HIT! Player hit Bird [%d] <<<\n", i);
            return true;
        }
    }

    return false;
}

bool main_game_update(u8g2_t *u8g2, GameSession *session, bool jump_pressed, bool crouch_pressed)
{
    player_update(&s_player, jump_pressed, crouch_pressed);
    if (s_player.just_jumped)
    {
        buzzer_play_jump();
    }

    spawner_update();

    update_score_and_difficulty(session);

    bool hit = check_collisions();
    if (hit)
    {
        buzzer_play_death();
        printf("Game Over! Final Score: %d\n", session->score);
    }

    display_render_frame(u8g2,
                          s_player.x, s_player.y - s_player.h, s_player.w, s_player.h,
                          spawner_get_spikes(), MAX_SPIKES,
                          spawner_get_birds(), MAX_BIRDS,
                          session->score, session->new_highscore_played);

    return hit;
}
```

## game_over.h

```c
#ifndef GAME_OVER_H
#define GAME_OVER_H

#include "u8g2.h"

void game_over_draw(u8g2_t *u8g2);
void game_over_draw_animated(u8g2_t *u8g2, bool show_cta_prompt);

#endif
```

## game_over.c

```c
#include "game_over.h"
#include "esp_timer.h"

/* ========================================================================== */
/* SPRITE COORDINATES & DIMENSIONS                                            */
/* ========================================================================== */

#define TITLE_X 34
#define TITLE_Y 3
#define TITLE_WIDTH 60
#define TITLE_HEIGHT 30

#define CTA_X 29
#define CTA_Y 35
#define CTA_WIDTH 70
#define CTA_HEIGHT 21

#define GROUND_X 0
#define GROUND_Y 49
#define GROUND_WIDTH 128
#define GROUND_HEIGHT 15

/* ========================================================================== */
/* CROPPED BITMAP ASSETS (Stored in Flash / .rodata)                          */
/* ========================================================================== */

static const uint8_t image_Title_bits[] = {0xf0, 0x1f, 0xfc, 0x81, 0x0f, 0x8f, 0xff, 0x01, 0xf8, 0x1f, 0xfc, 0x83, 0x8f, 0x8f, 0xff, 0x01, 0xf8, 0x1f, 0xfc, 0x83, 0xcf, 0x8f, 0xff, 0x01, 0x78, 0x00, 0xfc, 0x87, 0xdf, 0x8f, 0x07, 0x00, 0x78, 0x00, 0xbe, 0x87, 0xff, 0x8f, 0x07, 0x00, 0x78, 0x00, 0x9e, 0x87, 0xff, 0x8f, 0x7f, 0x00, 0x78, 0x3c, 0xff, 0x8f, 0xff, 0x8f, 0x7f, 0x00, 0x78, 0x3c, 0xff, 0x8f, 0x77, 0x8f, 0x7f, 0x00, 0x78, 0x3c, 0xff, 0x8f, 0x77, 0x8f, 0x07, 0x00, 0x78, 0x3c, 0xff, 0x8f, 0x07, 0x8f, 0x07, 0x00, 0xf8, 0x3f, 0x1f, 0x8f, 0x07, 0x8f, 0xff, 0x01, 0xf8, 0x3f, 0x1f, 0x8f, 0x07, 0x8f, 0xff, 0x01, 0xf0, 0x3f, 0x1f, 0x8f, 0x07, 0x8f, 0xff, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x0f, 0x1f, 0x3e, 0xfe, 0x8f, 0xff, 0x01, 0xfe, 0x1f, 0x1f, 0x3e, 0xfe, 0x8f, 0xff, 0x03, 0xfe, 0x3f, 0x1f, 0x3e, 0xfe, 0x8f, 0xff, 0x07, 0xff, 0x3f, 0x1f, 0x3e, 0xfe, 0x8f, 0xff, 0x07, 0x3f, 0x3e, 0x1f, 0x3e, 0x1e, 0x80, 0xc7, 0x07, 0x1f, 0x3e, 0x1f, 0x3e, 0x1e, 0x80, 0xc7, 0x07, 0x1f, 0x3e, 0x1f, 0x3e, 0xfe, 0x83, 0xc7, 0x07, 0x1f, 0x3e, 0x1f, 0x3e, 0xfe, 0x87, 0xff, 0x03, 0x1f, 0x3e, 0x3f, 0x3f, 0xfe, 0x87, 0xff, 0x0f, 0x1f, 0x3e, 0x3e, 0x1f, 0xfe, 0x83, 0xff, 0x0f, 0x1f, 0x3e, 0x3e, 0x1f, 0x1e, 0x80, 0xff, 0x0f, 0x1f, 0x3e, 0xfc, 0x1f, 0x1e, 0x80, 0x87, 0x0f, 0xff, 0x3f, 0xfc, 0x0f, 0xfe, 0x8f, 0x87, 0x0f, 0xfe, 0x3f, 0xfc, 0x0f, 0xfe, 0x8f, 0x87, 0x0f, 0xfe, 0x1f, 0xf8, 0x07, 0xfe, 0x8f, 0x87, 0x0f, 0xfc, 0x0f, 0xf8, 0x07, 0xfe, 0x8f, 0x87, 0x0f};

static const uint8_t image_CTA_bits[] = {0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x1f, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x11, 0x00, 0x00, 0x10, 0x00, 0x00, 0x20, 0x00, 0x22, 0x41, 0xfa, 0x39, 0x30, 0x03, 0x65, 0x6c, 0xa6, 0x26, 0x51, 0x4a, 0x4a, 0x90, 0x04, 0x93, 0x22, 0x68, 0x22, 0x51, 0x4a, 0x4a, 0x90, 0x04, 0xf1, 0x24, 0x2e, 0x22, 0x51, 0x4a, 0x3a, 0x90, 0x04, 0x11, 0x28, 0x29, 0x22, 0x91, 0x4b, 0x0a, 0x20, 0x03, 0x61, 0x46, 0x2e, 0x24, 0x09, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x01, 0x00, 0x00, 0x40, 0x80, 0x00, 0x00, 0xa0, 0x20, 0x81, 0x2b, 0x93, 0x5c, 0x80, 0x19, 0x70, 0x89, 0x21, 0x41, 0x98, 0x94, 0xc2, 0x81, 0x24, 0x48, 0xa9, 0x20, 0x41, 0x88, 0x94, 0x42, 0x82, 0x24, 0x48, 0xa9, 0x20, 0x41, 0x88, 0x94, 0x42, 0x82, 0x24, 0x70, 0xa9, 0x20, 0x81, 0x0b, 0xe3, 0x5c, 0x02, 0x19, 0x40, 0x2e, 0x21, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x20, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x1f};

static const uint8_t image_Ground_bits[] = {0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x8e, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x66, 0x00, 0x00, 0x2f, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x2f, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x0c, 0x00, 0x28, 0x00, 0x00, 0xbf, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x08, 0x00, 0x18, 0x00, 0x08, 0xff, 0x07, 0x08, 0x80, 0x01, 0x00, 0x00, 0xc0, 0x02, 0x00, 0x00, 0x38, 0x00, 0x90, 0x00, 0x18, 0xff, 0x07, 0x4a, 0x00, 0x85, 0x00, 0x01, 0x80, 0x33, 0x00, 0x01, 0x10, 0x00, 0x52, 0x00, 0x10, 0xff, 0x07, 0x24, 0x00, 0x82, 0x80, 0x01, 0x00, 0x12, 0x00, 0x05, 0x10, 0x00, 0x54, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

/* ========================================================================== */
/* RENDER FUNCTIONS                                                           */
/* ========================================================================== */

void game_over_draw_animated(u8g2_t *u8g2, bool show_cta_prompt)
{
  if (u8g2 == NULL)
    return;

  u8g2_ClearBuffer(u8g2);
  u8g2_SetBitmapMode(u8g2, 1);
  u8g2_SetFontMode(u8g2, 1);

  // Title ("Game Over")
  u8g2_DrawXBM(u8g2, TITLE_X, TITLE_Y, TITLE_WIDTH, TITLE_HEIGHT, image_Title_bits);

  // CTA button (rendered conditionally for blinking effect)
  if (show_cta_prompt)
  {
    u8g2_DrawXBM(u8g2, CTA_X, CTA_Y, CTA_WIDTH, CTA_HEIGHT, image_CTA_bits);
  }

  // Ground layer
  u8g2_DrawXBM(u8g2, GROUND_X, GROUND_Y, GROUND_WIDTH, GROUND_HEIGHT, image_Ground_bits);

  u8g2_SendBuffer(u8g2);
}

void game_over_draw(u8g2_t *u8g2)
{
  // Blink the CTA prompt: on for 500ms, off for 500ms (matches title screen)
  bool show_cta_prompt = ((esp_timer_get_time() / 500000) % 2) == 0;
  game_over_draw_animated(u8g2, show_cta_prompt);
}
```

## spike.h

```c
#ifndef SPIKE_H
#define SPIKE_H

#include <stdbool.h>
#include "player.h"

typedef struct
{
  int x;
  int y;
  int w;
  int h;
  int speed;
  bool active;
  bool scored; // whether this obstacle has been counted for score
} Spike;

void spike_init(Spike *s);
void spike_update(Spike *s);
bool spike_check_collision(const Spike *s, const Player *p);

#endif
```

## spike.c

```c
#include "spike.h"

#define GROUND_Y 54

void spike_init(Spike *s)
{
    s->w = 8;
    s->h = 10;
    s->x = 0;
    s->y = GROUND_Y - s->h;
    s->speed = 3;
    s->active = true;
    s->scored = false;
}

void spike_update(Spike *s)
{
    s->x -= s->speed;
}

bool spike_check_collision(const Spike *s, const Player *p)
{
    int p_left = p->x;
    int p_right = p->x + p->w;
    int p_top = p->y - p->h;
    int p_bottom = p->y;

    int s_left = s->x;
    int s_right = s->x + s->w;
    int s_top = s->y;
    int s_bottom = s->y + s->h;

    return (p_right > s_left && p_left < s_right &&
            p_bottom > s_top && p_top < s_bottom);
}
```

## controls.h

```c
#ifndef CONTROLS_H
#define CONTROLS_H

#include <stdbool.h>

#define BTN_JUMP_PIN 16
#define BTN_CROUCH_PIN 17

void controls_init(void);
bool controls_is_jump_pressed(void);
bool controls_is_crouch_pressed(void);

// Network control setters
void controls_set_net_jump(bool pressed);
void controls_set_net_crouch(bool pressed);

#endif
```

## controls.c

```c
#include "controls.h"
#include "driver/gpio.h"

static volatile bool s_net_jump = false;
static volatile bool s_net_crouch = false;

void controls_init(void)
{
  gpio_set_direction(BTN_JUMP_PIN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BTN_JUMP_PIN, GPIO_FLOATING);

  gpio_set_direction(BTN_CROUCH_PIN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(BTN_CROUCH_PIN, GPIO_FLOATING);
}

void controls_set_net_jump(bool pressed)
{
  s_net_jump = pressed;
}

void controls_set_net_crouch(bool pressed)
{
  s_net_crouch = pressed;
}

bool controls_is_jump_pressed(void)
{
  bool gpio_pressed = (gpio_get_level(BTN_JUMP_PIN) == 0);
  return gpio_pressed || s_net_jump;
}

bool controls_is_crouch_pressed(void)
{
  bool gpio_pressed = (gpio_get_level(BTN_CROUCH_PIN) == 0);
  return gpio_pressed || s_net_crouch;
}
```

## display.h

```c
#ifndef DISPLAY_H
#define DISPLAY_H

#include "u8g2.h"
#include "spike.h"
#include "bird.h"

void display_init(u8g2_t *u8g2);
void display_render_frame(u8g2_t *u8g2,
                          int player_x, int player_y, int player_w, int player_h,
                          const Spike *spikes, int spike_count,
                          const Bird *birds, int bird_count,
                          int score, bool is_new_highscore);

#endif
```

## display.c

```c
#include "display.h"
#include "u8g2_esp32_hal.h"
#include "esp_timer.h"
#include <stdio.h>

#define PIN_CS 32
#define PIN_DC 33
#define PIN_RESET 25
#define PIN_MOSI 26
#define PIN_CLK 27

void display_init(u8g2_t *u8g2)
{
    u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.spi.cs = PIN_CS;
    u8g2_esp32_hal.dc = PIN_DC;
    u8g2_esp32_hal.reset = PIN_RESET;
    u8g2_esp32_hal.bus.spi.mosi = PIN_MOSI;
    u8g2_esp32_hal.bus.spi.clk = PIN_CLK;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    u8g2_Setup_ssd1306_128x64_noname_f(u8g2, U8G2_R0, u8g2_esp32_spi_byte_cb, u8g2_esp32_gpio_and_delay_cb);
    u8g2_InitDisplay(u8g2);

    u8x8_t *u8x8 = u8g2_GetU8x8(u8g2);
    u8x8_cad_StartTransfer(u8x8);
    u8x8_cad_SendCmd(u8x8, 0xD5);
    u8x8_cad_SendArg(u8x8, 0xF0);
    u8x8_cad_EndTransfer(u8x8);

    u8g2_SetPowerSave(u8g2, 0);
}

void display_render_frame(u8g2_t *u8g2,
                          int player_x, int player_y, int player_w, int player_h,
                          const Spike *spikes, int spike_count,
                          const Bird *birds, int bird_count,
                          int score, bool is_new_highscore)
{
    u8g2_ClearBuffer(u8g2);

    // --- Minimal HUD Overlay ---
    u8g2_SetFont(u8g2, u8g2_font_5x7_tr);

    // Blink calculation (toggles every 250ms)
    bool show_score = true;
    if (is_new_highscore && score > 0)
    {
        show_score = ((esp_timer_get_time() / 250000) % 2) == 0;
    }

    if (show_score)
    {
        char score_buf[16];
        snprintf(score_buf, sizeof(score_buf), "%d", score);
        int score_width = u8g2_GetStrWidth(u8g2, score_buf);
        u8g2_DrawStr(u8g2, 128 - score_width - 2, 8, score_buf);
    }

    // Ground
    u8g2_DrawHLine(u8g2, 0, 54, 128);

    // Player (clipped)
    int p_draw_x = player_x;
    int p_draw_w = player_w;
    if (p_draw_x < 0)
    {
        p_draw_w += p_draw_x;
        p_draw_x = 0;
    }
    if (p_draw_x + p_draw_w > 128)
    {
        p_draw_w = 128 - p_draw_x;
    }
    if (p_draw_w > 0 && p_draw_x < 128)
    {
        u8g2_DrawBox(u8g2, p_draw_x, player_y, p_draw_w, player_h);
    }

    // Draw all active spikes
    for (int i = 0; i < spike_count; i++)
    {
        const Spike *s = &spikes[i];
        if (!s->active)
            continue;
        if (s->x <= 128 && s->x + s->w >= 0)
        {
            u8g2_DrawTriangle(u8g2,
                              s->x, s->y + s->h,
                              s->x + (s->w / 2), s->y,
                              s->x + s->w, s->y + s->h);
        }
    }

    // Draw all active birds
    for (int i = 0; i < bird_count; i++)
    {
        const Bird *b = &birds[i];
        if (!b->active)
            continue;
        if (b->x <= 128 && b->x + b->w >= 0)
        {
            // Body
            u8g2_DrawBox(u8g2, b->x + 4, b->y + 2, 4, 2);
            // Upper wing
            u8g2_DrawTriangle(u8g2,
                              b->x, b->y + 2,
                              b->x + 4, b->y,
                              b->x + 8, b->y + 2);
            // Lower wing
            u8g2_DrawTriangle(u8g2,
                              b->x, b->y + 4,
                              b->x + 4, b->y + 6,
                              b->x + 8, b->y + 4);
        }
    }

    u8g2_SendBuffer(u8g2);
}
```

## player.h

```c
#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

typedef struct
{
    int x;
    int y;
    int w;
    int h;
    int h_normal;
    int h_crouch;
    int velocity_y;
    bool is_jumping;
    bool jump_was_pressed;
    bool just_jumped;
} Player;

void player_init(Player *p);
void player_update(Player *p, bool jump_pressed, bool crouch_pressed);

#endif
```

## player.c

```c
#include "player.h"

#define GROUND_Y   54
#define GRAVITY    1
#define JUMP_POWER -8

void player_init(Player *p) {
    p->w = 12;
    p->h_normal = 12;
    p->h_crouch = 6;
    p->h = p->h_normal;
    p->x = 20;
    p->y = GROUND_Y;
    p->velocity_y = 0;
    p->is_jumping = false;
    p->jump_was_pressed = false;
    p->just_jumped = false;
}

void player_update(Player *p, bool jump_pressed, bool crouch_pressed) {
    bool jump_triggered = jump_pressed && !p->jump_was_pressed;
    p->jump_was_pressed = jump_pressed;
    p->just_jumped = false;

    if (crouch_pressed) {
        p->h = p->h_crouch;
        if (p->is_jumping) {
            p->velocity_y += 3;
        }
    } else {
        p->h = p->h_normal;
    }

    if (jump_triggered && !p->is_jumping && !crouch_pressed) {
        p->velocity_y = JUMP_POWER;
        p->is_jumping = true;
        p->just_jumped = true;
    }

    p->velocity_y += GRAVITY;
    p->y += p->velocity_y;

    if (p->y >= GROUND_Y) {
        p->y = GROUND_Y;
        p->velocity_y = 0;
        p->is_jumping = false;
    }
}
```

## bird.h

```c
#ifndef BIRD_H
#define BIRD_H

#include <stdbool.h>
#include "player.h"

#define LOW_BIRD_Y (54 - 6 - 6)   // bottom ~48
#define HIGH_BIRD_Y (54 - 12 - 6) // bottom ~42

typedef struct
{
  int x;
  int y;
  int w;
  int h;
  int speed;
  int fractional_x; // for 3.5 px/frame
  bool active;
  bool scored;
} Bird;

void bird_init(Bird *b);
void bird_update(Bird *b);
bool bird_check_collision(const Bird *b, const Player *p);

#endif
```

## bird.c

```c
#include "bird.h"

#define BIRD_BASE_SPEED 3
#define FRACTIONAL_STEP 7 // move 7 pixels every 2 frames => 3.5 px/frame

void bird_init(Bird *b)
{
  b->w = 10;
  b->h = 6;
  b->speed = BIRD_BASE_SPEED;
  b->fractional_x = 0;
  b->x = 0;
  b->y = LOW_BIRD_Y; // will be overridden by spawner
  b->active = true;
  b->scored = false;
}

void bird_update(Bird *b)
{
  b->fractional_x += FRACTIONAL_STEP;
  if (b->fractional_x >= 10)
  {
    b->x -= 1;
    b->fractional_x -= 10;
  }
  b->x -= b->speed;
}

bool bird_check_collision(const Bird *b, const Player *p)
{
  int p_left = p->x;
  int p_right = p->x + p->w;
  int p_top = p->y - p->h;
  int p_bottom = p->y;

  int b_left = b->x;
  int b_right = b->x + b->w;
  int b_top = b->y;
  int b_bottom = b->y + b->h;

  return (p_right > b_left && p_left < b_right &&
          p_bottom > b_top && p_top < b_bottom);
}
```

## spawner.h

```c
#ifndef SPAWNER_H
#define SPAWNER_H

#include <stdbool.h>
#include "spike.h"
#include "bird.h"

#define MAX_SPIKES 5
#define MAX_BIRDS 2

void spawner_init(void);
void spawner_update(void);
void spawner_set_difficulty(int level); // 0 = base, increases

int spawner_get_spike_count(void);
Spike *spawner_get_spikes(void);
int spawner_get_bird_count(void);
Bird *spawner_get_birds(void);

#endif
```

## spawner.c

```c
#include "spawner.h"
#include <stdlib.h>
#include <string.h>
#include "esp_timer.h"

static Spike spikes[MAX_SPIKES];
static Bird birds[MAX_BIRDS];
static int spawn_timer = 0;

// Difficulty parameters
static int difficulty_level = 0;
static int spike_speed = 3;
static int bird_speed = 3; // base speed (fractional adds 0.5)
static int spawn_min = 40;
static int spawn_max = 100;

typedef enum
{
    PATTERN_SINGLE_SPIKE,
    PATTERN_DOUBLE_SPIKE,
    PATTERN_TRIPLE_SPIKE,
    PATTERN_BIRD_LOW,
    PATTERN_BIRD_HIGH,
} spawn_pattern_t;

#define MIN_OBSTACLE_DISTANCE 40

// Check if a new obstacle at x is too close to any existing active obstacle
static bool is_too_close(int x)
{
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active)
        {
            int dx = abs(x - spikes[i].x);
            if (dx < MIN_OBSTACLE_DISTANCE)
                return true;
        }
    }
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active)
        {
            int dx = abs(x - birds[i].x);
            if (dx < MIN_OBSTACLE_DISTANCE)
                return true;
        }
    }
    return false;
}

static int find_free_spike(void)
{
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (!spikes[i].active)
            return i;
    }
    return -1;
}

static int find_free_bird(void)
{
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (!birds[i].active)
            return i;
    }
    return -1;
}

static void spawn_pattern(spawn_pattern_t pattern)
{
    int idx;
    switch (pattern)
    {
    case PATTERN_SINGLE_SPIKE:
    {
        int x = 128 + 10 + (rand() % 5);
        if (is_too_close(x))
            return;
        idx = find_free_spike();
        if (idx != -1)
        {
            spike_init(&spikes[idx]);
            spikes[idx].x = x;
            spikes[idx].speed = spike_speed;
        }
        break;
    }

    case PATTERN_DOUBLE_SPIKE:
    {
        int base_x = 128 + 10 + (rand() % 5);
        int x1 = base_x;
        int x2 = x1 - 8; // tight gap, both off-screen
        if (is_too_close(x1) || is_too_close(x2))
            return;
        int idx1 = find_free_spike();
        int idx2 = find_free_spike();
        if (idx1 != -1 && idx2 != -1)
        {
            spike_init(&spikes[idx1]);
            spikes[idx1].x = x1;
            spikes[idx1].speed = spike_speed;
            spike_init(&spikes[idx2]);
            spikes[idx2].x = x2;
            spikes[idx2].speed = spike_speed;
        }
        break;
    }

    case PATTERN_TRIPLE_SPIKE:
    {
        int base_x = 128 + 10 + (rand() % 5);
        int x1 = base_x;
        int x2 = x1 - 7;
        int x3 = x2 - 7;
        if (is_too_close(x1) || is_too_close(x2) || is_too_close(x3))
            return;
        int idx1 = find_free_spike();
        int idx2 = find_free_spike();
        int idx3 = find_free_spike();
        if (idx1 != -1 && idx2 != -1 && idx3 != -1)
        {
            spike_init(&spikes[idx1]);
            spikes[idx1].x = x1;
            spikes[idx1].speed = spike_speed;
            spike_init(&spikes[idx2]);
            spikes[idx2].x = x2;
            spikes[idx2].speed = spike_speed;
            spike_init(&spikes[idx3]);
            spikes[idx3].x = x3;
            spikes[idx3].speed = spike_speed;
        }
        break;
    }

    case PATTERN_BIRD_LOW:
    case PATTERN_BIRD_HIGH:
    {
        int x = 128 + 10 + (rand() % 5);
        if (is_too_close(x))
            return;

        idx = find_free_bird();
        if (idx != -1)
        {
            bird_init(&birds[idx]);
            birds[idx].x = x;
            birds[idx].speed = bird_speed;

            // --- DYNAMIC HEIGHT VARIATION ---
            // Player's head peaks at Y=6. Player's feet rest at Y=54.
            // We spawn the bird's bottom anywhere from 20 (high sky) to 50 (near ground).
            // This creates a 31-pixel range of pure unpredictability!
            int random_bottom = 20 + (rand() % 31);
            birds[idx].y = random_bottom - birds[idx].h;
        }
        break;
    }
    }
}

void spawner_init(void)
{
    srand((unsigned int)esp_timer_get_time());
    memset(spikes, 0, sizeof(spikes));
    memset(birds, 0, sizeof(birds));
    difficulty_level = 0;
    spike_speed = 3;
    bird_speed = 3;
    spawn_min = 40;
    spawn_max = 100;
    spawn_timer = 40 + (rand() % 60);
}

void spawner_set_difficulty(int level)
{
    difficulty_level = level;
    int speed_inc = level / 5;
    spike_speed = 3 + speed_inc;
    bird_speed = 3 + speed_inc; // base speed, fractional adds 0.5 later

    spawn_min = 40 - (level / 2);
    if (spawn_min < 10)
        spawn_min = 10;
    spawn_max = 100 - level;
    if (spawn_max < 30)
        spawn_max = 30;
}

void spawner_update(void)
{
    spawn_timer--;
    if (spawn_timer <= 0)
    {
        spawn_pattern_t pattern = (spawn_pattern_t)(rand() % 5);
        spawn_pattern(pattern);
        spawn_timer = spawn_min + (rand() % (spawn_max - spawn_min + 1));
    }

    // Update spikes
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active)
        {
            spikes[i].speed = spike_speed;
            spike_update(&spikes[i]);
            if (spikes[i].x < -spikes[i].w)
            {
                spikes[i].active = false;
                spikes[i].scored = false; // ensure reset
            }
        }
    }

    // Update birds
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active)
        {
            birds[i].speed = bird_speed;
            bird_update(&birds[i]);
            if (birds[i].x < -birds[i].w)
            {
                birds[i].active = false;
                birds[i].scored = false;
            }
        }
    }
}

int spawner_get_spike_count(void)
{
    int count = 0;
    for (int i = 0; i < MAX_SPIKES; i++)
    {
        if (spikes[i].active)
            count++;
    }
    return count;
}

Spike *spawner_get_spikes(void)
{
    return spikes;
}

int spawner_get_bird_count(void)
{
    int count = 0;
    for (int i = 0; i < MAX_BIRDS; i++)
    {
        if (birds[i].active)
            count++;
    }
    return count;
}

Bird *spawner_get_birds(void)
{
    return birds;
}
```

## buzzer.h

```c
#ifndef BUZZER_H
#define BUZZER_H

#define BUZZER_GPIO 4

void buzzer_init(void);
void buzzer_play_jump(void);
void buzzer_play_highscore(void);
void buzzer_play_death(void);
void buzzer_stop(void);

#endif
```

## buzzer.c

```c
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
```

## title_screen.h

```c
#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

#include <stdint.h>
#include <stdbool.h>
#include "u8g2.h"

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Renders the complete Title Screen onto the OLED display.
   * * Preserves the exact 3-layer Lopaka composition:
   * 1. Title Banner ("DINO >>> RUN!")
   * 2. Start Call-To-Action ("Jump to Start")
   * 3. Ground & Hazard Terrain
   * * @param u8g2 Pointer to the initialized U8g2 display structure.
   */
  void title_screen_draw(u8g2_t *u8g2);

  /**
   * @brief Renders the Title Screen with optional blinking for the "Start" prompt.
   * * @param u8g2 Pointer to the initialized U8g2 display structure.
   * @param show_start_prompt Set true to render the start button layer, false to hide (for blink animation).
   */
  void title_screen_draw_animated(u8g2_t *u8g2, bool show_start_prompt);

#ifdef __cplusplus
}
#endif

#endif // TITLE_SCREEN_H
```

## title_screen.c

```c
#include "title_screen.h"

/* ========================================================================== */
/* SPRITE COORDINATES & DIMENSIONS                                            */
/* ========================================================================== */

#define TITLE_X 33
#define TITLE_Y 5
#define TITLE_WIDTH 68
#define TITLE_HEIGHT 25

#define START_X 34
#define START_Y 38
#define START_WIDTH 64
#define START_HEIGHT 14

#define GROUND_X 0
#define GROUND_Y 56
#define GROUND_WIDTH 128
#define GROUND_HEIGHT 8

/* ========================================================================== */
/* CROPPED BITMAP ASSETS (Stored in Flash / .rodata)                          */
/* ========================================================================== */

static const uint8_t image_Ground_bits[] = {0x00,0x00,0x00,0x00,0x00,0x00,0x20,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x40,0x00,0x10,0x00,0x04,0x00,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xc0,0x02,0x10,0x00,0x14,0x00,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x08,0x80,0x01,0x30,0x01,0x08,0x02,0x40,0x03,0x30,0x02,0x00,0x00,0x00,0x00,0x00,0x28,0x00,0x01,0x20,0x01,0x08,0x01,0x20,0x01,0x40,0x02,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};


static const uint8_t image_Start_bits[] = {0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x21, 0x00, 0x00, 0x20, 0x00, 0x5c, 0x00, 0x84, 0xa1, 0xf4, 0x73, 0x60, 0x06, 0xc2, 0x4c, 0x8d, 0xa1, 0x94, 0x94, 0x20, 0x09, 0x4c, 0xd0, 0x84, 0xa1, 0x94, 0x94, 0x20, 0x09, 0x50, 0x5c, 0x84, 0xa1, 0x94, 0x74, 0x20, 0x09, 0x50, 0x52, 0x84, 0x11, 0x97, 0x14, 0x40, 0x06, 0x8e, 0x5c, 0x88, 0x01, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x80, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f};

static const uint8_t image_Title_bits[] = {0x3e, 0xf8, 0x63, 0x38, 0x3c, 0x08, 0x20, 0x40, 0x00, 0xff, 0xf8, 0xf7, 0x3c, 0xfe, 0x18, 0x60, 0xc0, 0x00, 0xff, 0xf9, 0xf7, 0x3d, 0xff, 0x39, 0xe0, 0xc0, 0x01, 0xff, 0xf9, 0xf7, 0x3f, 0xe7, 0x79, 0xe0, 0xc1, 0x03, 0xef, 0xe1, 0xf1, 0x3f, 0xe7, 0xf9, 0xe0, 0xc3, 0x07, 0xef, 0xe1, 0xf1, 0x3f, 0xe7, 0xf9, 0xe1, 0xc7, 0x0f, 0xef, 0xe1, 0xf1, 0x3e, 0xe7, 0xf9, 0xe0, 0xc3, 0x07, 0xef, 0xe1, 0xf1, 0x3c, 0xe7, 0x79, 0xe0, 0xc1, 0x03, 0xff, 0xf9, 0xf7, 0x3c, 0xff, 0x39, 0xe0, 0xc0, 0x01, 0xff, 0xf9, 0xf7, 0x3c, 0xff, 0x19, 0x60, 0xc0, 0x00, 0xff, 0xf8, 0xf7, 0x3c, 0xfe, 0x08, 0x20, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x04, 0x10, 0x80, 0x0f, 0x0e, 0x63, 0x38, 0x07, 0x03, 0x0c, 0x30, 0xc0, 0x3f, 0x9e, 0xf3, 0x3c, 0x07, 0x07, 0x1c, 0x70, 0xc0, 0x3f, 0x9e, 0xf3, 0x3d, 0x07, 0x0f, 0x3c, 0xf0, 0xc0, 0x3b, 0x9e, 0xf3, 0x3f, 0x07, 0x1f, 0x7c, 0xf0, 0xc1, 0x3b, 0x9e, 0xf3, 0x3f, 0x07, 0x3f, 0xfc, 0xf0, 0xc3, 0x3f, 0x9e, 0xf3, 0x3f, 0x07, 0x1f, 0x7c, 0xf0, 0xc1, 0x7f, 0x9e, 0xf3, 0x3e, 0x07, 0x0f, 0x3c, 0xf0, 0xc0, 0x7b, 0x9e, 0xf3, 0x3c, 0x00, 0x07, 0x1c, 0x70, 0xc0, 0x73, 0xfe, 0xf3, 0x3c, 0x07, 0x03, 0x0c, 0x30, 0xc0, 0x73, 0xfe, 0xf3, 0x3c, 0x07, 0x01, 0x04, 0x10, 0xc0, 0x73, 0xfc, 0xf1, 0x3c, 0x07};

/* ========================================================================== */
/* RENDER FUNCTIONS                                                           */
/* ========================================================================== */

void title_screen_draw_animated(u8g2_t *u8g2, bool show_start_prompt)
{
  if (u8g2 == NULL)
    return;

  u8g2_ClearBuffer(u8g2);
  u8g2_SetBitmapMode(u8g2, 1);
  u8g2_SetFontMode(u8g2, 1);

  // Title (Placed using macro coordinates)
  u8g2_DrawXBM(u8g2, TITLE_X, TITLE_Y, TITLE_WIDTH, TITLE_HEIGHT, image_Title_bits);

  // Start Button (Rendered conditionally for blinking effect)
  if (show_start_prompt)
  {
    u8g2_DrawXBM(u8g2, START_X, START_Y, START_WIDTH, START_HEIGHT, image_Start_bits);
  }

  // Ground Layer
  u8g2_DrawXBM(u8g2, GROUND_X, GROUND_Y, GROUND_WIDTH, GROUND_HEIGHT, image_Ground_bits);

  u8g2_SendBuffer(u8g2);
}

void title_screen_draw(u8g2_t *u8g2)
{
  // Default fallback to always show the start prompt
  title_screen_draw_animated(u8g2, true);
}
```

## wifi_app.h

```c
#ifndef WIFI_APP_H
#define WIFI_APP_H

#include <stdbool.h>

// --- Configure your laptop hotspot credentials here ---
#define WIFI_SSID "EMMAN Laptop Network"
#define WIFI_PASS "02000284976"
#define RECONNECT_INTERVAL_MS 3000  // Retry probe delay (ms)

void wifi_init_sta(void);
bool wifi_is_connected(void);

#endif // WIFI_APP_H
```

## wifi_app.c

```c
#include "wifi_app.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"

static const char *TAG = "WIFI_STA";
static bool s_is_connected = false;
static esp_timer_handle_t s_reconnect_timer = NULL;

static void reconnect_timer_cb(void *arg)
{
    if (!s_is_connected)
    {
        ESP_LOGI(TAG, "Probing for hotspot (%s)...", WIFI_SSID);
        esp_wifi_connect();
    }
}

static void event_handler(void *arg, esp_event_base_t event_base,
                          int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        if (s_is_connected)
        {
            ESP_LOGW(TAG, "Hotspot connection lost! Starting background auto-reconnect...");
        }
        s_is_connected = false;

        // Schedule periodic reconnection attempts
        if (s_reconnect_timer != NULL)
        {
            esp_timer_stop(s_reconnect_timer);
            esp_timer_start_once(s_reconnect_timer, RECONNECT_INTERVAL_MS * 1000);
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Connected! Assigned IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_is_connected = true;

        if (s_reconnect_timer != NULL)
        {
            esp_timer_stop(s_reconnect_timer);
        }
    }
}

void wifi_init_sta(void)
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Create single-shot timer for periodic reconnection probes
    const esp_timer_create_args_t timer_args = {
        .callback = &reconnect_timer_cb,
        .name = "wifi_reconnect"};
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &s_reconnect_timer));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    esp_wifi_set_ps(WIFI_PS_NONE);

    ESP_LOGI(TAG, "Wi-Fi background service active for SSID: %s", WIFI_SSID);
}

bool wifi_is_connected(void)
{
    return s_is_connected;
}
```

## ws_client.h

```c
#ifndef WS_CLIENT_H
#define WS_CLIENT_H

// Point to Laptop Hotspot Express WebSocket Server
#define WS_SERVER_URI "ws://192.168.137.1:3000"

void ws_client_start(void);

#endif
```

## ws_client.c

```c
#include "ws_client.h"
#include "controls.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "WS_CLIENT";
static esp_websocket_client_handle_t client = NULL;

static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
  esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;

  switch (event_id)
  {
  case WEBSOCKET_EVENT_CONNECTED:
    ESP_LOGI(TAG, "⚡ Connected to Laptop WebSocket Relay Server!");
    break;

  case WEBSOCKET_EVENT_DISCONNECTED:
    ESP_LOGW(TAG, "⚠️ Disconnected from WebSocket Server");
    break;

  case WEBSOCKET_EVENT_DATA:
    if (data->data_len > 0)
    {
      // Parse incoming JSON payload
      cJSON *root = cJSON_ParseWithLength(data->data_ptr, data->data_len);
      if (root)
      {
        cJSON *type = cJSON_GetObjectItem(root, "type");
        if (type && type->valuestring && strcmp(type->valuestring, "INPUT") == 0)
        {
          cJSON *btn = cJSON_GetObjectItem(root, "button");
          cJSON *state = cJSON_GetObjectItem(root, "state");

          if (btn && state && btn->valuestring && state->valuestring)
          {
            bool is_down = (strcmp(state->valuestring, "DOWN") == 0);

            if (strcmp(btn->valuestring, "JUMP") == 0)
            {
              controls_set_net_jump(is_down);
            }
            else if (strcmp(btn->valuestring, "CROUCH") == 0)
            {
              controls_set_net_crouch(is_down);
            }
          }
        }
        cJSON_Delete(root);
      }
    }
    break;

  case WEBSOCKET_EVENT_ERROR:
    ESP_LOGE(TAG, "WebSocket Error encountered");
    break;
  }
}

void ws_client_start(void)
{
  esp_websocket_client_config_t ws_cfg = {
      .uri = WS_SERVER_URI,
      .reconnect_timeout_ms = 2000,
      .network_timeout_ms = 5000,
  };

  ESP_LOGI(TAG, "Connecting WebSocket Client to %s...", WS_SERVER_URI);
  client = esp_websocket_client_init(&ws_cfg);
  esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)client);
  esp_websocket_client_start(client);
}
```

## idf_component.yml

```c
dependencies:
  espressif/esp_websocket_client: "^1.3.0"
  espressif/cjson: "*"

```

## CMakeLists.txt

```c
idf_component_register(SRCS
    "main.c"
    "main_game.c"
    "controls.c"
    "display.c"
    "player.c"
    "spike.c"
    "bird.c"
    "spawner.c"
    "title_screen.c"
    "game_over.c"
    "buzzer.c"
    "wifi_app.c"
    "ws_client.c"
    INCLUDE_DIRS "."
    REQUIRES freertos esp_system esp_wifi esp_event esp_websocket_client log esp_driver_gpio esp_driver_ledc esp_timer u8g2 u8g2-hal-esp-idf nvs_flash lwip cjson
)
```
