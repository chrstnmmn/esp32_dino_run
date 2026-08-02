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
            // Low bird: bottom 44..47 → crouch required (top=48 avoids)
            int bottom = 44 + (rand() % 4); // 44,45,46,47
            birds[idx].y = bottom - birds[idx].h;
        }
        break;
    }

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
            // High bird: bottom 49..51 → jump required (crouch top=48 still overlaps)
            int bottom = 49 + (rand() % 3); // 49,50,51
            birds[idx].y = bottom - birds[idx].h;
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