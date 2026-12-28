#include <3ds.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAP_W 32
#define MAP_H 18
#define MAX_SHARDS 8
#define MAX_DRONES 5

typedef struct {
    int x;
    int y;
} Point;

typedef enum {
    SCREEN_TITLE,
    SCREEN_PLAY,
    SCREEN_RESULT
} Screen;

static char map[MAP_H][MAP_W];
static Point player;
static Point shards[MAX_SHARDS];
static Point drones[MAX_DRONES];
static int shard_count;
static int lives;
static int score;
static int elapsed_seconds;
static uint32_t last_move_time;
static uint32_t last_dronetime;
static Screen screen;
static bool won;
static PrintConsole top_console;
static PrintConsole bottom_console;

static void clear_map(void) {
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            map[y][x] = '.';
        }
    }

    for (int x = 0; x < MAP_W; ++x) {
        map[0][x] = '#';
        map[MAP_H - 1][x] = '#';
    }
    for (int y = 0; y < MAP_H; ++y) {
        map[y][0] = '#';
        map[y][MAP_W - 1] = '#';
    }
}

static bool occupied_by_shard(int x, int y) {
    for (int i = 0; i < shard_count; ++i) {
        if (shards[i].x == x && shards[i].y == y) return true;
    }
    return false;
}

static bool occupied_by_drone(int x, int y) {
    for (int i = 0; i < MAX_DRONES; ++i) {
        if (drones[i].x == x && drones[i].y == y) return true;
    }
    return false;
}

static void generate_room(void) {
    clear_map();

    for (int i = 0; i < 38; ++i) {
        int x = 2 + rand() % (MAP_W - 4);
        int y = 2 + rand() % (MAP_H - 4);
        if ((x > 10 && x < 14) || (y > 6 && y < 10)) continue;
        map[y][x] = '#';
    }

    player.x = 2;
    player.y = 2;
    map[player.y][player.x] = '.';

    for (int i = 0; i < MAX_SHARDS; ++i) {
        do {
            shards[i].x = 1 + rand() % (MAP_W - 2);
            shards[i].y = 1 + rand() % (MAP_H - 2);
        } while (map[shards[i].y][shards[i].x] == '#' ||
                 occupied_by_shard(shards[i].x, shards[i].y) ||
                 (shards[i].x == player.x && shards[i].y == player.y));
    }
    shard_count = MAX_SHARDS;

    for (int i = 0; i < MAX_DRONES; ++i) {
        do {
            drones[i].x = 1 + rand() % (MAP_W - 2);
            drones[i].y = 1 + rand() % (MAP_H - 2);
        } while (map[drones[i].y][drones[i].x] == '#' ||
                 occupied_by_drone(drones[i].x, drones[i].y) ||
                 (drones[i].x == player.x && drones[i].y == player.y));
    }
}

static void start_game(void) {
    srand((unsigned)(osGetTime() ^ svcGetSystemTick()));
    lives = 3;
    score = 0;
    elapsed_seconds = 0;
    won = false;
    generate_room();
    screen = SCREEN_PLAY;
    last_move_time = osGetTime();
    last_dronetime = osGetTime();
}

static bool is_shard_at(int x, int y) {
    for (int i = 0; i < MAX_SHARDS; ++i) {
        if (i < shard_count && shards[i].x == x && shards[i].y == y) return true;
    }
    return false;
}

static void remove_shard_at(int x, int y) {
    for (int i = 0; i < MAX_SHARDS; ++i) {
        if (i < shard_count && shards[i].x == x && shards[i].y == y) {
            for (int j = i; j < shard_count - 1; ++j) {
                shards[j] = shards[j + 1];
            }
            --shard_count;
            score += 100;
            return;
        }
    }
}

static bool move_player(int dx, int dy) {
    int nx = player.x + dx;
    int ny = player.y + dy;
    if (nx < 0 || nx >= MAP_W || ny < 0 || ny >= MAP_H) return false;
    if (map[ny][nx] == '#') return false;

    player.x = nx;
    player.y = ny;
    if (is_shard_at(player.x, player.y)) {
        remove_shard_at(player.x, player.y);
        if (shard_count == 0) {
            won = true;
            screen = SCREEN_RESULT;
        } else if (shard_count % 3 == 0) {
            generate_room();
        }
    }
    return true;
}

static void move_drones(void) {
    for (int i = 0; i < MAX_DRONES; ++i) {
        int dx = (player.x > drones[i].x) - (player.x < drones[i].x);
        int dy = (player.y > drones[i].y) - (player.y < drones[i].y);
        int nx = drones[i].x;
        int ny = drones[i].y;

        if (rand() % 2 == 0 && dx != 0) nx += dx;
        else if (dy != 0) ny += dy;

        if (map[ny][nx] == '.' &&
            !occupied_by_shard(nx, ny)) {
            drones[i].x = nx;
            drones[i].y = ny;
        }

        if (drones[i].x == player.x && drones[i].y == player.y) {
            --lives;
            player.x = 2;
            player.y = 2;
            if (lives <= 0) {
                won = false;
                screen = SCREEN_RESULT;
            }
        }
    }
}

static void draw_top(void) {
    consoleSelect(&top_console);
    consoleClear();

    if (screen == SCREEN_TITLE) {
        printf("\x1b[1;1H  LUMEN DRIFT\n");
        printf("\n  Recover the 8 light shards.\n");
        printf("  Avoid the red drones.\n\n");
        printf("  D-Pad: Move\n");
        printf("  A: Start\n");
        printf("  Start: Exit\n");
        return;
    }

    if (screen == SCREEN_RESULT) {
        printf("\x1b[1;1H  %s\n\n", won ? "SHIP RESTORED" : "HULL LOST");
        printf("  Score: %d\n", score);
        printf("  Time: %d seconds\n\n", elapsed_seconds);
        printf("  A: Run again\n");
        printf("  Start: Exit\n");
        return;
    }

    printf("\x1b[1;1HSHARDS %d  HULL ", shard_count);
    for (int i = 0; i < lives; ++i) printf("+");
    printf("  SCORE %d  TIME %d\n", score, elapsed_seconds);

    for (int y = 0; y < MAP_H; ++y) {
        printf("\x1b[%d;1H", y + 2);
        for (int x = 0; x < MAP_W; ++x) {
            if (x == player.x && y == player.y) {
                printf("@");
            } else if (occupied_by_shard(x, y)) {
                printf("*");
            } else if (occupied_by_drone(x, y)) {
                printf("X");
            } else {
                printf("%c", map[y][x]);
            }
        }
    }
}

static void draw_bottom(void) {
    consoleSelect(&bottom_console);
    consoleClear();
    printf("\x1b[1;1H  LUMEN DRIFT\n\n");
    if (screen == SCREEN_TITLE) {
        printf("  An original 3DS homebrew game\n");
        printf("  Press A to begin\n");
    } else if (screen == SCREEN_PLAY) {
        printf("  * = light shard\n");
        printf("  X = drone\n");
        printf("  @ = your ship\n\n");
        printf("  Shards left: %d\n", shard_count);
    } else {
        printf("  Press A or touch here to restart\n");
    }
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, &top_console);
    consoleInit(GFX_BOTTOM, &bottom_console);
    hidInit();

    screen = SCREEN_TITLE;
    int seconds_started = -1;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();
        touchPosition touch;
        hidTouchRead(&touch);

        if (down & KEY_START) break;

        if (screen == SCREEN_TITLE) {
            if (down & KEY_A) start_game();
        } else if (screen == SCREEN_PLAY) {
            uint32_t now = osGetTime();
            if (seconds_started < 0) seconds_started = (int)(now / 1000);
            elapsed_seconds = (int)(now / 1000) - seconds_started;

            if (now - last_move_time > 100) {
                int dx = 0;
                int dy = 0;
                if (held & KEY_DLEFT) dx = -1;
                if (held & KEY_DRIGHT) dx = 1;
                if (held & KEY_DUP) dy = -1;
                if (held & KEY_DDOWN) dy = 1;
                if (dx || dy) {
                    move_player(dx, dy);
                    last_move_time = now;
                }
            }

            if (now - last_dronetime > 700) {
                move_drones();
                last_dronetime = now;
            }
        } else if (screen == SCREEN_RESULT) {
            if ((down & KEY_A) ||
                (touch.px != 0 || touch.py != 0)) {
                seconds_started = -1;
                start_game();
            }
        }

        draw_top();
        draw_bottom();
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    hidExit();
    gfxExit();
    return 0;
}
