#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

// ==========================================
// ПАРАМЕТРЫ СИМУЛЯЦИИ
// ==========================================
int kSegments = 25;                 // Количество сегментов
constexpr float kSegLength = 14.f;  // Длина одного сегмента (пикс)
constexpr int kIterations = 15;     // Сколько раз за кадр выравниваем длину

constexpr bool kHasWeight = true;  // true = груз на конце, false = без груза
constexpr float kWeightForce =
    1.5f;  // Во сколько раз груз тяжелее обычного узла ЭТО ПОТОМ ПОМЕНЯТЬ НА
           // СИЛУ С КОТОРОЙ ГРУЗ ДАВИТ НА ВЕРЕВКУ

constexpr float kGravity = 0.4f;  // Сила тяжести за кадр
constexpr float kFriction =
    0.99f;                        // Затухание скорости (сопротивление воздуха)
constexpr float kFloorY = 550.f;  // Уровень пола
// ==========================================

struct Point {
  sf::Vector2f pos;
  sf::Vector2f old_pos;
  bool pinned = false;
};

bool segmentsIntersect(sf::Vector2f a, sf::Vector2f b, sf::Vector2f c,
                       sf::Vector2f d) {
  auto cross = [](sf::Vector2f u, sf::Vector2f v) {
    return u.x * v.y - u.y * v.x;
  };
  sf::Vector2f r = b - a;
  sf::Vector2f s = d - c;
  float denom = cross(r, s);
  if (std::abs(denom) < 1e-6f) return false;  // Параллельны

  sf::Vector2f ac = c - a;
  float t = cross(ac, s) / denom;
  float u = cross(ac, r) / denom;
  return t >= 0.f && t <= 1.f && u >= 0.f && u <= 1.f;
}

int main() {
  sf::RenderWindow window(sf::VideoMode({800, 600}), "Simple Rope");
  window.setFramerateLimit(60);

  // Создаём точки верёвки (от 0 до kSegments)
  std::vector<Point> pts(kSegments + 1);
  std::vector<bool> segment_broken(kSegments, false);
  for (int i = 0; i <= kSegments; ++i) {
    pts[i].pos = {400.f + i * kSegLength, 100.f};
    pts[i].old_pos = pts[i].pos;
  }
  pts[0].pinned = true;  // Первая точка закреплена

  // Фигуры для отрисовки
  sf::RectangleShape floor_rect({800.f, 600.f - kFloorY});
  floor_rect.setPosition({0.f, kFloorY});
  floor_rect.setFillColor(sf::Color(50, 50, 50));

  sf::CircleShape anchor_dot(6.f);
  anchor_dot.setOrigin({6.f, 6.f});
  anchor_dot.setFillColor(sf::Color::Red);

  sf::CircleShape weight_dot(14.f);
  weight_dot.setOrigin({14.f, 14.f});
  weight_dot.setFillColor(sf::Color::Cyan);

  bool dragging = false;
  sf::Vector2i right_pressed = {-1, 0}, right_released = {-1, 0};

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) window.close();
      if (const auto* b = event->getIf<sf::Event::MouseButtonPressed>()) {
        if (b->button == sf::Mouse::Button::Left) dragging = true;
      }
      if (const auto* b = event->getIf<sf::Event::MouseButtonReleased>()) {
        if (b->button == sf::Mouse::Button::Left) dragging = false;
      }
      if (const auto* b = event->getIf<sf::Event::KeyPressed>()) {
        if (b->code == sf::Keyboard::Key::Up && kSegments != 25) {
          ++kSegments;
          pts[kSegments].pos = {pts[kSegments - 1].pos.x + kSegLength,
                                pts[kSegments - 1].pos.y};
          pts[kSegments].old_pos = pts[kSegments].pos;
        }
      }
      if (const auto* b = event->getIf<sf::Event::KeyPressed>()) {
        if (b->code == sf::Keyboard::Key::Down && kSegments > 1) {
          pts[kSegments].pinned = false;
          --kSegments;
        }
      }
      if (const auto* b = event->getIf<sf::Event::MouseButtonPressed>()) {
        if (b->button == sf::Mouse::Button::Right) right_pressed = b->position;
      }
      if (const auto* b = event->getIf<sf::Event::MouseButtonReleased>()) {
        if (b->button == sf::Mouse::Button::Right) right_released = b->position;
        sf::Vector2f p1 = window.mapPixelToCoords(right_pressed);
        sf::Vector2f p2 = window.mapPixelToCoords(right_released);

        // Проверяем каждый сегмент верёвки
        for (int i = 0; i < kSegments; ++i) {
          if (segment_broken[i]) continue;
          if (segmentsIntersect(p1, p2, pts[i].pos, pts[i + 1].pos)) {
            segment_broken[i] = true;
            break;  // режем только один сегмент за раз
          }
        }
      }
    }

    // Двигаем точку крепления мышью
    if (dragging) {
      pts[0].pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
      pts[0].old_pos = pts[0].pos;
    }

    // 1. Движение точек по инерции + гравитация (интегрирование Верле)
    for (int i = 0; i <= kSegments; ++i) {
      if (pts[i].pinned) continue;

      sf::Vector2f vel = (pts[i].pos - pts[i].old_pos) * kFriction;
      pts[i].old_pos = pts[i].pos;

      // Если это последний узел и включён груз — тянем его вниз сильнее
      float g =
          (kHasWeight && i == kSegments) ? kGravity * kWeightForce : kGravity;
      pts[i].pos += vel + sf::Vector2f{0.f, g};
    }

    // 2. Удерживаем расстояние между соседними точками и не пускаем ниже пола
    for (int iter = 0; iter < kIterations; ++iter) {
      for (int i = 0; i < kSegments; ++i) {
        if (segment_broken[i])
          continue;  // <-- разорванный сегмент не стягиваем

        sf::Vector2f delta = pts[i + 1].pos - pts[i].pos;
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (dist == 0.f) continue;

        float diff = (dist - kSegLength) / dist;
        sf::Vector2f offset = delta * diff;

        if (pts[i].pinned) {
          pts[i + 1].pos -=
              offset;  // Первую не двигаем, сдвигаем только вторую
        } else {
          pts[i].pos += offset * 0.5f;
          pts[i + 1].pos -= offset * 0.5f;
        }
      }

      // Столкновение с полом
      for (int i = 1; i <= kSegments; ++i) {
        if (pts[i].pos.y > kFloorY) {
          pts[i].pos.y = kFloorY;
        }
      }
    }

    // =========================================================================
    // ПОДСЧЁТ ОШИБКИ РАСТЯЖЕНИЯ
    // =========================================================================
    float max_error = 0.f;  // Переменная для хранения самой большой ошибки
                            // среди всех сегментов
    for (int i = 0; i < kSegments; ++i) {
      sf::Vector2f delta = pts[i + 1].pos - pts[i].pos;
      float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);

      // Относительная ошибка: насколько текущая длина отличается от идеальной
      // (в долях)
      float error = std::abs(dist - kSegLength) / kSegLength;
      max_error = std::max(max_error, error);
    }

    // Выводим ошибку в процентах каждые 30 кадров (раз в полсекунды), чтобы не
    // засорять консоль
    static int frame_count = 0;
    if (++frame_count % 30 == 0) {
      std::cout << "Maks. oshibka dliny: " << (max_error * 100.f) << "%\n";
    }

    // 3. Отрисовка
    window.clear(sf::Color::Black);
    window.draw(floor_rect);

    // Линии сегментов
    sf::VertexArray lines(sf::PrimitiveType::Lines, kSegments * 2);
    for (int i = 0; i < kSegments; ++i) {
      if (segment_broken[i]) {
        // Дублируем точку, чтобы линия нулевой длины не рисовалась
        lines[i * 2].position = pts[i].pos;
        lines[i * 2 + 1].position = pts[i].pos;
      } else {
        lines[i * 2].position = pts[i].pos;
        lines[i * 2 + 1].position = pts[i + 1].pos;
      }
    }
    window.draw(lines);

    // Точка крепления
    anchor_dot.setPosition(pts[0].pos);
    window.draw(anchor_dot);

    // Груз на конце
    if (kHasWeight) {
      weight_dot.setPosition(pts[kSegments].pos);
      window.draw(weight_dot);
    }

    window.display();
  }

  return 0;
}
