#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

namespace arcade {

constexpr float fieldWidth = 800.0f;
constexpr float fieldHeight = 640.0f;
constexpr float hudHeight = 40.0f;
constexpr float defenseLine = 576.0f;
constexpr int initialLives = 3;
constexpr int defaultRows = 3;
constexpr int defaultColumns = 8;
constexpr int pointsPerEnemy = 10;

struct Rect {
    float x{}, y{}, w{}, h{};
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    float centerX() const { return x + w / 2.0f; }
    bool intersects(const Rect& other) const;
};

struct Enemy {
    Rect rect;
};

struct Bullet {
    Rect rect;
    float speedY;
    bool fromPlayer;
};

class Player {
public:
    void update(float dt, int direction);
    bool tryShoot();
    void hit();
    const Rect& rect() const { return rect_; }
    int lives() const { return lives_; }

private:
    Rect rect_{fieldWidth / 2.0f - 19.0f, 600.0f, 38.0f, 24.0f};
    int lives_ = initialLives;
    float cooldown_ = 0.0f;
};

enum class Status { Running, LostLives, DefenseBreached };

class Game {
public:
    explicit Game(int rows = defaultRows, int columns = defaultColumns);
    void update(float dt, int direction, bool fire);
    void restart();

    const Player& player() const { return player_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<Bullet>& bullets() const { return bullets_; }
    std::uint64_t score() const { return score_; }
    std::uint64_t wave() const { return wave_; }
    Status status() const { return status_; }
    bool isOver() const { return status_ != Status::Running; }

private:
    void spawnWave();
    void moveEnemies(float dt);
    void moveBullets(float dt);
    void enemyShoot();

    Player player_;
    std::vector<Enemy> enemies_;
    std::vector<Bullet> bullets_;
    std::size_t nextShooter_ = 0;
    int rows_;
    int columns_;
    int enemyDirection_ = 1;
    float enemyTimer_ = 0.0f;
    std::uint64_t score_ = 0;
    std::uint64_t wave_ = 1;
    Status status_ = Status::Running;
};

}
