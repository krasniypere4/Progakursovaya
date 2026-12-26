#include "game.hpp"
#include <algorithm>
#include <cmath>

namespace arcade {
namespace {
constexpr float playerSpeed = 320.0f;
constexpr float playerShotDelay = 0.24f;
constexpr float playerBulletSpeed = 540.0f;
constexpr float enemySpeed = 66.0f;
constexpr float enemyDescent = 20.0f;
constexpr float enemyBulletSpeed = 210.0f;
constexpr float enemyShotDelay = 1.05f;
constexpr float sideMargin = 24.0f;
constexpr float horizontalSpacing = 62.0f;
constexpr float verticalSpacing = 46.0f;
constexpr float enemyWidth = 34.0f;
constexpr float enemyHeight = 24.0f;
}

//Отслеживание пересечений
bool Rect::intersects(const Rect& other) const {
    return x < other.right() && right() > other.x &&
           y < other.bottom() && bottom() > other.y;
}

//Отслеживание положения игрока
void Player::update(float dt, int direction) {
    direction = std::clamp(direction, -1, 1);
    rect_.x = std::clamp(rect_.x + direction * playerSpeed * dt,
                         0.0f, fieldWidth - rect_.w);
    cooldown_ = std::max(0.0f, cooldown_ - dt);
}

//Отслеживание возможности выстрела
bool Player::tryShoot() {
    if (cooldown_ > 0.0f || lives_ == 0) {
        return false;
    }
    cooldown_ = playerShotDelay;
    return true;
}

//Попадание в игрока
void Player::hit() {
    if (lives_ > 0) {
        --lives_;
    }
}

Game::Game(int rows, int columns)
    : rows_(std::clamp(rows, 1, defaultRows)),
      columns_(std::clamp(columns, 1, defaultColumns)) {
    spawnWave();
}

//Функция генерации волны врагов
void Game::spawnWave() {
    enemies_.clear();
    bullets_.clear();
    enemyDirection_ = 1;
    enemyTimer_ = 0.0f;
    nextShooter_ = 0;

    float groupWidth = (columns_ - 1) * horizontalSpacing + enemyWidth;
    float startX = (fieldWidth - groupWidth) / 2.0f;
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < columns_; ++col) {
            enemies_.push_back({{startX + col * horizontalSpacing,
                                112.0f + row * verticalSpacing, enemyWidth, enemyHeight}});
        }
    }
}

//Функция перезапуска
void Game::restart() {
    player_ = Player{};
    score_ = 0;
    wave_ = 1;
    status_ = Status::Running;
    spawnWave();
}

//Функция движения врагов
void Game::moveEnemies(float dt) {
    if (enemies_.empty()) {
        return;
    }

    float left = enemies_.front().rect.x;
    float right = enemies_.front().rect.right();
    for (const Enemy& enemy : enemies_) {
        left = std::min(left, enemy.rect.x);
        right = std::max(right, enemy.rect.right());
    }

    float dx = enemyDirection_ * enemySpeed * dt;
    float dy = 0.0f;
    if (enemyDirection_ > 0 && right + dx >= fieldWidth - sideMargin) {
        dx = fieldWidth - sideMargin - right;
        dy = enemyDescent;
        enemyDirection_ = -1;
    } else if (enemyDirection_ < 0 && left + dx <= sideMargin) {
        dx = sideMargin - left;
        dy = enemyDescent;
        enemyDirection_ = 1;
    }

    for (Enemy& enemy : enemies_) {
        enemy.rect.x += dx;
        enemy.rect.y += dy;
    }
}

//Функция создания вражеских снарядов
void Game::enemyShoot() {
    if (enemies_.empty()) {
        return;
    }
    if (nextShooter_ >= enemies_.size()) {
        nextShooter_ = 0;
    }
    const Rect& r = enemies_[nextShooter_].rect;
    ++nextShooter_;
    bullets_.push_back({{r.centerX() - 3.0f, r.bottom(), 6.0f, 13.0f},
                       enemyBulletSpeed, false});
}

void Game::moveBullets(float dt) {
    for (std::size_t i = 0; i < bullets_.size();) {
        Bullet& bullet = bullets_[i];
        bullet.rect.y += bullet.speedY * dt;
        bool remove = bullet.rect.bottom() <= hudHeight || bullet.rect.y >= fieldHeight;

        if (!remove && bullet.fromPlayer) {
            for (std::size_t j = 0; j < enemies_.size(); ++j) {
                if (bullet.rect.intersects(enemies_[j].rect)) {
                    if (j < nextShooter_) {
                        --nextShooter_;
                    }
                    enemies_.erase(enemies_.begin() + j);
                    score_ += pointsPerEnemy;
                    remove = true;
                    break;
                }
            }
        } else if (!remove && bullet.rect.intersects(player_.rect())) {
            player_.hit();
            remove = true;
        }

        if (remove) {
            bullets_.erase(bullets_.begin() + i);
        } else {
            ++i;
        }
    }
}

//Алгоритм игры
void Game::update(float dt, int direction, bool fire) {
    if (isOver() || !std::isfinite(dt) || dt <= 0.0f) {
        return;
    }

    while (dt > 0.0f && !isOver()) {
        float step = std::min(dt, 1.0f / 120.0f);
        dt -= step;
        player_.update(step, direction);

        if (fire && player_.tryShoot()) {
            const Rect& r = player_.rect();
            bullets_.push_back({{r.centerX() - 3.0f, r.y - 14.0f, 6.0f, 14.0f}, -playerBulletSpeed, true});
        }

        moveEnemies(step);
        enemyTimer_ += step;
        if (enemyTimer_ >= enemyShotDelay) {
            enemyTimer_ -= enemyShotDelay;
            enemyShoot();
        }
        moveBullets(step);

        if (player_.lives() == 0) {
            status_ = Status::LostLives;
        } else {
            for (const Enemy& enemy : enemies_) {
                if (enemy.rect.bottom() >= defenseLine) {
                    status_ = Status::DefenseBreached;
                    break;
                }
            }
        }

        if (!isOver() && enemies_.empty()) {
            ++wave_;
            spawnWave();
        }
    }
}

} 
