/*#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>

float g = 20.f;
float e = 0.5f;

float base_speed_x = 2000.f;
float base_speed_y = 0.0f;

float normal_base_speed_x = 120.f;
float normal_base_speed_y = 0.0f;

float b_start_x = 100.f;
float b_start_y = 150.f;
float b_wide = 10.f;

float w_x = 450.f;

float normal_dt = 1.f / 60.f;
float fast_dt = 1.f / 240.f;

struct Obj {
  sf::RectangleShape shape;
  float speed_x;
  float speed_y;
  float base_speed_y;
};

void ResolveStaticCollision(Obj& obj, const sf::RectangleShape& wall) {
  auto b1 = obj.shape.getGlobalBounds();
  auto b2 = wall.getGlobalBounds();

  if (const auto intersection = b1.findIntersection(b2)) {
    // ¬ыбираем ось с наименьшим перекрытием Ч это и есть направление удара
    if (intersection->size.x < intersection->size.y) {
      // √оризонтальное столкновение (удар слева или справа)
      if (b1.position.x < b2.position.x) {
        obj.shape.move({-intersection->size.x, 0.f});
      } else {
        obj.shape.move({intersection->size.x, 0.f});
      }
      obj.speed_x = -obj.speed_x * e;
    } else {
      // ¬ертикальное столкновение (удар сверху или снизу)
      if (b1.position.y < b2.position.y) {
        obj.shape.move({0.f, -intersection->size.y});
      } else {
        obj.shape.move({0.f, intersection->size.y});
      }
      obj.speed_y = -obj.speed_y * e;
      obj.base_speed_y = obj.speed_y;
    }
  }
}

void UpdateObj(Obj& obj, float dt,
               const std::vector<sf::RectangleShape>& walls) {
  obj.speed_y += g * dt;
  obj.shape.move({obj.speed_x * dt, obj.speed_y * dt});
  for (const auto& wall : walls) {
    ResolveStaticCollision(obj, wall);
  }
}

int main() {
  // Visual setup
  sf::RenderWindow window(sf::VideoMode({800, 600}), "Task2");

  // 240 Hz object
  Obj bullet;
  bullet.shape.setSize({b_wide, 10.f});
  bullet.shape.setFillColor(sf::Color::Cyan);
  bullet.shape.setPosition({b_start_x, b_start_y});
  bullet.speed_x = base_speed_x;
  bullet.speed_y = base_speed_y;
  bullet.base_speed_y = base_speed_y;

  // 60 Hz red object
  Obj red_bullet;
  red_bullet.shape.setSize({b_wide, 10.f});
  red_bullet.shape.setFillColor(sf::Color::Red);
  red_bullet.shape.setPosition({b_start_x, b_start_y + 25.f});
  red_bullet.speed_x = base_speed_x;
  red_bullet.speed_y = base_speed_y;
  red_bullet.base_speed_y = base_speed_y;

  // 60 Hz green objects
  std::vector<Obj> normal_objs;
  for (int i = 0; i < 9; ++i) {
    Obj obj;
    obj.shape.setSize({20.f, 20.f});
    obj.shape.setFillColor(sf::Color::Green);
    obj.shape.setPosition({60.f + i * 32.f, 220.f + (i % 3) * 65.f});
    obj.speed_x = (i % 2 == 0 ? 1.f : -1.f) * (normal_base_speed_x + i * 15.f);
    obj.speed_y = -40.f + (i % 4) * 25.f;
    obj.base_speed_y = obj.speed_y;
    normal_objs.push_back(obj);
  }

  // Static objects
  std::vector<sf::RectangleShape> walls;

  sf::RectangleShape right_wall({120.f, 600.f});
  right_wall.setFillColor(sf::Color::White);
  right_wall.setPosition({w_x, 0.0f});
  walls.push_back(right_wall);

  sf::RectangleShape left_wall({30.f, 600.f});
  left_wall.setFillColor(sf::Color::White);
  left_wall.setPosition({0.0f, 0.0f});
  walls.push_back(left_wall);

  sf::RectangleShape floor_wall({800.f, 30.f});
  floor_wall.setFillColor(sf::Color::White);
  floor_wall.setPosition({0.0f, 570.0f});
  walls.push_back(floor_wall);

  sf::Clock base_clock;
  sf::Clock fast_clock;

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window.close();
      }
    }

    if (fast_clock.getElapsedTime().asSeconds() >= fast_dt) {
      fast_clock.restart();
      UpdateObj(bullet, fast_dt, walls);
    }

    if (base_clock.getElapsedTime().asSeconds() >= normal_dt) {
      base_clock.restart();
      UpdateObj(red_bullet, normal_dt, walls);
      for (auto& obj : normal_objs) {
        UpdateObj(obj, normal_dt, walls);
      }

      window.clear(sf::Color::Black);
      window.draw(bullet.shape);
      window.draw(red_bullet.shape);
      for (const auto& obj : normal_objs) {
        window.draw(obj.shape);
      }
      for (const auto& wall : walls) {
        window.draw(wall);
      }
      window.display();
    }
  }

  return 0;
}*/
