#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include <string>
#include <iostream>
#include <optional>
#include <algorithm>
#include <cmath>

const float GRAVITY = 0.85f;
const float JUMP_FORCE = -26.0f;
const float ACCEL = 1.4f;
const float FRICTION = 0.82f;
const float MAX_SPEED = 12.0f;
const float TELEPORT_COOLDOWN = 0.5f;

const sf::Color COLOR_PLATFORM(48, 140, 140);
const sf::Color COLOR_BG(15, 20, 30);
const sf::Color COLOR_PORTAL(180, 50, 255);

class GameObject {
protected:
    sf::Vector2f position;
    sf::Vector2f size;
public:
    GameObject(float x, float y, float w, float h) : position(x, y), size(w, h) {}
    virtual ~GameObject() = default;

    virtual void draw(sf::RenderWindow& window) = 0;

    sf::FloatRect getBounds() const { return sf::FloatRect(position, size); }
    sf::Vector2f getPosition() const { return position; }
};

class MovableEntity : public GameObject {
public:
    sf::Vector2f velocity;
    MovableEntity(float x, float y, float w, float h) : GameObject(x, y, w, h), velocity({ 0, 0 }) {}
    virtual void update(float dt) = 0;
};

class Wall : public GameObject {
public:
    Wall(float x, float y, float w, float h) : GameObject(x, y, w, h) {}
    void draw(sf::RenderWindow& window) override {
        sf::RectangleShape s(size); s.setPosition(position);
        s.setFillColor(COLOR_PLATFORM); s.setOutlineThickness(-2);
        s.setOutlineColor(sf::Color(100, 230, 230)); window.draw(s);
    }
};

class Spikes : public GameObject {
public:
    Spikes(float x, float y, float w, float h) : GameObject(x, y + h / 2, w, h / 2) {}
    void draw(sf::RenderWindow& window) override {
        sf::ConvexShape tri; tri.setPointCount(3);
        tri.setPoint(0, { 0, size.y }); tri.setPoint(1, { size.x / 2, 0 }); tri.setPoint(2, { size.x, size.y });
        tri.setPosition(position); tri.setFillColor(sf::Color(220, 40, 40));
        window.draw(tri);
    }
};

class Battery : public GameObject {
    bool collected = false;
public:
    Battery(float x, float y, float w, float h) : GameObject(x + w / 4, y + h / 4, w / 2, h / 2) {}
    void collect() { collected = true; }
    bool isCollected() const { return collected; }
    void draw(sf::RenderWindow& window) override {
        if (!collected) {
            sf::CircleShape s(size.x / 2); s.setPosition(position);
            s.setFillColor(sf::Color::Yellow); window.draw(s);
        }
    }
};

class Portal : public GameObject {
public:
    Portal(float x, float y, float s) : GameObject(x, y, s, s) {}
    void draw(sf::RenderWindow& window) override {
        sf::CircleShape s(size.x / 2); s.setPosition(position);
        s.setFillColor(sf::Color::Transparent); s.setOutlineThickness(4);
        s.setOutlineColor(COLOR_PORTAL); window.draw(s);
    }
};

class ExitDoor : public GameObject {
    bool active = false;
public:
    ExitDoor(float x, float y, float w, float h) : GameObject(x, y, w, h) {}
    void activate() { active = true; }
    bool isActive() const { return active; }
    void draw(sf::RenderWindow& window) override {
        sf::RectangleShape s(size); s.setPosition(position);
        s.setFillColor(active ? sf::Color::Green : sf::Color(30, 50, 30));
        window.draw(s);
    }
};

class RobotDog : public MovableEntity {
public:
    RobotDog(float x, float y, float w, float h) : MovableEntity(x, y, w, h) { velocity.x = 3.5f; }
    void update(float dt) override { velocity.y += GRAVITY; position += velocity; }
    void reverse() { velocity.x = -velocity.x; }
    void setY(float y) { position.y = y; }
    void draw(sf::RenderWindow& window) override {
        sf::RectangleShape s(size); s.setPosition(position);
        s.setFillColor(sf::Color(140, 140, 150)); window.draw(s);
    }
};

class Player : public MovableEntity {
public:
    bool onGround = false;
    sf::Vector2f startPos;
    int score = 0;
    float teleportTimer = 0;

    Player(float x, float y, float w, float h) : MovableEntity(x, y, w, h), startPos(x, y) {}
    void respawn() { position = startPos; velocity = { 0, 0 }; }
    void update(float dt) override {
        if (teleportTimer > 0) teleportTimer -= dt;
        velocity.y += GRAVITY; velocity.x *= FRICTION; position += velocity;
    }
    void draw(sf::RenderWindow& window) override {
        sf::RectangleShape s(size); s.setPosition(position);
        s.setFillColor(sf::Color::White); window.draw(s);
    }
    void setPosition(sf::Vector2f pos) { position = pos; }
};

class Game {
private:
    sf::RenderWindow window;
    std::unique_ptr<Player> player;
    std::unique_ptr<ExitDoor> exit;

    std::vector<std::unique_ptr<Wall>> walls;
    std::vector<std::unique_ptr<Battery>> batteries;
    std::vector<std::unique_ptr<RobotDog>> enemies;
    std::vector<std::unique_ptr<Portal>> portals;
    std::vector<std::unique_ptr<Spikes>> traps;

    sf::Clock gameClock;
    float tileW, tileH;
    int totalBatteries = 0;

    const std::vector<std::string> mapData = {
        "################################",
        "#P                             #",
        "#                              #",
        "##########     1B       B  3   #",
        "#             #####    #####   #",
        "#                              #",
        "#      B          D S     1    #",
        "#    #####     ########  ###   #",
        "#                              #",
        "#3      S  D          B        #",
        "##    #######      #####       #",
        "##          2                  #",
        "##      B  ###    D     #      #",
        "####  #######  ######   #   ####",
        "#                     #####    #",
        "#    B  S    2    B    S  B   E#",
        "################################"
    };

public:
    Game() : window(sf::VideoMode::getDesktopMode(), "Electro Man PR5", sf::State::Fullscreen) {
        window.setFramerateLimit(60);
        tileW = (float)window.getSize().x / mapData[0].size();
        tileH = (float)window.getSize().y / (mapData.size() + 1);

        for (int i = 0; i < (int)mapData.size(); ++i) {
            for (int j = 0; j < (int)mapData[i].size(); ++j) {
                float x = j * tileW, y = i * tileH;
                char c = mapData[i][j];
                if (c == '#') walls.push_back(std::make_unique<Wall>(x, y, tileW, tileH));
                else if (c == 'P') player = std::make_unique<Player>(x, y, tileW * 0.6f, tileH * 0.85f);
                else if (c == 'B') { batteries.push_back(std::make_unique<Battery>(x, y, tileW, tileH)); totalBatteries++; }
                else if (c == 'D') enemies.push_back(std::make_unique<RobotDog>(x, y, tileW * 0.8f, tileH * 0.6f));
                else if (c == 'S') traps.push_back(std::make_unique<Spikes>(x, y, tileW, tileH));
                else if (c == '1' || c == '2') portals.push_back(std::make_unique<Portal>(x, y, tileW));
                else if (c == 'E') exit = std::make_unique<ExitDoor>(x, y, tileW, tileH);
            }
        }
    }

    void updateWorld() {
        float dt = gameClock.restart().asSeconds();

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>() || (event->is<sf::Event::KeyPressed>() && event->getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Escape))
                window.close();
        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  player->velocity.x -= ACCEL;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) player->velocity.x += ACCEL;
        if ((sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) && player->onGround) {
            player->velocity.y = JUMP_FORCE; player->onGround = false;
        }

        player->update(dt);
        if (std::abs(player->velocity.x) > MAX_SPEED) player->velocity.x = (player->velocity.x > 0 ? MAX_SPEED : -MAX_SPEED);

        for (const auto& e : enemies) {
            e->update(dt);
            for (const auto& w : walls) {
                if (auto isect = e->getBounds().findIntersection(w->getBounds())) {
                    if (isect->size.x < isect->size.y) e->reverse();
                    else if (e->velocity.y > 0) { e->setY(w->getBounds().position.y - e->getBounds().size.y); e->velocity.y = 0; }
                }
            }
            if (player->getBounds().findIntersection(e->getBounds())) player->respawn();
        }

        for (const auto& s : traps) if (player->getBounds().findIntersection(s->getBounds())) player->respawn();

        if (player->teleportTimer <= 0) {
            for (size_t i = 0; i < portals.size(); ++i) {
                if (player->getBounds().findIntersection(portals[i]->getBounds())) {
                    size_t target = (i % 2 == 0) ? i + 1 : i - 1;
                    player->setPosition(portals[target]->getPosition());
                    player->teleportTimer = TELEPORT_COOLDOWN; break;
                }
            }
        }

        player->onGround = false;
        for (const auto& w : walls) {
            if (auto isect = player->getBounds().findIntersection(w->getBounds())) {
                if (isect->size.x < isect->size.y) {
                    if (player->getBounds().position.x < w->getBounds().position.x) player->setPosition({ w->getBounds().position.x - player->getBounds().size.x, player->getBounds().position.y });
                    else player->setPosition({ w->getBounds().position.x + w->getBounds().size.x, player->getBounds().position.y });
                    player->velocity.x = 0;
                }
                else {
                    if (player->getBounds().position.y < w->getBounds().position.y) { player->setPosition({ player->getBounds().position.x, w->getBounds().position.y - player->getBounds().size.y }); player->onGround = true; }
                    else player->setPosition({ player->getBounds().position.x, w->getBounds().position.y + w->getBounds().size.y });
                    player->velocity.y = 0;
                }
            }
        }

        for (auto& b : batteries) if (!b->isCollected() && player->getBounds().findIntersection(b->getBounds())) { b->collect(); player->score++; }

        if (player->score >= totalBatteries) exit->activate();
        if (exit->isActive() && player->getBounds().findIntersection(exit->getBounds())) window.close();
    }

    void drawHUD() {
        float hudY = window.getSize().y - 40.0f;
        sf::RectangleShape bar({ 200, 20 }); bar.setPosition({ 50, hudY });
        bar.setFillColor(sf::Color(50, 50, 50)); window.draw(bar);
        float prog = (totalBatteries > 0) ? (float)player->score / totalBatteries : 0;
        sf::RectangleShape val({ 190 * prog, 14 }); val.setPosition({ 55, hudY + 3 });
        val.setFillColor(sf::Color::Red); window.draw(val);
    }

    void run() {
        while (window.isOpen()) {
            updateWorld(); 
            window.clear(COLOR_BG);
            for (const auto& w : walls) w->draw(window);
            for (const auto& t : traps) t->draw(window);
            for (const auto& b : batteries) b->draw(window);
            for (const auto& p : portals) p->draw(window);
            for (const auto& e : enemies) e->draw(window);
            exit->draw(window);
            player->draw(window);
            drawHUD();
            window.display();
        }
    }
};

int main() {
    Game game;
    game.run();
    return 0;
}