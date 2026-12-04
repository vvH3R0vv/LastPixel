#include "player.h"
#include "keybinds.h"
#include <cmath>

Player::Player() {
    shape.setSize({ 10.f, 10.f });
    shape.setFillColor(sf::Color(255, 80, 200)); // hot-pink
    shape.setPosition({ 300.f, 200.f });
}

void Player::update(float dt, sf::FloatRect box, float speedMul) {
    // Build input direction, normalized so diagonals aren't faster
    sf::Vector2f dir{};
    if (keys::down(Act::MOVE_UP)) dir.y -= 1.f;
    if (keys::down(Act::MOVE_DOWN)) dir.y += 1.f;
    if (keys::down(Act::MOVE_LEFT)) dir.x -= 1.f;
    if (keys::down(Act::MOVE_RIGHT)) dir.x += 1.f;

    bool moving = (dir.x != 0.f || dir.y != 0.f);
    if (moving) {
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        dir /= len;
    }

    float cappedSpeed = speed * speedMul;
    sf::Vector2f target = dir * cappedSpeed;
    sf::Vector2f diff = target - velocity;
    float diffLen = std::sqrt(diff.x * diff.x + diff.y * diff.y);

    float rate = moving ? acceleration : deceleration;
    float maxDelta = rate * dt;

    if (diffLen <= maxDelta || diffLen < 0.0001f) {
        velocity = target;
    }
    else {
        velocity += (diff / diffLen) * maxDelta;
    }

    // If a lower speed cap kicked in while already moving faster (e.g. just
    // entered a slow zone), clamp current velocity down to the new cap too,
    // so the max-speed reduction takes effect immediately rather than only
    // easing the target down.
    float velLen = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y);
    if (velLen > cappedSpeed && cappedSpeed > 0.f) {
        velocity = (velocity / velLen) * cappedSpeed;
    }

    shape.move(velocity * dt);

    auto pos = shape.getPosition();
    const sf::Vector2f sz = shape.getSize();   // the real size: smaller after Shrink
    bool wall = false;
    if (wrap) {
        const float minX = box.position.x, maxX = box.position.x + box.size.x - sz.x;
        const float minY = box.position.y, maxY = box.position.y + box.size.y - sz.y;
        // Dimensional: crossing a wall just wraps you to the other side - it costs nothing
        if (pos.x < minX) pos.x = maxX;
        else if (pos.x > maxX) pos.x = minX;
        if (pos.y < minY) pos.y = maxY;
        else if (pos.y > maxY) pos.y = minY;
    }
    else if (pos.x < box.position.x) { pos.x = box.position.x;                     wall = true; velocity.x = 0.f; }
    if (!wrap && pos.x > box.position.x + box.size.x - sz.x) { pos.x = box.position.x + box.size.x - sz.x; wall = true; velocity.x = 0.f; }
    if (!wrap && pos.y < box.position.y) { pos.y = box.position.y;                     wall = true; velocity.y = 0.f; }
    if (!wrap && pos.y > box.position.y + box.size.y - sz.y) { pos.y = box.position.y + box.size.y - sz.y; wall = true; velocity.y = 0.f; }
    if (wall) damage(1);
    shape.setPosition(pos);

    if (invTime > 0.f) invTime -= dt;
}

void Player::draw(sf::RenderWindow& win) {
    // Invincibility is shown by Game::draw (tint / aura / afterimages) - the model
    // is never hidden, so the player can always see where they are.
    win.draw(shape);
}

void Player::damage(int d) {
    if (invTime <= 0.f) {
        hp -= d;
        invTime = invDuration;
        tookDamage = true;
    }
}

sf::FloatRect Player::getBounds() { return shape.getGlobalBounds(); }
sf::Vector2f  Player::getCenter() { return shape.getPosition() + shape.getSize() * 0.5f; }   // the true centre, also when shrunk