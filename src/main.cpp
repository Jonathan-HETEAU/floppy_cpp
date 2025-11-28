#include <raylib.h>
#include <raymath.h>
#include <cmath>
#include <string>
#include <list>

const int GAME_UNIT = 64;
const int UNIT_HEIGHT = 20;
const int GAME_HEIGHT = GAME_UNIT * UNIT_HEIGHT;
const int JUMP_SPEED = -64;
const int SPEED_GAME = 32;
const int GRAVITY = 150;

struct Player
{
    float x;
    float y;
    float width;
    float height;
    Rectangle sourceDest;
    float rotation;
};

struct Range
{
    int start;
    int end;
};

struct Column
{
    int x;
    Range space;
    float width;
};

int ScreenWidth;
int ScreenHeight;

Texture2D texturePlayer;
Texture2D textureSeaWeed;
RenderTexture2D textureBackground;

void InitFloppy()
{

    InitWindow(GetMonitorWidth(GetCurrentMonitor()), GetMonitorHeight(GetCurrentMonitor()), "Floppy_cpp");
    ToggleFullscreen();

    ScreenWidth = GetMonitorWidth(GetCurrentMonitor());
    ScreenHeight = GetMonitorHeight(GetCurrentMonitor());

    texturePlayer = LoadTexture((std::string(ASSETS_PATH) + "/png/fish_green_outline.png").c_str());
    textureSeaWeed = LoadTexture((std::string(ASSETS_PATH) + "/png/seaweed_orange_a_outline.png").c_str());

    Texture2D water = LoadTexture((std::string(ASSETS_PATH) + "/png/background_terrain.png").c_str());
    textureBackground = LoadRenderTexture(ScreenWidth, ScreenHeight);

    BeginTextureMode(textureBackground);

    for (int x = 0; x < ScreenWidth; x = x + water.width)
    {
        for (int y = 0; y < ScreenHeight; y = y + water.height)
        {
            DrawTexture(water, x, y, BLUE);
        }
    }

    EndTextureMode();
}

void EndFloppy()
{
    CloseWindow();
}

class FloppyGame
{
private:
    Player player;
    Camera2D camera;
    std::list<Column> columns = {};
    int fishSPeed = 200;
    bool touch = false;

    void updateGravity(float deltatime)
    {
        player.rotation += 60 * deltatime;
        player.rotation = Clamp(player.rotation, -20.f, 20.f);
        player.y += GRAVITY * deltatime;
    }

    void input(float deltaTime)
    {
        if (IsKeyPressed(KEY_SPACE))
        {
            player.y += JUMP_SPEED;
            player.rotation = -20.0f;
        }
    }

    void pushColumn(int x, int min, int max)
    {
        const int space = GetRandomValue(min, max);
        Column colmn = {
            x,
            {space, space + 4},
            GAME_UNIT

        };
        columns.push_back(colmn);
    }

    void updateColumns()
    {

        if (!columns.empty() && columns.front().x < (player.x - camera.offset.x - columns.front().width))
        {
            columns.pop_front();
        }
        int width = ScreenWidth * camera.zoom;
        if (columns.empty())
        {
            pushColumn(player.x + width, 2, UNIT_HEIGHT - 6);
        }
        else
        {
            if (columns.back().x < (player.x + width * 0.6))
            {
                Range prev = columns.back().space;
                pushColumn(player.x + width + (2 * GAME_UNIT), Wrap((prev.start - 5), 2, UNIT_HEIGHT - 6), Wrap((prev.start + 5), 2, UNIT_HEIGHT - 6));
            }
        }
    }

    void updateCollision()
    {
        for (auto col : columns)
        {
            if (col.x > player.x + player.width)
                break;

            if (col.x + col.width < player.x)
                continue;

            if (player.y < col.space.start * GAME_UNIT || player.y + player.height > (col.space.end * GAME_UNIT))
            {
                if (!touch)
                    TraceLog(LOG_INFO, "TOUCH!!");
                touch = true;
                return;
            }
        }
        touch = false;
    }

public:
    FloppyGame()
    {
        this->player = {
            GAME_UNIT,
            (GAME_HEIGHT / 2.f) - (texturePlayer.height / 2.f),
            (float)texturePlayer.width,
            (float)texturePlayer.height,
            {(float)texturePlayer.width / 2, (float)texturePlayer.height / 2, (float)texturePlayer.width, (float)texturePlayer.height},
            0};

        this->camera = {0};
        camera.target = (Vector2){player.x, player.y + (player.height / 2)};
        camera.offset = (Vector2){player.width, ScreenHeight / 2.0f};
        camera.rotation = 0.0f;
        camera.zoom = GAME_HEIGHT / ScreenHeight;
    }

    void update(float detlaTime)
    {
        input(detlaTime);
        updateGravity(detlaTime);
        updateColumns();
        player.x += fishSPeed * detlaTime;
        camera.target.x = player.x;
        updateCollision();
    }

    void draw()
    {
        BeginDrawing();
        DrawTexture(textureBackground.texture, 0, 0, WHITE);

        BeginMode2D(camera);

        for (auto col : columns)
        {
            DrawRectangle((float)col.x, col.space.start * GAME_UNIT, col.width, (col.space.end - col.space.start) * GAME_UNIT, BLUE);
        }
        DrawTexturePro(texturePlayer, {0, 0, player.width, player.height},
                       {player.x + player.width / 2, player.y + player.height / 2, player.width, player.height},
                       {player.width / 2, player.height / 2},
                       player.rotation,
                       WHITE);

        for (auto col : columns)
        {
            DrawRectangleRounded({(float)col.x, (float)col.space.start * GAME_UNIT - ScreenHeight, col.width, (float)ScreenHeight}, 0.50, 1, ORANGE);

            DrawRectangleRounded({(float)col.x, (float)col.space.end * GAME_UNIT, col.width, (float)ScreenHeight}, 0.25, 1, ORANGE);
            DrawTexture(textureSeaWeed, (float)col.x, col.space.end * GAME_UNIT - textureSeaWeed.height, WHITE);
        }
        EndMode2D();

        EndDrawing();
    }
};

int main()
{
    InitFloppy();
    FloppyGame game = FloppyGame();

    while (!WindowShouldClose())
    {
        game.update(GetFrameTime());
        game.draw();
    }

    EndFloppy();
    return 0;
}