#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    uint8_t r, g, b;
} Color;

typedef struct {
    char ch;
    uint8_t r, g, b;
    bool bold;
} Cell;

/* Paleta Gruvbox Material Dark */
static const Color BG      = { 0x28, 0x28, 0x28 }; /* #282828 */
static const Color ASPHALT = { 0x3C, 0x38, 0x36 }; /* #3c3836 */
static const Color DARK    = { 0x50, 0x49, 0x45 }; /* #504945 */
static const Color GRAY    = { 0x92, 0x83, 0x74 }; /* #928374 */
static const Color SAND    = { 0xA8, 0x99, 0x84 }; /* #a89984 */
static const Color CREAM   = { 0xEB, 0xDB, 0xB2 }; /* #ebdbb2 */
static const Color GREEN   = { 0xA9, 0xB6, 0x65 }; /* #a9b665 */
static const Color GREEN_D = { 0x6C, 0x78, 0x2E };
static const Color AQUA    = { 0x89, 0xB4, 0x82 }; /* #89b482 */
static const Color BLUE    = { 0x7D, 0xAE, 0xA3 }; /* #7daea3 */
static const Color YELLOW  = { 0xD8, 0xA6, 0x57 }; /* #d8a657 */
static const Color ORANGE  = { 0xE7, 0x8A, 0x4E }; /* #e78a4e */
static const Color RED     = { 0xEA, 0x69, 0x62 }; /* #ea6962 */

static const Color CAR_COLORS[] = {
    { 0xEA, 0x69, 0x62 }, /* red */
    { 0xE7, 0x8A, 0x4E }, /* orange */
    { 0xD8, 0xA6, 0x57 }, /* yellow */
    { 0xA9, 0xB6, 0x65 }, /* green */
    { 0x89, 0xB4, 0x82 }, /* aqua */
    { 0x7D, 0xAE, 0xA3 }, /* blue */
    { 0xD3, 0x86, 0x9B }, /* purple */
    { 0xD4, 0xBE, 0x98 }, /* fg/silver */
};
static const int NUM_CAR_COLORS = (int)(sizeof(CAR_COLORS) / sizeof(CAR_COLORS[0]));

/* Tipos de vehículo */
enum {
    V_SEDAN = 0,
    V_SPORTS,
    V_PICKUP,
    V_VAN,
    V_BUS,
    V_TRUCK,
    V_MOTO,
    V_POLICE,
    V_AMBULANCE
};

typedef struct {
    int type;
    int h;
    int w;
    float min_speed;
    float max_speed;
    const char *right[3]; /* frente a la DERECHA (avanza dir = +1) */
    const char *left[3];  /* frente a la IZQUIERDA (avanza dir = -1) */
} VehicleSprite;

/* Todos verificados: right[] tiene faro/frente a la derecha, left[] a la izquierda */
static const VehicleSprite VEHICLE_SPRITES[] = {
    /* 0: Sedán */
    {
        V_SEDAN, 2, 11, 14.0f, 22.0f,
        {
            "  .----.   ",
            "=[o]==[o]-D"
        },
        {
            "   .----.  ",
            "C-[o]==[o]="
        }
    },
    /* 1: Deportivo */
    {
        V_SPORTS, 2, 12, 22.0f, 32.0f,
        {
            "  _/---\\_.  ",
            "=[o]===[o]>="
        },
        {
            "  ._/---\\_  ",
            "=<[o]===[o]="
        }
    },
    /* 2: Pickup / Camioneta */
    {
        V_PICKUP, 2, 13, 13.0f, 20.0f,
        {
            " ______|--\\  ",
            "=[o]====[o]-D"
        },
        {
            "  /--|______ ",
            "C-[o]====[o]="
        }
    },
    /* 3: Furgoneta / Van */
    {
        V_VAN, 3, 13, 12.0f, 18.0f,
        {
            " .---------. ",
            " |  |  |   \\ ",
            "=[o]=====[o]D"
        },
        {
            " .---------. ",
            " /   |  |  | ",
            "C[o]=====[o]="
        }
    },
    /* 4: Autobús */
    {
        V_BUS, 3, 21, 10.0f, 15.0f,
        {
            " .-----------------. ",
            " | [] [] [] [] []  | ",
            "=[o]=============[o]D"
        },
        {
            " .-----------------. ",
            " |  [] [] [] [] [] | ",
            "C[o]=============[o]="
        }
    },
    /* 5: Camión con tráiler */
    {
        V_TRUCK, 3, 25, 8.0f, 13.0f,
        {
            " .-------------.  .---.  ",
            " |  CARGO      |__|   |\\ ",
            "=[o]-[o]=======[o]==[o]D "
        },
        {
            "  .---.  .-------------. ",
            " /|   |__|      CARGO  | ",
            " C[o]==[o]=======[o]-[o]="
        }
    },
    /* 6: Motocicleta */
    {
        V_MOTO, 2, 6, 24.0f, 34.0f,
        {
            "  _o> ",
            " o--o "
        },
        {
            " <o_  ",
            " o--o "
        }
    },
    /* 7: Policía */
    {
        V_POLICE, 2, 12, 18.0f, 27.0f,
        {
            "  .-*!-.    ",
            "=[o]===[o]-D"
        },
        {
            "    .-!*-.  ",
            "C-[o]===[o]="
        }
    },
    /* 8: Ambulancia */
    {
        V_AMBULANCE, 3, 15, 17.0f, 25.0f,
        {
            " .-------*!-.  ",
            " |  (+)  |  \\  ",
            "=[o]======[o]D "
        },
        {
            "  .-!*-------. ",
            "  /  |  (+)  | ",
            " C[o]======[o]="
        }
    }
};

typedef struct {
    int sprite_idx;
    int lane;      /* 0..3 */
    int dir;       /* +1 derecha (carriles 0,1), -1 izquierda (carriles 2,3) */
    float x;
    float speed;
    float base_speed;
    Color body;
    bool active;
} Vehicle;

typedef struct {
    int x, y;
    float phase;
    bool big;
    Color col;
} Star;

typedef struct {
    float x, y;
    float vx, vy;
    int tail_len;
    Color col;
    bool active;
} ShootingStar;

typedef struct {
    float x;
    int y;
    int w;
    float speed;
} Cloud;

#define MAX_VEHICLES 22
#define MAX_STARS 200
#define MAX_SHOOTING 4
#define MAX_CLOUDS 4
#define NUM_LANES 4

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_resized = 1;
static struct termios g_old_tty;
static bool g_tty_saved = false;

static void handle_sigint(int sig) {
    (void)sig;
    g_running = 0;
}

static void handle_sigwinch(int sig) {
    (void)sig;
    g_resized = 1;
}

static void restore_tty(void) {
    if (g_tty_saved) {
        tcsetattr(STDIN_FILENO, TCSADRAIN, &g_old_tty);
        g_tty_saved = false;
    }
    const char *seq = "\033[0m\033[?25h\033[?1049l";
    (void)!write(STDOUT_FILENO, seq, strlen(seq));
}

static double rand_d(void) {
    return (double)rand() / (double)RAND_MAX;
}

static int rand_ri(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

static void get_term_size(int *cols, int *rows) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
    } else {
        *cols = 80;
        *rows = 24;
    }
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void put_cell(Cell *fb, int cols, int rows, int x, int y, char ch, Color c, bool bold) {
    if (x < 0 || x >= cols || y < 0 || y >= rows) return;
    if (ch == ' ') return;
    Cell *cell = &fb[y * cols + x];
    cell->ch = ch;
    cell->r = c.r;
    cell->g = c.g;
    cell->b = c.b;
    cell->bold = bold;
}

static void put_str(Cell *fb, int cols, int rows, int x, int y, const char *s, Color c, bool bold) {
    for (int i = 0; s[i] != '\0'; i++) {
        put_cell(fb, cols, rows, x + i, y, s[i], c, bold);
    }
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buf;

static void buf_append(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 32768;
        while (ncap < b->len + n + 1) ncap *= 2;
        char *p = realloc(b->data, ncap);
        if (!p) return;
        b->data = p;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

/* Y inferior de cada carril (donde apoyan las ruedas) */
static int lane_ground_y(int road_top, int lane) {
    /* 4 carriles de 4 filas cada uno + mediana de 2 filas en el centro */
    if (lane == 0) return road_top + 3;
    if (lane == 1) return road_top + 7;
    if (lane == 2) return road_top + 12;
    return road_top + 16;
}

static int pick_vehicle_type(void) {
    int r = rand() % 100;
    if (r < 24) return V_SEDAN;
    if (r < 38) return V_SPORTS;
    if (r < 52) return V_PICKUP;
    if (r < 64) return V_VAN;
    if (r < 74) return V_BUS;
    if (r < 84) return V_TRUCK;
    if (r < 92) return V_MOTO;
    if (r < 96) return V_POLICE;
    return V_AMBULANCE;
}

static bool lane_spawn_clear(const Vehicle *vehicles, int count, int lane, float x, int w) {
    for (int i = 0; i < count; i++) {
        if (!vehicles[i].active || vehicles[i].lane != lane) continue;
        const VehicleSprite *os = &VEHICLE_SPRITES[vehicles[i].sprite_idx];
        float a1 = x - 6.0f;
        float a2 = x + w + 6.0f;
        float b1 = vehicles[i].x;
        float b2 = vehicles[i].x + os->w;
        if (a1 < b2 && a2 > b1) return false;
    }
    return true;
}

static void spawn_vehicle(Vehicle *vehicles, int idx, int cols, bool random_x) {
    Vehicle *v = &vehicles[idx];
    int type = pick_vehicle_type();
    const VehicleSprite *sp = &VEHICLE_SPRITES[type];

    int lane = rand() % NUM_LANES;
    int dir = (lane < 2) ? 1 : -1;

    float sx;
    if (random_x) {
        sx = (float)rand_ri(0, cols - 1);
    } else if (dir > 0) {
        sx = (float)(-sp->w - rand_ri(2, 24));
    } else {
        sx = (float)(cols + rand_ri(2, 24));
    }

    if (!lane_spawn_clear(vehicles, MAX_VEHICLES, lane, sx, sp->w)) {
        v->active = false;
        return;
    }

    v->sprite_idx = type;
    v->lane = lane;
    v->dir = dir;
    v->x = sx;
    v->base_speed = sp->min_speed + (float)rand_d() * (sp->max_speed - sp->min_speed);
    /* Carriles rápidos: 1 (derecha abajo) y 2 (izquierda arriba) */
    if (lane == 1 || lane == 2) v->base_speed *= 1.15f;
    v->speed = v->base_speed;
    v->active = true;

    if (type == V_POLICE) {
        v->body = BLUE;
    } else if (type == V_AMBULANCE) {
        v->body = CREAM;
    } else if (type == V_BUS) {
        v->body = (rand() % 2 == 0) ? YELLOW : ORANGE;
    } else if (type == V_TRUCK) {
        v->body = (rand() % 2 == 0) ? SAND : AQUA;
    } else {
        v->body = CAR_COLORS[rand() % NUM_CAR_COLORS];
    }
}

int main(void) {
    srand((unsigned int)(time(NULL) ^ getpid()));

    struct sigaction sa_int = {0};
    sa_int.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa_int, NULL);
    sigaction(SIGTERM, &sa_int, NULL);

    struct sigaction sa_win = {0};
    sa_win.sa_handler = handle_sigwinch;
    sigaction(SIGWINCH, &sa_win, NULL);

    if (tcgetattr(STDIN_FILENO, &g_old_tty) == 0) {
        g_tty_saved = true;
        struct termios raw = g_old_tty;
        raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSADRAIN, &raw);
    }
    atexit(restore_tty);

    char init_seq[128];
    int init_len = snprintf(
        init_seq, sizeof(init_seq),
        "\033[?1049h\033[?25l\033[48;2;%u;%u;%um\033[2J\033[H",
        BG.r, BG.g, BG.b
    );
    (void)!write(STDOUT_FILENO, init_seq, (size_t)init_len);

    int cols = 80, rows = 24;
    Cell *fb = NULL, *prev_fb = NULL;
    Vehicle vehicles[MAX_VEHICLES];
    Star stars[MAX_STARS];
    ShootingStar shooting[MAX_SHOOTING];
    Cloud clouds[MAX_CLOUDS];
    memset(vehicles, 0, sizeof(vehicles));
    memset(stars, 0, sizeof(stars));
    memset(shooting, 0, sizeof(shooting));
    memset(clouds, 0, sizeof(clouds));

    int road_top = 8;
    bool paused = false;
    bool honk_flash = false;
    double honk_until = 0.0;
    Buf out = {0};
    double last_time = now_sec();
    double t_elapsed = 0.0;
    double next_spawn = last_time;
    double next_shoot = last_time + 1.5;

    while (g_running) {
        double now = now_sec();
        double dt = now - last_time;
        if (dt > 0.1) dt = 0.1;
        last_time = now;

        for (;;) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(STDIN_FILENO, &rfds);
            struct timeval tv = {0, 0};
            if (select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv) <= 0) break;

            unsigned char ch = 0;
            if (read(STDIN_FILENO, &ch, 1) <= 0) break;

            if (ch == 'q' || ch == 'Q' || ch == 27 || ch == 3) {
                g_running = 0;
                break;
            } else if (ch == ' ' || ch == 'p' || ch == 'P') {
                paused = !paused;
            } else if (ch == 'r' || ch == 'R') {
                g_resized = 1;
            } else if (ch == 'h' || ch == 'H') {
                honk_flash = true;
                honk_until = now + 0.35;
            }
        }
        if (!g_running) break;

        if (honk_flash && now >= honk_until) {
            honk_flash = false;
        }

        if (g_resized) {
            g_resized = 0;
            get_term_size(&cols, &rows);
            free(fb);
            free(prev_fb);
            size_t total = (size_t)cols * (size_t)rows;
            fb = calloc(total, sizeof(Cell));
            prev_fb = calloc(total, sizeof(Cell));
            for (size_t i = 0; i < total; i++) prev_fb[i].ch = 0;

            road_top = rows - 19;
            if (road_top < 3) road_top = 3;

            for (int i = 0; i < MAX_STARS; i++) {
                stars[i].x = rand_ri(0, cols - 1);
                int max_sy = road_top - 3;
                if (max_sy < 1) max_sy = 1;
                stars[i].y = rand_ri(0, max_sy);
                stars[i].phase = (float)(rand_d() * 6.28318);
                stars[i].big = (rand() % 4 == 0);
                int cr = rand() % (NUM_CAR_COLORS + 4);
                if (cr < NUM_CAR_COLORS) {
                    stars[i].col = CAR_COLORS[cr];
                } else if (cr == NUM_CAR_COLORS) {
                    stars[i].col = CREAM;
                } else if (cr == NUM_CAR_COLORS + 1) {
                    stars[i].col = SAND;
                } else {
                    stars[i].col = GRAY;
                }
            }
            memset(shooting, 0, sizeof(shooting));

            for (int i = 0; i < MAX_CLOUDS; i++) {
                clouds[i].x = (float)rand_ri(0, cols - 1);
                clouds[i].y = rand_ri(1, road_top > 5 ? 3 : 1);
                clouds[i].w = rand_ri(9, 15);
                clouds[i].speed = 0.8f + (float)rand_d() * 1.1f;
            }

            memset(vehicles, 0, sizeof(vehicles));
            for (int i = 0; i < 10; i++) {
                spawn_vehicle(vehicles, i, cols, true);
            }

            char clr[48];
            int clen = snprintf(clr, sizeof(clr), "\033[48;2;%u;%u;%um\033[2J", BG.r, BG.g, BG.b);
            (void)!write(STDOUT_FILENO, clr, (size_t)clen);
        }

        if (!paused && fb && prev_fb) {
            t_elapsed += dt;

            /* Spawn continuo de tráfico */
            if (now >= next_spawn) {
                for (int i = 0; i < MAX_VEHICLES; i++) {
                    if (!vehicles[i].active) {
                        spawn_vehicle(vehicles, i, cols, false);
                        break;
                    }
                }
                next_spawn = now + 0.35 + rand_d() * 0.55;
            }

            /* Nubes */
            for (int i = 0; i < MAX_CLOUDS; i++) {
                clouds[i].x += clouds[i].speed * (float)dt;
                if (clouds[i].x > cols + 4) clouds[i].x = (float)(-clouds[i].w - 4);
            }

            /* Estrellas fugaces */
            if (road_top >= 5 && now >= next_shoot) {
                for (int i = 0; i < MAX_SHOOTING; i++) {
                    if (shooting[i].active) continue;
                    bool from_left = (rand() % 2 == 0);
                    shooting[i].active = true;
                    shooting[i].x = from_left ? (float)rand_ri(0, cols / 2) : (float)rand_ri(cols / 2, cols - 1);
                    shooting[i].y = (float)rand_ri(0, road_top > 6 ? road_top / 2 : 1);
                    shooting[i].vx = from_left ? (28.0f + (float)rand_d() * 14.0f) : -(28.0f + (float)rand_d() * 14.0f);
                    shooting[i].vy = 4.5f + (float)rand_d() * 3.5f;
                    shooting[i].tail_len = rand_ri(6, 11);
                    shooting[i].col = CAR_COLORS[rand() % NUM_CAR_COLORS];
                    break;
                }
                next_shoot = now + 1.8 + rand_d() * 2.8;
            }
            for (int i = 0; i < MAX_SHOOTING; i++) {
                ShootingStar *ss = &shooting[i];
                if (!ss->active) continue;
                ss->x += ss->vx * (float)dt;
                ss->y += ss->vy * (float)dt;
                if (ss->y >= road_top - 2 || ss->x < -12 || ss->x > cols + 12) {
                    ss->active = false;
                }
            }

            /* Evitar colisiones dentro del mismo carril */
            for (int i = 0; i < MAX_VEHICLES; i++) {
                Vehicle *v = &vehicles[i];
                if (!v->active) continue;
                const VehicleSprite *sp = &VEHICLE_SPRITES[v->sprite_idx];
                float target_speed = v->base_speed;
                float min_gap = 1e9f;
                float ahead_speed = v->base_speed;

                for (int j = 0; j < MAX_VEHICLES; j++) {
                    if (i == j || !vehicles[j].active || vehicles[j].lane != v->lane) continue;
                    const VehicleSprite *osp = &VEHICLE_SPRITES[vehicles[j].sprite_idx];
                    float gap = (v->dir > 0)
                        ? (vehicles[j].x - (v->x + sp->w))
                        : (v->x - (vehicles[j].x + osp->w));
                    if (gap >= -1.0f && gap < min_gap) {
                        min_gap = gap;
                        ahead_speed = vehicles[j].speed;
                    }
                }
                if (min_gap < 5.0f && ahead_speed < target_speed) {
                    target_speed = ahead_speed;
                }
                v->speed = target_speed;
                v->x += v->dir * v->speed * (float)dt;

                if (v->dir > 0 && v->x > cols + 6) v->active = false;
                if (v->dir < 0 && v->x + sp->w < -6) v->active = false;
            }

            /* Limpiar framebuffer */
            for (int i = 0; i < cols * rows; i++) {
                fb[i].ch = ' ';
                fb[i].r = BG.r;
                fb[i].g = BG.g;
                fb[i].b = BG.b;
                fb[i].bold = false;
            }

            /* 1. Estrellas coloridas, fugaces y luna */
            if (road_top >= 4) {
                for (int i = 0; i < MAX_STARS; i++) {
                    double tw = sin(t_elapsed * 1.9 + stars[i].phase);
                    if (tw < -0.78) continue;
                    char ch = (stars[i].big && tw > 0.30) ? '*' : ((i % 6 == 0 && tw > 0.05) ? '+' : '.');
                    Color sc = (tw > 0.55 && stars[i].big) ? CREAM : stars[i].col;
                    put_cell(fb, cols, rows, stars[i].x, stars[i].y, ch, sc, stars[i].big && tw > 0.35);
                }
                for (int i = 0; i < MAX_SHOOTING; i++) {
                    ShootingStar *ss = &shooting[i];
                    if (!ss->active) continue;
                    float norm = sqrtf(ss->vx * ss->vx + ss->vy * ss->vy);
                    if (norm < 0.001f) continue;
                    float dx = -ss->vx / norm;
                    float dy = -ss->vy / norm;
                    for (int k = ss->tail_len; k >= 0; k--) {
                        int tx = (int)(ss->x + dx * (float)k);
                        int ty = (int)(ss->y + dy * (float)k);
                        if (ty >= road_top - 1) continue;
                        char ch = (k == 0) ? '*' : ((k <= 2) ? ((ss->vx > 0) ? '\\' : '/') : (k <= 5 ? '-' : '.'));
                        Color c = (k == 0) ? CREAM : ((k <= 5) ? ss->col : DARK);
                        put_cell(fb, cols, rows, tx, ty, ch, c, k <= 1);
                    }
                }
                if (cols > 20 && road_top >= 6) {
                    int mx = cols - 12;
                    put_str(fb, cols, rows, mx, 1, " .-. ", CREAM, true);
                    put_str(fb, cols, rows, mx, 2, "(   )", CREAM, true);
                    put_str(fb, cols, rows, mx, 3, " '-' ", YELLOW, false);
                }
                for (int i = 0; i < MAX_CLOUDS; i++) {
                    int cx = (int)clouds[i].x;
                    int cy = clouds[i].y;
                    put_str(fb, cols, rows, cx, cy, " .---. ", DARK, false);
                    put_str(fb, cols, rows, cx - 1, cy + 1, "(_____)", DARK, false);
                }
            }

            /* 2. Skyline / edificios lejanos */
            if (road_top >= 5) {
                int base_y = road_top - 2;
                int x = 0;
                int idx = 0;
                while (x < cols) {
                    int bw = 5 + ((idx * 7 + 3) % 6);
                    int bh = 2 + ((idx * 5 + 1) % (road_top > 10 ? 5 : 3));
                    if (bh > road_top - 3) bh = road_top - 3;
                    for (int h = 0; h < bh; h++) {
                        int y = base_y - h;
                        for (int bx = 0; bx < bw && x + bx < cols; bx++) {
                            if (h == bh - 1) {
                                put_cell(fb, cols, rows, x + bx, y, '_', DARK, false);
                            } else if (bx == 0 || bx == bw - 1) {
                                put_cell(fb, cols, rows, x + bx, y, '|', DARK, false);
                            } else if ((bx % 2 == 1) && ((x + bx + y * 3 + idx) % 5 == 0)) {
                                put_cell(fb, cols, rows, x + bx, y, '.', YELLOW, false);
                            }
                        }
                    }
                    x += bw + 1;
                    idx++;
                }
            }

            /* 3. Árboles y postes de luz al borde superior */
            if (road_top >= 2) {
                for (int x = 4; x < cols; x += 22) {
                    int py = road_top - 1;
                    put_cell(fb, cols, rows, x, py, '|', GRAY, false);
                    if (py - 1 >= 0) {
                        put_cell(fb, cols, rows, x, py - 1, '|', GRAY, false);
                        put_cell(fb, cols, rows, x + 1, py - 1, '_', GRAY, false);
                    }
                    if (py - 2 >= 0) {
                        put_cell(fb, cols, rows, x + 1, py - 2, 'o', YELLOW, true);
                    }
                    /* Halo de luz suave */
                    put_cell(fb, cols, rows, x + 1, py, '.', YELLOW, false);
                }
                for (int x = 13; x < cols; x += 22) {
                    int ty = road_top - 1;
                    put_cell(fb, cols, rows, x, ty, '|', SAND, false);
                    if (ty - 1 >= 0) put_str(fb, cols, rows, x - 1, ty - 1, "/|\\", GREEN_D, false);
                    if (ty - 2 >= 0) put_str(fb, cols, rows, x - 1, ty - 2, "^^^", GREEN, false);
                }
            }

            /* 4. Estructura de la autopista */
            int border_top = road_top;
            int divider_mid1 = road_top + 9;
            int divider_mid2 = road_top + 10;
            int border_bot = road_top + 18;
            int dash_offset = (int)(t_elapsed * 4.0) % 8;

            for (int x = 0; x < cols; x++) {
                /* Bordes / hombros */
                put_cell(fb, cols, rows, x, border_top, '=', SAND, false);
                put_cell(fb, cols, rows, x, border_bot, '=', SAND, false);

                /* Mediana central */
                put_cell(fb, cols, rows, x, divider_mid1, '-', YELLOW, true);
                put_cell(fb, cols, rows, x, divider_mid2, '-', YELLOW, true);

                /* Líneas discontinuas entre carriles 0/1 y 2/3 */
                if (((x - dash_offset) & 7) < 4) {
                    put_cell(fb, cols, rows, x, road_top + 4, '-', GRAY, false);
                }
                if (((x + dash_offset) & 7) < 4) {
                    put_cell(fb, cols, rows, x, road_top + 13, '-', GRAY, false);
                }

                /* Asfalto sutil */
                if (x % 9 == 0) {
                    put_cell(fb, cols, rows, x, road_top + 2, '.', ASPHALT, false);
                    put_cell(fb, cols, rows, x, road_top + 15, '.', ASPHALT, false);
                }
            }

            /* 5. Vehículos */
            bool siren_flip = ((int)(t_elapsed * 6.0) % 2) == 0;
            for (int i = 0; i < MAX_VEHICLES; i++) {
                Vehicle *v = &vehicles[i];
                if (!v->active) continue;
                const VehicleSprite *sp = &VEHICLE_SPRITES[v->sprite_idx];
                int vx = (int)v->x;
                int vy = lane_ground_y(road_top, v->lane) - sp->h + 1;
                const char *const *lines = (v->dir > 0) ? sp->right : sp->left;

                for (int ry = 0; ry < sp->h; ry++) {
                    const char *line = lines[ry];
                    for (int rx = 0; line[rx] != '\0'; rx++) {
                        char ch = line[rx];
                        Color c = v->body;
                        bool bold = false;

                        if (ch == 'o' && ry == sp->h - 1) {
                            /* Ruedas */
                            c = GRAY;
                        } else if ((ch == 'D' || ch == 'C') && ry == sp->h - 1) {
                            /* Faros */
                            c = honk_flash ? CREAM : YELLOW;
                            bold = true;
                        } else if (ch == '*' && (v->sprite_idx == V_POLICE || v->sprite_idx == V_AMBULANCE)) {
                            /* Sirena roja/azul alternando */
                            c = siren_flip ? RED : BLUE;
                            bold = true;
                        } else if (ch == '!' && (v->sprite_idx == V_POLICE || v->sprite_idx == V_AMBULANCE)) {
                            c = siren_flip ? BLUE : RED;
                            bold = true;
                        } else if (ch == '+' && v->sprite_idx == V_AMBULANCE) {
                            c = RED;
                            bold = true;
                        } else if (ch == '[' || ch == ']') {
                            if (ry == 1 && v->sprite_idx == V_BUS) {
                                c = YELLOW;
                                bold = true;
                            } else {
                                c = DARK;
                            }
                        } else if (ch == '=' && ry == sp->h - 1) {
                            c = v->body;
                        } else if (ch == '>' || ch == '<') {
                            c = (v->dir > 0 && ch == '>') || (v->dir < 0 && ch == '<') ? YELLOW : v->body;
                            bold = (c.r == YELLOW.r && c.g == YELLOW.g);
                        } else {
                            bold = (v->sprite_idx == V_SPORTS || v->sprite_idx == V_POLICE || v->sprite_idx == V_AMBULANCE);
                        }

                        put_cell(fb, cols, rows, vx + rx, vy + ry, ch, c, bold);
                    }
                }

                /* Haz de luz de faros hacia delante */
                int beam_y = vy + sp->h - 1;
                if (v->dir > 0) {
                    int bx = vx + sp->w;
                    Color bc = honk_flash ? CREAM : YELLOW;
                    put_cell(fb, cols, rows, bx, beam_y, '-', bc, honk_flash);
                    put_cell(fb, cols, rows, bx + 1, beam_y, '.', honk_flash ? YELLOW : DARK, false);
                } else {
                    int bx = vx - 1;
                    Color bc = honk_flash ? CREAM : YELLOW;
                    put_cell(fb, cols, rows, bx, beam_y, '-', bc, honk_flash);
                    put_cell(fb, cols, rows, bx - 1, beam_y, '.', honk_flash ? YELLOW : DARK, false);
                }
            }

            /* 6. Césped / borde inferior */
            if (border_bot + 1 < rows) {
                for (int x = 0; x < cols; x++) {
                    char gc = ((x * 13) % 7 == 0) ? '^' : ((x % 3 == 0) ? '.' : '_');
                    Color gcol = ((x * 13) % 7 == 0) ? GREEN : GREEN_D;
                    put_cell(fb, cols, rows, x, border_bot + 1, gc, gcol, false);
                }
            }

            /* Render incremental */
            out.len = 0;
            char tmp[64];
            int last_r = -1, last_g = -1, last_b = -1, last_bold = -1;
            int nbg = snprintf(tmp, sizeof(tmp), "\033[48;2;%u;%u;%um", BG.r, BG.g, BG.b);
            buf_append(&out, tmp, (size_t)nbg);

            for (int y = 0; y < rows; y++) {
                for (int x = 0; x < cols; x++) {
                    int idx = y * cols + x;
                    Cell *c = &fb[idx];
                    Cell *p = &prev_fb[idx];
                    if (c->ch == p->ch && c->r == p->r && c->g == p->g && c->b == p->b && c->bold == p->bold) {
                        continue;
                    }
                    int n = snprintf(tmp, sizeof(tmp), "\033[%d;%dH", y + 1, x + 1);
                    buf_append(&out, tmp, (size_t)n);
                    if (c->r != last_r || c->g != last_g || c->b != last_b || (int)c->bold != last_bold) {
                        n = snprintf(tmp, sizeof(tmp), "\033[%d;38;2;%u;%u;%um", c->bold ? 1 : 0, c->r, c->g, c->b);
                        buf_append(&out, tmp, (size_t)n);
                        last_r = c->r;
                        last_g = c->g;
                        last_b = c->b;
                        last_bold = (int)c->bold;
                    }
                    buf_append(&out, &c->ch, 1);
                    *p = *c;
                }
            }

            if (out.len > (size_t)nbg) {
                (void)!write(STDOUT_FILENO, out.data, out.len);
            }
        }

        struct timespec sleep_ts = { 0, 33000000L }; /* ~30 FPS */
        nanosleep(&sleep_ts, NULL);
    }

    free(fb);
    free(prev_fb);
    free(out.data);
    return 0;
}
