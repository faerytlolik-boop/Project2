#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

// Window and tile sizes
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float TILE_SIZE = 40.0f;

// Physics and gameplay settings
const float GRAVITY = 1200.0f;
const float MOVE_SPEED = 300.0f;
const float JUMP_FORCE = -550.0f;
const float STOMP_BOUNCE = -460.0f;
const float ENEMY_SPEED = 95.0f;
const int MAX_JUMPS = 2;
const int START_LIVES = 3;

// Map legend:
// '#' - platform/wall
// 'C' - coin
// 'P' - player spawn
// 'E' - patrolling enemy
// 'F' - level finish
const std::vector<std::vector<std::string>> LEVELS = {
    {
        "                                        ",
        "                                        ",
        "                                  C     ",
        "                                #####   ",
        "                      C                 ",
        "                    #####               ",
        "          C                             ",
        "        #####                 C         ",
        "                            #####       ",
        "   P            C                  F    ",
        "######        #####             #####   ",
        "                        E               ",
        "            C             C             ",
        "          #####         #####           ",
        "########################################"
    },
    {
        "                                            ",
        "                                            ",
        "                                      C     ",
        "                                    #####   ",
        "                          C                 ",
        "                        #####               ",
        "              C                         C   ",
        "            #####                     ##### ",
        "                      E                     ",
        "   P        C       #####                   ",
        "######    #####                 E      F    ",
        "                              #####  #####  ",
        "          C         C                       ",
        "        #####     #####                     ",
        "############################################"
    }
};

enum class GameState {
    MENU,
    ABOUT,
    PLAYING,
    PAUSED,
    VICTORY,
    GAME_OVER
};

struct Coin {
    sf::Sprite sprite;
    sf::Vector2f pos;
    float radius = 10.0f;
    bool collected = false;
};

struct Enemy {
    sf::Sprite sprite;
    float x = 0.0f;
    float y = 0.0f;
    float w = 32.0f;
    float h = 32.0f;
    float vx = ENEMY_SPEED;
    bool alive = true;
};

struct Textures {
    sf::Texture player;
    sf::Texture tile;
    sf::Texture coin;
    sf::Texture enemy;
    sf::Texture finish;
};

bool loadFontSafe(sf::Font& font) {
    const std::vector<std::string> fontPaths = {
        "font.ttf",
        "assets/font.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "arial.ttf"
    };
    for (const auto& path : fontPaths) {
        if (font.loadFromFile(path)) {
            return true;
        }
    }
    return false;
}

bool loadTextureWithFallback(sf::Texture& tex,
    const std::vector<std::string>& paths,
    unsigned int width,
    unsigned int height,
    int mode) {
    for (const auto& path : paths) {
        if (tex.loadFromFile(path)) {
            tex.setSmooth(true);
            return true;
        }
    }

    sf::Image img;
    img.create(width, height, sf::Color::Transparent);

    if (mode == 0) {
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                bool border = (x == 0 || y == 0 || x == width - 1 || y == height - 1);
                img.setPixel(x, y, border ? sf::Color(25, 80, 160) : sf::Color(60, 165, 255));
            }
        }
        for (unsigned int y = 8; y < 14; ++y) {
            for (unsigned int x = 18; x < 25; ++x) {
                img.setPixel(x, y, sf::Color::White);
            }
        }
    }
    else if (mode == 1) {
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                bool border = (x == 0 || y == 0 || x == width - 1 || y == height - 1);
                if (border) {
                    img.setPixel(x, y, sf::Color(35, 85, 35));
                }
                else if (y < height / 4) {
                    img.setPixel(x, y, sf::Color(135, 225, 110));
                }
                else {
                    img.setPixel(x, y, sf::Color(90, 185, 85));
                }
            }
        }
    }
    else if (mode == 2) {
        float cx = width * 0.5f;
        float cy = height * 0.5f;
        float r = std::min(width, height) * 0.45f;
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                float dx = x + 0.5f - cx;
                float dy = y + 0.5f - cy;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist <= r) {
                    bool rim = dist >= r - 2.0f;
                    img.setPixel(x, y, rim ? sf::Color(210, 165, 15) : sf::Color(255, 225, 55));
                }
            }
        }
    }
    else if (mode == 3) {
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                bool border = (x == 0 || y == 0 || x == width - 1 || y == height - 1);
                img.setPixel(x, y, border ? sf::Color(120, 25, 25) : sf::Color(225, 65, 65));
            }
        }
        for (unsigned int y = 9; y < 14; ++y) {
            for (unsigned int x = 7; x < 13; ++x) img.setPixel(x, y, sf::Color::White);
            for (unsigned int x = 19; x < 25; ++x) img.setPixel(x, y, sf::Color::White);
        }
    }
    else {
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                bool border = (x < 2 || y < 2 || x >= width - 2 || y >= height - 2);
                bool inner = (x >= 8 && x < width - 8 && y >= 8 && y < height - 8);
                if (border) {
                    img.setPixel(x, y, sf::Color(255, 215, 70));
                }
                else if (inner) {
                    img.setPixel(x, y, sf::Color(90, 235, 220));
                }
                else {
                    img.setPixel(x, y, sf::Color(40, 120, 150));
                }
            }
        }
    }

    tex.loadFromImage(img);
    tex.setSmooth(true);
    return false;
}

void fitSpriteToSize(sf::Sprite& sprite, float targetW, float targetH) {
    sf::FloatRect bounds = sprite.getLocalBounds();
    if (bounds.width > 0.0f && bounds.height > 0.0f) {
        sprite.setScale(targetW / bounds.width, targetH / bounds.height);
    }
}

void centerText(sf::Text& text, const sf::RectangleShape& box) {
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    text.setPosition(
        box.getPosition().x + box.getSize().x / 2.0f,
        box.getPosition().y + box.getSize().y / 2.0f
    );
}

bool rectsIntersect(float ax, float ay, float aw, float ah,
    float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx &&
        ay < by + bh && ay + ah > by;
}

void resetPlayerTransform(sf::Sprite& player, float playerW, float playerH, sf::Vector2f pos) {
    player.setOrigin(0.0f, 0.0f);
    fitSpriteToSize(player, playerW, playerH);
    player.setPosition(pos);
}

void loadLevel(size_t levelIndex,
    const Textures& textures,
    std::vector<sf::Sprite>& platforms,
    std::vector<Coin>& coins,
    std::vector<Enemy>& enemies,
    sf::Sprite& finishSprite,
    sf::Vector2f& finishPos,
    float finishW,
    float finishH,
    sf::Vector2f& startPos,
    sf::Sprite& player,
    float playerW,
    float playerH,
    sf::Vector2f& velocity,
    bool& isGrounded,
    int& jumpsUsed) {
    platforms.clear();
    coins.clear();
    enemies.clear();
    finishPos = sf::Vector2f(-1000.0f, -1000.0f);

    const auto& map = LEVELS[levelIndex];
    for (size_t row = 0; row < map.size(); ++row) {
        for (size_t col = 0; col < map[row].size(); ++col) {
            char tile = map[row][col];
            float x = static_cast<float>(col) * TILE_SIZE;
            float y = static_cast<float>(row) * TILE_SIZE;

            if (tile == '#') {
                sf::Sprite wall(textures.tile);
                fitSpriteToSize(wall, TILE_SIZE, TILE_SIZE);
                wall.setPosition(x, y);
                platforms.push_back(wall);
            }
            else if (tile == 'P') {
                startPos = sf::Vector2f(x, y);
            }
            else if (tile == 'C') {
                Coin c;
                c.radius = 10.0f;
                c.pos = sf::Vector2f(x + 10.0f, y + 10.0f);
                c.sprite.setTexture(textures.coin);
                fitSpriteToSize(c.sprite, c.radius * 2.0f, c.radius * 2.0f);
                c.sprite.setPosition(c.pos);
                coins.push_back(c);
            }
            else if (tile == 'E') {
                Enemy e;
                e.w = 32.0f;
                e.h = 32.0f;
                e.x = x + (TILE_SIZE - e.w) * 0.5f;
                e.y = y + (TILE_SIZE - e.h);
                e.vx = ENEMY_SPEED;
                e.sprite.setTexture(textures.enemy);
                fitSpriteToSize(e.sprite, e.w, e.h);
                e.sprite.setPosition(e.x, e.y);
                enemies.push_back(e);
            }
            else if (tile == 'F') {
                finishPos = sf::Vector2f(x, y);
                finishSprite.setTexture(textures.finish);
                fitSpriteToSize(finishSprite, finishW, finishH);
                finishSprite.setPosition(finishPos);
            }
        }
    }

    resetPlayerTransform(player, playerW, playerH, startPos);
    velocity = sf::Vector2f(0.0f, 0.0f);
    isGrounded = false;
    jumpsUsed = 0;
}

void respawnPlayer(sf::Sprite& player,
    float playerW,
    float playerH,
    sf::Vector2f startPos,
    sf::Vector2f& velocity,
    bool& isGrounded,
    int& jumpsUsed) {
    resetPlayerTransform(player, playerW, playerH, startPos);
    velocity = sf::Vector2f(0.0f, 0.0f);
    isGrounded = false;
    jumpsUsed = 0;
}

int main() {
    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "2D Platformer C++");
    window.setFramerateLimit(60);

    Textures textures;
    loadTextureWithFallback(textures.player, { "player.png", "assets/player.png" }, 32, 40, 0);
    loadTextureWithFallback(textures.tile, { "tile.png", "assets/tile.png" }, 40, 40, 1);
    loadTextureWithFallback(textures.coin, { "coin.png", "assets/coin.png" }, 24, 24, 2);
    loadTextureWithFallback(textures.enemy, { "enemy.png", "assets/enemy.png" }, 32, 32, 3);
    loadTextureWithFallback(textures.finish, { "finish.png", "assets/finish.png" }, 40, 40, 4);

    const float PLAYER_W = 30.0f;
    const float PLAYER_H = 38.0f;
    const float FINISH_W = 40.0f;
    const float FINISH_H = 40.0f;

    sf::Sprite player(textures.player);
    sf::Sprite finishSprite(textures.finish);
    sf::Vector2f finishPos(-1000.0f, -1000.0f);
    sf::Vector2f startPos;
    sf::Vector2f velocity(0.0f, 0.0f);
    bool isGrounded = false;
    int jumpsUsed = 0;
    bool facingLeft = false;

    size_t currentLevel = 0;
    int score = 0;
    int lives = START_LIVES;

    std::vector<sf::Sprite> platforms;
    std::vector<Coin> coins;
    std::vector<Enemy> enemies;

    loadLevel(currentLevel, textures, platforms, coins, enemies, finishSprite, finishPos,
        FINISH_W, FINISH_H, startPos, player, PLAYER_W, PLAYER_H, velocity, isGrounded, jumpsUsed);

    sf::Font font;
    bool fontLoaded = loadFontSafe(font);

    GameState state = GameState::MENU;
    int selectedOption = 0;

    sf::RectangleShape headerBox(sf::Vector2f(420.0f, 64.0f));
    headerBox.setFillColor(sf::Color(45, 80, 130));
    headerBox.setOutlineThickness(2.0f);
    headerBox.setOutlineColor(sf::Color(110, 165, 255));

    sf::RectangleShape btn1(sf::Vector2f(260.0f, 52.0f));
    sf::RectangleShape btn2(sf::Vector2f(260.0f, 52.0f));
    sf::RectangleShape btn3(sf::Vector2f(260.0f, 52.0f));

    sf::RectangleShape backBtn(sf::Vector2f(220.0f, 48.0f));
    backBtn.setFillColor(sf::Color(70, 150, 95));
    backBtn.setOutlineThickness(2.0f);
    backBtn.setOutlineColor(sf::Color::White);
    backBtn.setPosition((WINDOW_WIDTH - backBtn.getSize().x) / 2.0f, 485.0f);

    sf::RectangleShape overlayDim(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    overlayDim.setFillColor(sf::Color(10, 12, 20, 180));

    sf::Text headerText;
    sf::Text btn1Text;
    sf::Text btn2Text;
    sf::Text btn3Text;
    sf::Text aboutBodyText;
    sf::Text backBtnText;
    sf::Text hudText;

    const std::string aboutContent =
        "1) Tema: Razrabotka 2D-platformera na C++ s ispolzovaniyem SFML.\n\n"
        "2) Cel, zadachi: Sozdat 2D-igru s fizikoy, dvoynym pryzhkom,\n"
        "   vragami, sborom monet, urovnyami, menyu i pauzoy.\n\n"
        "3) Aktualnost: Praktika raboty s igrovym tsiklom, kolliziyami,\n"
        "   spraytami i sostoyaniyami prilozheniya bez gotovykh dvizhkov.\n\n"
        "4) Obyekt / predmet: Obyekt - arkhitektura i geympley platformera;\n"
        "   Predmet - dvizheniye i stolknoveniya, urovni, vragi i UI v SFML.";

    if (fontLoaded) {
        headerText.setFont(font);
        headerText.setCharacterSize(28);
        headerText.setFillColor(sf::Color::White);

        btn1Text.setFont(font);
        btn1Text.setCharacterSize(22);
        btn1Text.setFillColor(sf::Color::White);

        btn2Text.setFont(font);
        btn2Text.setCharacterSize(22);
        btn2Text.setFillColor(sf::Color::White);

        btn3Text.setFont(font);
        btn3Text.setCharacterSize(22);
        btn3Text.setFillColor(sf::Color::White);

        aboutBodyText.setFont(font);
        aboutBodyText.setCharacterSize(19);
        aboutBodyText.setFillColor(sf::Color(235, 240, 250));
        aboutBodyText.setString(aboutContent);
        aboutBodyText.setPosition(75.0f, 140.0f);

        backBtnText.setFont(font);
        backBtnText.setCharacterSize(22);
        backBtnText.setFillColor(sf::Color::White);
        backBtnText.setString("Back");
        centerText(backBtnText, backBtn);

        hudText.setFont(font);
        hudText.setCharacterSize(20);
        hudText.setFillColor(sf::Color::White);
        hudText.setPosition(16.0f, 12.0f);
    }

    sf::View camera(sf::FloatRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    sf::View uiView(sf::FloatRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));

    sf::Clock clock;

    auto updateWindowTitle = [&]() {
        window.setTitle("2D Platformer C++ | Level: " + std::to_string(currentLevel + 1) +
            " | Score: " + std::to_string(score) +
            " | Lives: " + std::to_string(lives));
        };

    auto startNewRun = [&]() {
        currentLevel = 0;
        score = 0;
        lives = START_LIVES;
        facingLeft = false;
        loadLevel(currentLevel, textures, platforms, coins, enemies, finishSprite, finishPos,
            FINISH_W, FINISH_H, startPos, player, PLAYER_W, PLAYER_H, velocity, isGrounded, jumpsUsed);
        updateWindowTitle();
        state = GameState::PLAYING;
        };

    auto damagePlayer = [&]() {
        lives--;
        if (lives <= 0) {
            lives = 0;
            selectedOption = 0;
            state = GameState::GAME_OVER;
        }
        else {
            facingLeft = false;
            respawnPlayer(player, PLAYER_W, PLAYER_H, startPos, velocity, isGrounded, jumpsUsed);
        }
        updateWindowTitle();
        };

    auto applyPlayerFacing = [&]() {
        sf::FloatRect local = player.getLocalBounds();
        if (local.width <= 0.0f || local.height <= 0.0f) return;
        float baseScaleX = PLAYER_W / local.width;
        float baseScaleY = PLAYER_H / local.height;
        sf::Vector2f pos = player.getPosition();

        if (facingLeft) {
            player.setOrigin(local.width, 0.0f);
            player.setScale(-baseScaleX, baseScaleY);
        }
        else {
            player.setOrigin(0.0f, 0.0f);
            player.setScale(baseScaleX, baseScaleY);
        }
        player.setPosition(pos);
        };

    auto tryJump = [&]() {
        if (jumpsUsed < MAX_JUMPS) {
            velocity.y = JUMP_FORCE;
            isGrounded = false;
            jumpsUsed++;
        }
        };

    auto optionCountForState = [&]() {
        return (state == GameState::MENU) ? 3 : 2;
        };

    auto activateOption = [&](int option) {
        if (state == GameState::MENU) {
            if (option == 0) {
                startNewRun();
            }
            else if (option == 1) {
                state = GameState::ABOUT;
            }
            else {
                window.close();
            }
        }
        else if (state == GameState::PAUSED) {
            if (option == 0) {
                state = GameState::PLAYING;
            }
            else {
                selectedOption = 0;
                state = GameState::MENU;
                window.setTitle("2D Platformer C++");
            }
        }
        else if (state == GameState::VICTORY || state == GameState::GAME_OVER) {
            if (option == 0) {
                startNewRun();
            }
            else {
                selectedOption = 0;
                state = GameState::MENU;
                window.setTitle("2D Platformer C++");
            }
        }
        };

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed) {
                if (state == GameState::ABOUT) {
                    if (event.key.code == sf::Keyboard::Escape ||
                        event.key.code == sf::Keyboard::Enter ||
                        event.key.code == sf::Keyboard::Space) {
                        selectedOption = 1;
                        state = GameState::MENU;
                    }
                }
                else if (state == GameState::MENU || state == GameState::VICTORY || state == GameState::GAME_OVER) {
                    int cnt = optionCountForState();
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                        selectedOption = (selectedOption - 1 + cnt) % cnt;
                    }
                    else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        selectedOption = (selectedOption + 1) % cnt;
                    }
                    else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                        activateOption(selectedOption);
                    }
                    else if (event.key.code == sf::Keyboard::Escape) {
                        if (state == GameState::MENU) {
                            window.close();
                        }
                        else {
                            selectedOption = 0;
                            state = GameState::MENU;
                        }
                    }
                }
                else if (state == GameState::PLAYING) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        selectedOption = 0;
                        state = GameState::PAUSED;
                    }
                    else if (event.key.code == sf::Keyboard::W ||
                        event.key.code == sf::Keyboard::Space ||
                        event.key.code == sf::Keyboard::Up) {
                        tryJump();
                    }
                }
                else if (state == GameState::PAUSED) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        state = GameState::PLAYING;
                    }
                    else if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W ||
                        event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        selectedOption = (selectedOption + 1) % 2;
                    }
                    else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                        activateOption(selectedOption);
                    }
                }
            }

            if (state == GameState::ABOUT) {
                if (event.type == sf::Event::MouseButtonPressed &&
                    event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePos = window.mapPixelToCoords(
                        sf::Vector2i(event.mouseButton.x, event.mouseButton.y), uiView
                    );
                    if (backBtn.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 1;
                        state = GameState::MENU;
                    }
                }
            }
            else if (state == GameState::MENU || state == GameState::PAUSED ||
                state == GameState::VICTORY || state == GameState::GAME_OVER) {
                if (event.type == sf::Event::MouseMoved) {
                    sf::Vector2f mousePos = window.mapPixelToCoords(
                        sf::Vector2i(event.mouseMove.x, event.mouseMove.y), uiView
                    );
                    if (btn1.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 0;
                    }
                    else if (btn2.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 1;
                    }
                    else if (state == GameState::MENU && btn3.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 2;
                    }
                }
                else if (event.type == sf::Event::MouseButtonPressed &&
                    event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mousePos = window.mapPixelToCoords(
                        sf::Vector2i(event.mouseButton.x, event.mouseButton.y), uiView
                    );
                    if (btn1.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 0;
                        activateOption(0);
                    }
                    else if (btn2.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 1;
                        activateOption(1);
                    }
                    else if (state == GameState::MENU && btn3.getGlobalBounds().contains(mousePos)) {
                        selectedOption = 2;
                        activateOption(2);
                    }
                }
            }
        }

        if (state == GameState::PLAYING) {
            velocity.x = 0.0f;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) {
                velocity.x = -MOVE_SPEED;
                facingLeft = true;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) {
                velocity.x = MOVE_SPEED;
                facingLeft = false;
            }
            applyPlayerFacing();

            velocity.y += GRAVITY * dt;

            // Player collisions on X axis
            player.move(velocity.x * dt, 0.0f);
            for (const auto& wall : platforms) {
                sf::FloatRect wb = wall.getGlobalBounds();
                if (rectsIntersect(player.getPosition().x, player.getPosition().y, PLAYER_W, PLAYER_H,
                    wb.left, wb.top, wb.width, wb.height)) {
                    if (velocity.x > 0.0f)
                        player.setPosition(wb.left - PLAYER_W, player.getPosition().y);
                    else if (velocity.x < 0.0f)
                        player.setPosition(wb.left + wb.width, player.getPosition().y);
                }
            }

            // Player collisions on Y axis
            player.move(0.0f, velocity.y * dt);
            isGrounded = false;
            for (const auto& wall : platforms) {
                sf::FloatRect wb = wall.getGlobalBounds();
                if (rectsIntersect(player.getPosition().x, player.getPosition().y, PLAYER_W, PLAYER_H,
                    wb.left, wb.top, wb.width, wb.height)) {
                    if (velocity.y > 0.0f) {
                        player.setPosition(player.getPosition().x, wb.top - PLAYER_H);
                        velocity.y = 0.0f;
                        isGrounded = true;
                        jumpsUsed = 0;
                    }
                    else if (velocity.y < 0.0f) {
                        player.setPosition(player.getPosition().x, wb.top + wb.height);
                        velocity.y = 0.0f;
                    }
                }
            }

            // Update patrolling enemies
            for (auto& enemy : enemies) {
                if (!enemy.alive) continue;

                float nextX = enemy.x + enemy.vx * dt;
                bool hitWall = false;
                for (const auto& wall : platforms) {
                    sf::FloatRect wb = wall.getGlobalBounds();
                    if (rectsIntersect(nextX, enemy.y, enemy.w, enemy.h,
                        wb.left, wb.top, wb.width, wb.height)) {
                        hitWall = true;
                        break;
                    }
                }

                float probeX = (enemy.vx > 0.0f) ? (nextX + enemy.w + 2.0f) : (nextX - 2.0f);
                float probeY = enemy.y + enemy.h + 4.0f;
                bool hasGroundAhead = false;
                for (const auto& wall : platforms) {
                    sf::FloatRect wb = wall.getGlobalBounds();
                    if (rectsIntersect(probeX, probeY, 2.0f, 4.0f,
                        wb.left, wb.top, wb.width, wb.height)) {
                        hasGroundAhead = true;
                        break;
                    }
                }

                if (hitWall || !hasGroundAhead || nextX < 0.0f) {
                    enemy.vx = -enemy.vx;
                }
                else {
                    enemy.x = nextX;
                }
                enemy.sprite.setPosition(enemy.x, enemy.y);

                float px = player.getPosition().x;
                float py = player.getPosition().y;
                if (rectsIntersect(px, py, PLAYER_W, PLAYER_H, enemy.x, enemy.y, enemy.w, enemy.h)) {
                    float playerBottom = py + PLAYER_H;
                    if (velocity.y > 0.0f && playerBottom - velocity.y * dt <= enemy.y + enemy.h * 0.45f) {
                        enemy.alive = false;
                        velocity.y = STOMP_BOUNCE;
                        isGrounded = false;
                        jumpsUsed = 1;
                        score += 2;
                        updateWindowTitle();
                    }
                    else {
                        damagePlayer();
                        break;
                    }
                }
            }

            // Coin collection
            if (state == GameState::PLAYING) {
                float px = player.getPosition().x;
                float py = player.getPosition().y;
                for (auto& coin : coins) {
                    if (!coin.collected &&
                        rectsIntersect(px, py, PLAYER_W, PLAYER_H,
                            coin.pos.x, coin.pos.y, coin.radius * 2.0f, coin.radius * 2.0f)) {
                        coin.collected = true;
                        score++;
                        updateWindowTitle();
                    }
                }

                // Level finish check
                if (finishPos.x >= 0.0f &&
                    rectsIntersect(px, py, PLAYER_W, PLAYER_H,
                        finishPos.x, finishPos.y, FINISH_W, FINISH_H)) {
                    if (currentLevel + 1 < LEVELS.size()) {
                        currentLevel++;
                        facingLeft = false;
                        loadLevel(currentLevel, textures, platforms, coins, enemies, finishSprite, finishPos,
                            FINISH_W, FINISH_H, startPos, player, PLAYER_W, PLAYER_H, velocity, isGrounded, jumpsUsed);
                        updateWindowTitle();
                    }
                    else {
                        selectedOption = 0;
                        state = GameState::VICTORY;
                    }
                }

                // Respawn on pit fall
                if (state == GameState::PLAYING &&
                    player.getPosition().y > static_cast<float>(LEVELS[currentLevel].size()) * TILE_SIZE + 200.0f) {
                    damagePlayer();
                }
            }

            // Camera tracking
            float camX = std::max(static_cast<float>(WINDOW_WIDTH) / 2.0f, player.getPosition().x);
            camera.setCenter(camX, static_cast<float>(WINDOW_HEIGHT) / 2.0f);
        }

        // --- RENDER ---
        window.clear(sf::Color(30, 30, 40));

        if (state == GameState::PLAYING || state == GameState::PAUSED ||
            state == GameState::VICTORY || state == GameState::GAME_OVER) {
            window.setView(camera);
            for (const auto& wall : platforms) {
                window.draw(wall);
            }
            for (const auto& coin : coins) {
                if (!coin.collected) window.draw(coin.sprite);
            }
            for (const auto& enemy : enemies) {
                if (enemy.alive) window.draw(enemy.sprite);
            }
            if (finishPos.x >= 0.0f) {
                window.draw(finishSprite);
            }
            window.draw(player);

            if (fontLoaded) {
                window.setView(uiView);
                hudText.setString("Level: " + std::to_string(currentLevel + 1) + "/" + std::to_string(LEVELS.size()) +
                    "   Score: " + std::to_string(score) +
                    "   Lives: " + std::to_string(lives));
                window.draw(hudText);
            }
        }

        if (state == GameState::ABOUT) {
            window.setView(uiView);
            headerBox.setPosition((WINDOW_WIDTH - headerBox.getSize().x) / 2.0f, 45.0f);
            window.draw(headerBox);
            window.draw(aboutBodyText);
            window.draw(backBtn);

            if (fontLoaded) {
                headerText.setString("ABOUT US");
                centerText(headerText, headerBox);
                window.draw(headerText);
                window.draw(aboutBodyText);
                window.draw(backBtnText);
            }
        }
        else if (state == GameState::MENU || state == GameState::PAUSED ||
            state == GameState::VICTORY || state == GameState::GAME_OVER) {
            window.setView(uiView);
            if (state != GameState::MENU) {
                window.draw(overlayDim);
            }

            bool hasThirdBtn = (state == GameState::MENU);
            headerBox.setPosition((WINDOW_WIDTH - headerBox.getSize().x) / 2.0f, hasThirdBtn ? 115.0f : 140.0f);
            btn1.setPosition((WINDOW_WIDTH - btn1.getSize().x) / 2.0f, hasThirdBtn ? 215.0f : 250.0f);
            btn2.setPosition((WINDOW_WIDTH - btn2.getSize().x) / 2.0f, hasThirdBtn ? 285.0f : 325.0f);
            btn3.setPosition((WINDOW_WIDTH - btn3.getSize().x) / 2.0f, 355.0f);

            btn1.setFillColor(selectedOption == 0 ? sf::Color(70, 180, 90) : sf::Color(55, 60, 75));
            btn1.setOutlineThickness(selectedOption == 0 ? 3.0f : 1.0f);
            btn1.setOutlineColor(selectedOption == 0 ? sf::Color::White : sf::Color(110, 115, 130));

            btn2.setFillColor(selectedOption == 1 ? sf::Color(75, 130, 210) : sf::Color(55, 60, 75));
            btn2.setOutlineThickness(selectedOption == 1 ? 3.0f : 1.0f);
            btn2.setOutlineColor(selectedOption == 1 ? sf::Color::White : sf::Color(110, 115, 130));

            btn3.setFillColor(selectedOption == 2 ? sf::Color(200, 75, 75) : sf::Color(55, 60, 75));
            btn3.setOutlineThickness(selectedOption == 2 ? 3.0f : 1.0f);
            btn3.setOutlineColor(selectedOption == 2 ? sf::Color::White : sf::Color(110, 115, 130));

            window.draw(headerBox);
            window.draw(btn1);
            window.draw(btn2);
            if (hasThirdBtn) {
                window.draw(btn3);
            }

            if (fontLoaded) {
                std::string hStr = "2D PLATFORMER";
                std::string b1Str = "Play";
                std::string b2Str = "About Us";
                std::string b3Str = "Exit";

                if (state == GameState::PAUSED) {
                    hStr = "PAUSED";
                    b1Str = "Resume";
                    b2Str = "Main Menu";
                }
                else if (state == GameState::VICTORY) {
                    hStr = "YOU WIN! (" + std::to_string(score) + ")";
                    b1Str = "Play Again";
                    b2Str = "Main Menu";
                }
                else if (state == GameState::GAME_OVER) {
                    hStr = "GAME OVER";
                    b1Str = "Play Again";
                    b2Str = "Main Menu";
                }

                headerText.setString(hStr);
                btn1Text.setString(b1Str);
                btn2Text.setString(b2Str);

                centerText(headerText, headerBox);
                centerText(btn1Text, btn1);
                centerText(btn2Text, btn2);

                window.draw(headerText);
                window.draw(btn1Text);
                window.draw(btn2Text);

                if (hasThirdBtn) {
                    btn3Text.setString(b3Str);
                    centerText(btn3Text, btn3);
                    window.draw(btn3Text);
                }
            }
        }

        window.display();
    }

    return 0;
}