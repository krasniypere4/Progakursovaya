#include "game.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>

using namespace arcade;

void drawRect(sf::RenderWindow& window, const Rect& r, sf::Color color) {
    sf::RectangleShape shape(sf::Vector2f(r.w, r.h));
    shape.setPosition(r.x, r.y);
    shape.setFillColor(color);
    window.draw(shape);
}

void drawText(sf::RenderWindow& window, const sf::Font& font,
              const std::string& value, unsigned size, float x, float y) {
    sf::Text text(value, font, size);
    text.setPosition(x, y);
    window.draw(text);
}

void drawGame(sf::RenderWindow& window, const sf::Font& font, const Game& game) {
    window.clear(sf::Color(18, 22, 32));

    std::string hud = "Score: " + std::to_string(game.score()) + "    Lives: " + std::to_string(game.player().lives()) + "    Wave: " + std::to_string(game.wave());
    drawText(window, font, hud, 20, 15, 8);

    if (game.isOver()) {
        drawText(window, font, "Game over", 36, 280, 240);
        std::string reason = game.status() == Status::LostLives ? "No lives remaining" : "Defense line breached";
        drawText(window, font, reason, 20, 280, 295);
        drawText(window, font, "R - restart, Esc - exit", 18, 280, 345);
        window.display();
        return;
    }

    for (const Enemy& enemy : game.enemies()) {
        drawRect(window, enemy.rect, sf::Color(230, 180, 90));
    }

    for (const Bullet& bullet : game.bullets()) {
        sf::Color color = bullet.fromPlayer ? sf::Color::White : sf::Color(240, 100, 100);
        drawRect(window, bullet.rect, color);
    }

    drawRect(window, {0, defenseLine, fieldWidth, 1}, sf::Color(80, 90, 100));
    const Rect& r = game.player().rect();
    sf::ConvexShape ship(3);
    ship.setPoint(0, {r.w / 2, 0});
    ship.setPoint(1, {r.w, r.h});
    ship.setPoint(2, {0, r.h});
    ship.setPosition(r.x, r.y);
    ship.setFillColor(sf::Color(100, 220, 210));
    window.draw(ship);
    window.display();
}

int main(int argc, char** argv) {
    sf::Font font;
    std::filesystem::path folder;
    if (argc > 0) {
        folder = std::filesystem::path(argv[0]).parent_path();
    }
    auto fontPath = folder / "assets" / "DejaVuSans.ttf";
    if (!font.loadFromFile(fontPath.string())) {
        std::cerr << "Font not found: " << fontPath << '\n';
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode(static_cast<unsigned>(fieldWidth),
                                         static_cast<unsigned>(fieldHeight)),
                            "Space Invaders",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    Game game;
    sf::Clock clock;

    while (window.isOpen()) {
        float dt = std::min(clock.restart().asSeconds(), 0.1f);

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    window.close();
                } else if (event.key.code == sf::Keyboard::R) {
                    game.restart();
                    dt = 0.0f;
                }
            }
        }
        if (!window.isOpen()) {
            break;
        }

        if (window.hasFocus()) {
            int direction = 0;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) {
                --direction;
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) {
                ++direction;
            }
            bool fire = sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
            game.update(dt, direction, fire);
        }
        drawGame(window, font, game);
    }
    return 0;
}
