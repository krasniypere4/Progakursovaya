#include "game.hpp"
#include <gtest/gtest.h>

using namespace arcade;

TEST(Rect, Collision) {
    Rect a{0, 0, 10, 10};
    EXPECT_TRUE(a.intersects({5, 5, 10, 10}));
    EXPECT_FALSE(a.intersects({10, 0, 5, 5}));
    EXPECT_FALSE(a.intersects({20, 20, 5, 5}));
}

TEST(Player, Movement) {
    Player player;
    float startX = player.rect().x;
    player.update(0.1f, 1);
    EXPECT_GT(player.rect().x, startX);
    player.update(5.0f, -1);
    EXPECT_NEAR(player.rect().x, 0.0f, 0.01f);
    player.update(5.0f, 1);
    EXPECT_NEAR(player.rect().right(), fieldWidth, 0.01f);
}

TEST(Player, FireAndLives) {
    Player player;
    EXPECT_TRUE(player.tryShoot());
    EXPECT_FALSE(player.tryShoot());
    player.update(0.25f, 0);
    EXPECT_TRUE(player.tryShoot());
    for (int i = 0; i < 4; ++i) {
        player.hit();
    }
    EXPECT_EQ(player.lives(), 0);
    player.update(0.25f, 0);
    EXPECT_FALSE(player.tryShoot());
}

TEST(Game, EnemyMovement) {
    Game game;
    ASSERT_EQ(game.enemies().size(), 24u);
    Rect first = game.enemies().front().rect;
    game.update(0.1f, 0, false);
    EXPECT_GT(game.enemies().front().rect.x, first.x);
    game.update(4.0f, 0, false);
    ASSERT_EQ(game.enemies().size(), 24u);
    EXPECT_GT(game.enemies().front().rect.y, first.y);
    for (const Enemy& enemy : game.enemies()) {
        EXPECT_GE(enemy.rect.x, 0.0f);
        EXPECT_LE(enemy.rect.right(), fieldWidth);
    }
}

TEST(Game, ProjectileMovementAndRemoval) {
    Game game(1, 1);
    game.update(0.01f, -1, true);
    ASSERT_EQ(game.bullets().size(), 1u);
    EXPECT_TRUE(game.bullets().front().fromPlayer);
    float y = game.bullets().front().rect.y;
    game.update(0.1f, -1, false);
    ASSERT_FALSE(game.bullets().empty());
    EXPECT_LT(game.bullets().front().rect.y, y);
    game.update(1.0f, -1, false);
    for (const Bullet& bullet : game.bullets()) {
        EXPECT_FALSE(bullet.fromPlayer);
    }
}

TEST(Game, EndlessWavesAndScore) {
    Game game(1, 1);
    game.update(0.20f, 1, false);
    game.update(0.98f, 0, true);
    EXPECT_EQ(game.wave(), 2u);
    EXPECT_EQ(game.score(), 10u);
    EXPECT_EQ(game.enemies().size(), 1u);
    EXPECT_EQ(game.player().lives(), 3);
    EXPECT_FALSE(game.isOver());
    game.update(1.2f, 0, true);
    EXPECT_GE(game.wave(), 3u);
    EXPECT_EQ(game.score(), (game.wave() - 1) * 10);
}

TEST(Game, EnemyProjectileDamage) {
    Game game(1, 1);
    game.update(0.22f, 1, false);
    game.update(3.3f, 0, false);
    EXPECT_EQ(game.player().lives(), 2);
    EXPECT_EQ(game.score(), 0u);
}

TEST(Game, EnemiesShootInOrder) {
    Game game(1, 3);
    for (std::size_t i = 0; i < 4; ++i) {
        game.update(1.06f, 0, false);
        ASSERT_FALSE(game.bullets().empty());
        const Bullet& shot = game.bullets().back();
        EXPECT_FALSE(shot.fromPlayer);
        EXPECT_NEAR(shot.rect.centerX(), game.enemies()[i % 3].rect.centerX(), 4.0f);
    }
}

TEST(Game, GameOverAndRestart) {
    Game game;
    game.update(1.3f, -1, false);
    for (int i = 0; i < 2000 && !game.isOver(); ++i) {
        game.update(0.1f, 0, false);
    }
    EXPECT_EQ(game.status(), Status::DefenseBreached);
    float x = game.player().rect().x;
    game.update(1.0f, 1, true);
    EXPECT_NEAR(game.player().rect().x, x, 0.01f);
    game.restart();
    EXPECT_FALSE(game.isOver());
    EXPECT_EQ(game.score(), 0u);
    EXPECT_EQ(game.wave(), 1u);
    EXPECT_EQ(game.player().lives(), 3);
    EXPECT_EQ(game.enemies().size(), 24u);
    EXPECT_TRUE(game.bullets().empty());
}
