#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#if defined(_MSC_VER) && _MSC_VER >= 1920   // VS 2019
    #include <SDL.h>
    #include <SDL_image.h>

    #define GIF_ASSERT(x, y) if(!x) {                        \
        printf("Assertion Failed: %s\n",y); \
        __debugbreak(); }
#elif defined(_WIN32) // MinGW / other Windows GCC
    #include <SDL.h>
    #include <SDL_image.h>

    #define GIF_ASSERT(x, y) if(!x){ printf("Assertion Failed: %s\n",y); }
#elif defined(__unix__) // w/ g++ compiler
    #include <SDL2/SDL.h>
    #include <SDL2/SDL_image.h>

    #define GIF_ASSERT(x, y) if(!x){ printf("Assertion Failed: %s\n",y);}
#elif defined(__SWITCH__)
    #include <SDL.h>
    #include <SDL_image.h>
    #include <switch.h>
    #include <unistd.h>

    #define GIF_ASSERT(x, y) if(!x){}
#else
    #error Unsupported Editor/Platform, You re on your own buddy.
#endif

#define RED     (SDL_Color){255, 90, 90, 255 }
#define BLUE    (SDL_Color){90,  90, 255,255 }
#define GREEN   (SDL_Color){90, 255, 90, 255 }
#define WHITE   (SDL_Color){217, 217, 217, 255 }
#define BLACK   (SDL_Color){18, 18, 18, 255 }
#define GRAY    (SDL_Color){90, 90, 90, 255 }

typedef struct Vec2i {
    int x, y;
} Vec2i;

typedef struct Vec2f {
    float x, y;
} Vec2f;

typedef struct Bullet {
    Vec2i position;
    Vec2i motion;
    SDL_Color color;
    int life_time;
} Bullet;

typedef struct Enemy {
    Vec2i position;
    Vec2i motion;
    SDL_Color color;
    int health;
    int shoot_timer;
} Enemy;

typedef struct Player {
    Vec2f position;
    SDL_Texture* texture;
    bool isDead;
    int score;
} Player;

#define BL_LIFETIME 60*4
#define BL_W 8
#define BL_H 8
#define BL_MV_SPD 6
#define BL_MAX_COUNT 64

#define EN_W 32
#define EN_H 32
#define EN_SPAWN_POS    (Vec2i){ 600, rand() % 304 + 16}
#define EN_SPAWN_TIMER  rand() % 240 + 60
#define EN_SHT_TIMER    rand() % 45 + 15
#define EN_SHT_POS      (Vec2i){e->position.x - 8, e->position.y + 12}

#define KEY_DN (IsControllerKeyDown(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || IsKeyDown(SDL_SCANCODE_S))
#define KEY_UP (IsControllerKeyDown(SDL_CONTROLLER_BUTTON_DPAD_UP)   || IsKeyDown(SDL_SCANCODE_W))
#define KEY_SHOOT (IsControllerKeyDown(SDL_CONTROLLER_BUTTON_A)      || IsKeyDown(SDL_SCANCODE_SPACE))
#define KEY_RESTART (IsControllerKeyDown(SDL_CONTROLLER_BUTTON_START) || IsKeyDown(SDL_SCANCODE_RETURN))

#define PL_COLOR BLUE
#define PL_W  32
#define PL_H  32
#define PL_MV_SPD 4
#define PL_FIRE_SPD 10

#define PL_BL_MOT (Vec2i){6, 0}
#define PL_SH_POS (Vec2i){player.position.x + 32, player.position.y + 12}

#define FPS_TIME_MARGIN 250

const Uint8* KeyboardStates;
SDL_Renderer* renderer = NULL;
SDL_Window* window = NULL;
bool close_window = false;
SDL_GameController* controller = NULL;
Player player;
Enemy enemies[8];
Bullet all_bullets[BL_MAX_COUNT];
SDL_Texture* en_texture = NULL;
uint32_t frame_times[FPS_TIME_MARGIN];

// Window
void CreateWindow(const char* title, int width, int height, SDL_WindowFlags flags);
void DestroyWindow();
void DoEvents();
void RenderScreen();
void ClearScreen(SDL_Color color);
bool ShouldWindowClose();
void ToggleFullscreen();
void SetFullscreen(bool state);

// Renderer
void DrawRect(SDL_Rect rect, SDL_Color color);
void DrawLine(Vec2i start_pos, Vec2i end_pos, SDL_Color color);
void DrawTriangle(Vec2i pos1, Vec2i pos2, Vec2i pos3, SDL_Color color);
void DrawPixel(Vec2i pos, SDL_Color color);
void DrawFillRect(SDL_Rect rect, SDL_Color color);
SDL_Texture* LoadTexture(const char* file_path);
void DestroyTexture(SDL_Texture* texture);
void DrawTexture(SDL_Texture* texture, Vec2i position);
void DrawTextureEx(SDL_Texture* texture, Vec2i position, bool vflip, bool hflip);
void DrawTexturePro(SDL_Texture* texture, SDL_Rect src, SDL_Rect dst, double Angle, SDL_Point center, bool vflip, bool hflip);
void DrawTextureFrame(SDL_Texture* texture, Vec2i pos, SDL_Rect frame);
void SetRenderColor(SDL_Color color);
void SetRenderScale(Vec2f scale);
void SetViewport(SDL_Rect rect);
SDL_Color GetRenderColor();
Vec2f     GetRenderScale();
SDL_Rect  GetViewport();

// Input
bool IsKeyDown(SDL_Scancode key);
Vec2i GetMousePosition(void);
bool IsMouseKeyDown(int key);
bool IsMouseOver(SDL_Rect shape);
void InitController();
void CloseController();
bool IsControllerKeyDown(int key);

// Widgets
bool CreateButton(SDL_Rect shape, bool make_visible);

// FPS
void CalcFrameTimes();
int GetFPS();
float GetDelta();

// Collision
bool RectRect(SDL_Rect rect1, SDL_Rect rect2);
bool RectPoint(SDL_Rect r, Vec2i p);

// Bullets
void InitBullets();
void CreateBullet(Vec2i pos, Vec2i mot, SDL_Color color);
void UpdateBullets();
void DrawBullets();
void UpdateBullet(Bullet* b);
void DrawBullet(Bullet* b);
SDL_Rect GetBulletHitbox(Bullet* b);

// Enemies
void InitEnemies();
void DeleteEnemies();
void CreateEnemy();
void UpdateEnemies();
void DrawEnemies();
SDL_Rect GetEnemyHitbox(Enemy* e);
void UpdateEnemy(Enemy* e);
void DrawEnemy(Enemy* e);

// Player
void CreatePlayer();
void DeletePlayer();
void UpdatePlayer();
void DrawPlayer();
SDL_Rect GetPlayerHitbox();

// Game
void InitGame();
void UpdateGame();
void DrawGame();
void CleanUpGame();

void CreateWindow(const char* title, int width, int height, SDL_WindowFlags flags) {
    #ifdef __SWITCH__
        romfsInit();
        chdir("romfs:/");
    #endif

    GIF_ASSERT(!SDL_Init(SDL_INIT_EVERYTHING),  SDL_GetError());
    GIF_ASSERT( IMG_Init(IMG_INIT_PNG),        SDL_GetError());

    window   = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
    GIF_ASSERT(window, "Failed To Create a SDL Window");

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_TARGETTEXTURE);
    GIF_ASSERT(renderer, "Failed To Create a SDL Renderer");

    KeyboardStates = SDL_GetKeyboardState(NULL);

    printf("Window Created\n");
}

void DestroyWindow() {
    SDL_DestroyWindow  (window);
    SDL_DestroyRenderer(renderer);
    IMG_Quit();
    SDL_Quit();
    printf("Window Destroyed\n");
}

void DoEvents() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:
            close_window = true; break;
        default:
            break;
        }
    }
}

void RenderScreen() {
    SDL_RenderPresent(renderer);
    CalcFrameTimes();
}

void ClearScreen(SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(renderer);
}

bool ShouldWindowClose() {
    return close_window;
}

void ToggleFullscreen() {
    SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
}

void SetFullscreen(bool state) {
    SDL_SetWindowFullscreen(window, state);
}

void SetRenderColor(SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void SetRenderScale(Vec2f scale) {
    SDL_RenderSetScale(renderer, scale.x, scale.y);
}

void SetViewport(SDL_Rect rect) {
    SDL_RenderSetViewport(renderer, &rect);
}

SDL_Color GetRenderColor() {
    SDL_Color color;
    SDL_GetRenderDrawColor(renderer, &color.r, &color.g, &color.b, &color.a);
    return color;
}

Vec2f GetRenderScale() {
    Vec2f scale;
    SDL_RenderGetScale(renderer, &scale.x, &scale.y);
    return scale;
}

SDL_Rect GetViewport() {
    SDL_Rect rect;
    SDL_RenderGetViewport(renderer, &rect);
    return rect;
}

void DrawRect(SDL_Rect rect, SDL_Color color) {
    SetRenderColor(color);
    SDL_RenderDrawRect(renderer, &rect);
}

void DrawLine(Vec2i sp, Vec2i ep, SDL_Color color) {
    SetRenderColor(color);
    SDL_RenderDrawLine(renderer, sp.x, sp.y, ep.x, ep.y);
}

void DrawTriangle(Vec2i p1, Vec2i p2, Vec2i p3, SDL_Color color) {
    SetRenderColor(color);
    SDL_RenderDrawLine(renderer, p1.x, p1.y, p2.x, p2.y);
    SDL_RenderDrawLine(renderer, p2.x, p2.y, p3.x, p3.y);
    SDL_RenderDrawLine(renderer, p3.x, p3.y, p1.x, p1.y);
}

void DrawPixel(Vec2i pos, SDL_Color color) {
    SetRenderColor(color);
    SDL_Rect point = { pos.x, pos.y, 1, 1 };
    SDL_RenderFillRect(renderer, &point);
}

void DrawFillRect(SDL_Rect rect, SDL_Color color) {
    SetRenderColor(color);
    SDL_RenderFillRect(renderer, &rect);
}

SDL_Texture* LoadTexture(const char* fpath) {
    SDL_Texture* texture = IMG_LoadTexture(renderer, fpath);
    GIF_ASSERT(texture, SDL_GetError());
    return texture;
}

void DestroyTexture(SDL_Texture* texture) {
    SDL_DestroyTexture(texture);
}

void DrawTexture(SDL_Texture* texture, Vec2i pos) {
    SDL_Rect src = {0,0,0,0};
    SDL_QueryTexture(texture, NULL, NULL, &src.w, &src.h);
    SDL_Rect dst = src;
    dst.x = pos.x;
    dst.y = pos.y;
    SDL_RenderCopy(renderer, texture, &src, &dst);
}

void DrawTextureEx(SDL_Texture* texture, Vec2i pos, bool vflip, bool hflip) {
    SDL_Rect src = { 0,0,0,0 };
    SDL_QueryTexture(texture, NULL, NULL, &src.w, &src.h);
    SDL_Rect dst = src;
    dst.x = pos.x;
    dst.y = pos.y;
    DrawTexturePro(texture, src, dst, 0.0f, (SDL_Point) {0,0}, vflip, hflip);
}

void DrawTexturePro(SDL_Texture* texture, SDL_Rect src, SDL_Rect dst, double Angle, SDL_Point center, bool vflip, bool hflip) {
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    flip |= SDL_FLIP_VERTICAL   * (vflip * 1);
    flip |= SDL_FLIP_HORIZONTAL * (hflip * 1);
    SDL_RenderCopyEx(renderer, texture, &src, &dst, 0.0f, &center, flip);
}

void DrawTextureFrame(SDL_Texture* texture, Vec2i pos, SDL_Rect src) {
    SDL_Rect dst = src;
    dst.x = pos.x;
    dst.y = pos.y;
    SDL_RenderCopy(renderer, texture, &src, &dst);
}

bool IsKeyDown(SDL_Scancode key) {
    return KeyboardStates[key];
}

Vec2i GetMousePosition(void) {
    int mx, my;
    SDL_GetMouseState(&mx, &my);
    Vec2f rs = GetRenderScale();
    mx /= (int)rs.x;
    my /= (int)rs.y;
    return (Vec2i) { mx, my };
}

bool IsMouseKeyDown(int key) {
    return SDL_GetMouseState(NULL, NULL) & SDL_BUTTON(key);
}

bool IsMouseOver(SDL_Rect sh) {
    Vec2i mp = GetMousePosition();
    return  (mp.x >= sh.x && mp.x < sh.x + sh.w) &&
            (mp.y >= sh.y && mp.y < sh.y + sh.h);
}

void InitController() {
    controller = SDL_GameControllerOpen(0);
}

void CloseController() {
    if (controller != NULL)
    {
        SDL_GameControllerClose(controller);
    }
}

bool IsControllerKeyDown(int key)
{
    return SDL_GameControllerGetButton(controller, (SDL_GameControllerButton)key) == 1;
}

bool CreateButton(SDL_Rect shape, bool make_visible) {
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    if (make_visible)
    {
        SDL_RenderDrawRect(renderer, &shape);
    }
    if (IsMouseOver(shape) && IsMouseKeyDown(SDL_BUTTON_LEFT))
    {
        if (make_visible)
            SDL_RenderFillRect(renderer, &shape);
        return true;
    }
    return false;
}

void CalcFrameTimes()
{
    static int idx = 0;
    static uint32_t prev;
    frame_times[idx] = SDL_GetTicks() - prev;
    prev = SDL_GetTicks();
    idx += 1;
    if (idx >= FPS_TIME_MARGIN)
    {
        idx = 0;
    }
}

int GetFPS()
{
    int frames = 0;
    for (int i = 0; i < FPS_TIME_MARGIN; i++)
    {
        frames += frame_times[i];
    }
    return 1.0f / ((frames / (FPS_TIME_MARGIN * 1.0f)) / 1000.0f);
}

float GetDelta() {
    return 0.0f;
}

bool RectRect(SDL_Rect rect1, SDL_Rect rect2) {
    return
        rect1.x < rect2.x + rect2.w &&
        rect1.x + rect1.w > rect2.x &&
        rect1.y < rect2.y + rect2.h &&
        rect1.y + rect1.h > rect2.y;
}

bool RectPoint(SDL_Rect r, Vec2i p) {
    return
        (p.x >= r.x && p.x < r.x + r.w) &&
        (p.y >= r.y && p.y < r.y + r.h);
}

void InitBullets() {
    for (int i = 0; i < BL_MAX_COUNT; i++)
    {
        Bullet no_bullet;
        no_bullet.life_time = -1;
        all_bullets[i] = no_bullet;
    }
}

void CreateBullet(Vec2i pos, Vec2i mot, SDL_Color color) {
    Bullet b;
    b.position = pos;
    b.motion = mot;
    b.color = color;
    b.life_time = BL_LIFETIME;
    for (int i = 0; i < BL_MAX_COUNT; i++)
    {
        if (all_bullets[i].life_time <= 0)
        {
            all_bullets[i] = b;
            break;
        }
    }
}

void UpdateBullets() {
    for (int i = 0; i < BL_MAX_COUNT; i++)
    {
        Bullet* b = &all_bullets[i];
        if (b->life_time > 0)
        {
            UpdateBullet(b);
        }
    }
}

void DrawBullets() {
    for (int i = 0; i < BL_MAX_COUNT; i++)
    {
        Bullet* b = &all_bullets[i];
        if (b->life_time > 0)
        {
            DrawBullet(b);
        }
    }
}

SDL_Rect GetBulletHitbox(Bullet* b) {
    SDL_Rect dst = { 0,0, BL_W, BL_H };
    dst.x = b->position.x;
    dst.y = b->position.y;
    return dst;
}

void UpdateBullet(Bullet* b) {
    b->life_time -= 1;
    b->position.y += b->motion.y;
    b->position.x += b->motion.x;
    if (b->motion.x < 0)
    {
        SDL_Rect bl = GetBulletHitbox(b);
        SDL_Rect pl = GetPlayerHitbox();
        if (RectRect(pl, bl))
        {
            printf("Died with a score of: %i\n", player.score);
            player.isDead = true;
            b->life_time = -1;
        }
    }
    else if (b->motion.x > 0)
    {
        for (int i = 0; i < 8; i++)
        {
            Enemy* e = &enemies[i];
            SDL_Rect bl = GetBulletHitbox(b);
            SDL_Rect en = GetEnemyHitbox(e);
            if (RectRect(en, bl) && e->health > 0)
            {
                e->health -= 1;
                b->life_time = -1;
                player.score += 1;
                break;
            }
        }
    }
}

void DrawBullet(Bullet* b) {
    SDL_Rect dst = GetBulletHitbox(b);
    DrawFillRect(dst, b->color);
}

void InitEnemies() {
    if (en_texture == NULL)
    {
        en_texture = LoadTexture("assets/enemy.png");
    }
    for (int i = 0; i < 8; i++)
    {
        Enemy no_enemy;
        no_enemy.health = -1;
        enemies[i] = no_enemy;
    }
}

void DeleteEnemies() {
    DestroyTexture(en_texture);
}

void CreateEnemy() {
    Enemy e;
    e.health = 3;
    e.position = EN_SPAWN_POS;
    e.motion = (Vec2i){ 0, 2 };
    e.color = RED;
    e.shoot_timer = EN_SHT_TIMER;
    for (int i = 0; i < 8; i++)
    {
        if (enemies[i].health <= 0)
        {
            enemies[i] = e;
            break;
        }
    }
}

void UpdateEnemies() {
    static int spawn_timer = 0;
    if (spawn_timer <= 0)
    {
        spawn_timer = EN_SPAWN_TIMER;
        CreateEnemy();
    }
    spawn_timer -= 1;
    for (int i = 0; i < 8; i++)
    {
        Enemy* e = &enemies[i];
        if (e->health > 0)
        {
            UpdateEnemy(e);
        }
    }
}

void DrawEnemies() {
    for (int i = 0; i < 8; i++)
    {
        Enemy* e = &enemies[i];
        if (e->health > 0)
        {
            DrawEnemy(e);
        }
    }
}

SDL_Rect GetEnemyHitbox(Enemy* e) {
    SDL_Rect dst;
    dst.x = e->position.x;
    dst.y = e->position.y;
    dst.w = EN_W;
    dst.h = EN_H;
    return dst;
}

void UpdateEnemy(Enemy* e) {
    e->shoot_timer -= 1;
    e->position.x += e->motion.x;
    e->position.y += e->motion.y;
    if (e->position.y <= 16 || e->position.y >= (720 / 2) - 40)
        e->motion.y *= -1;
    if (e->shoot_timer <= 0)
    {
        CreateBullet(EN_SHT_POS, (Vec2i){ -8, 0 }, RED);
        e->shoot_timer = EN_SHT_TIMER;
    }
}

void DrawEnemy(Enemy* e) {
    DrawTextureFrame(en_texture, e->position, (SDL_Rect) { 0, 0, 32, 32 });
}

void CreatePlayer() {
    player.position = (Vec2f){ 24 , (720/2) / 2 };
    player.isDead = false;
    player.score = 0;
    if (player.texture == NULL)
    {
        player.texture = LoadTexture("assets/player.png");
    }
}

void DeletePlayer() {
    DestroyTexture(player.texture);
}

void UpdatePlayer() {
    static int shoot_timer = 0;
    if (KEY_UP && player.position.y > 8)
    {
        player.position.y -= PL_MV_SPD;
    }
    if (KEY_DN && player.position.y < (720/2)-48)
    {
        player.position.y += PL_MV_SPD;
    }
    if (KEY_SHOOT && shoot_timer <= 0)
    {
        CreateBullet(PL_SH_POS, PL_BL_MOT, BLUE);
        shoot_timer = PL_FIRE_SPD;
    }
    else
    {
        shoot_timer -= 1;
    }
}

void DrawPlayer() {
    Vec2i pos;
    pos.x = (int)player.position.x;
    pos.y = (int)player.position.y;
    DrawTextureFrame(player.texture, pos, (SDL_Rect) {0,0,32,32});
}

SDL_Rect GetPlayerHitbox() {
    SDL_Rect dst = { 0,0,PL_W, PL_H };
    dst.x = player.position.x;
    dst.y = player.position.y;
    return dst;
}

void InitGame() {
    InitEnemies();
    InitBullets();
    CreatePlayer();
}

void UpdateGame() {
    if (!player.isDead)
    {
        UpdateBullets();
        UpdateEnemies();
        UpdatePlayer();
    }
    else
    {
        if (KEY_RESTART)
        {
            InitGame();
        }
    }
}

void DrawGame() {
    DrawBullets();
    DrawEnemies();
    DrawPlayer();
}

void CleanUpGame() {
    DeletePlayer();
    DeleteEnemies();
}

#undef main
int main(int argc, char** args)
{
    CreateWindow("The very sad SpaceShootingGame :(", 1280, 720, SDL_WINDOW_SHOWN);
    SetRenderScale((Vec2f) {2.0f, 2.0f});
    InitGame();
    InitController();
    while (!ShouldWindowClose())
    {
        DoEvents();
        if (IsKeyDown(SDL_SCANCODE_ESCAPE))
        {
            break;
        }
        static bool switched_fullscreen = false;
        if (IsKeyDown(SDL_SCANCODE_F11))
        {
            switched_fullscreen = true;
            ToggleFullscreen();
        }
        else if (!IsKeyDown(SDL_SCANCODE_F11))
        {
            switched_fullscreen = false;
        }
        UpdateGame();
        ClearScreen(BLACK);
        DrawGame();
        RenderScreen();
        SDL_Delay(16);
    }
    CleanUpGame();
    CloseController();
    DestroyWindow();
    return 0;
}
