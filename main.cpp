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
constexpr float kStiffness = 1.0f;
constexpr float kDt = 1.f / 60.f;

constexpr bool kHasWeight = true;  // true = груз на конце, false = без груза
constexpr float kWeightMass = 15.0f;
constexpr float kWeightRadius = 14.f; // Радиус груза
constexpr float kGravity = 980.0f;  // Сила тяжести за кадр
constexpr float kWeightForce =
    1.5f;  // Во сколько раз груз тяжелее обычного узла ЭТО ПОТОМ ПОМЕНЯТЬ НА
           // СИЛУ С КОТОРОЙ ГРУЗ ДАВИТ НА ВЕРЕВКУ
constexpr float kFriction =
    0.99f;                        // Затухание скорости (сопротивление воздуха)
constexpr float kFloorY = 550.f;  // Уровень пола

const sf::Vector2f kCirclePos = sf::Vector2f({ 450.f, 320.f }); //центр круга
constexpr float kCircleRadius = 60.f; //радиус круга
constexpr float kEyeRadius = kCircleRadius * 0.1f; //радиус круга
// ==========================================

struct Point {
  sf::Vector2f pos;
  sf::Vector2f pred_pos;
  sf::Vector2f vel;
  bool pinned = false;
  float inv_mass = 1.0f;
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
    pts[i].pred_pos = pts[i].pos;
    pts[i].inv_mass = 1.0f;
  }

  pts[0].inv_mass = 0.0f;  // Первая точка закреплена

  if (kHasWeight) {
      pts.back().inv_mass = 1.0f / kWeightMass;
  }

  // Фигуры для отрисовки
  sf::RectangleShape floor_rect({800.f, 600.f - kFloorY});
  floor_rect.setPosition({0.f, kFloorY});
  floor_rect.setFillColor(sf::Color(50, 50, 50));

  sf::CircleShape anchor_dot(6.f);
  anchor_dot.setOrigin({6.f, 6.f});
  anchor_dot.setFillColor(sf::Color::Red);

  sf::CircleShape weight_dot(kWeightRadius);
  weight_dot.setOrigin({ kWeightRadius, kWeightRadius });
  weight_dot.setFillColor(sf::Color::Cyan);

  sf::CircleShape obstacle_circle(kCircleRadius);
  obstacle_circle.setOrigin({ kCircleRadius, kCircleRadius });
  obstacle_circle.setPosition(kCirclePos);
  obstacle_circle.setFillColor(sf::Color(sf::Color::Yellow));

  sf::CircleShape left_eye(kEyeRadius);
  left_eye.setOrigin({ kEyeRadius, kEyeRadius });
  left_eye.setPosition(kCirclePos + sf::Vector2f{ -kCircleRadius * 5.f/12.f, -kCircleRadius * 5.f / 12.f});
  left_eye.setFillColor(sf::Color(sf::Color::Black));

  sf::CircleShape right_eye(kEyeRadius);
  right_eye.setOrigin({ kEyeRadius, kEyeRadius });
  right_eye.setPosition(kCirclePos + sf::Vector2f{ kCircleRadius * 5.f / 12.f, -kCircleRadius * 5.f / 12.f });
  right_eye.setFillColor(sf::Color(sf::Color::Black));

  const int smile_segments = 24;
  const float smile_radius = kCircleRadius * 0.55f;
  const float smile_thickness = 4.f;
  const float start_angle = 30.f * 3.14159265f / 180.f;
  const float end_angle = 150.f * 3.14159265f / 180.f;

  sf::VertexArray smile(sf::PrimitiveType::TriangleStrip, (smile_segments + 1) * 2);
  for (int i = 0; i <= smile_segments; ++i) {
      float t = static_cast<float>(i) / smile_segments;
      float angle = start_angle + t * (end_angle - start_angle);
      sf::Vector2f dir(std::cos(angle), std::sin(angle));

      smile[i * 2].position = kCirclePos + dir * (smile_radius - smile_thickness * 0.5f);
      smile[i * 2].color = sf::Color::Black;

      smile[i * 2 + 1].position = kCirclePos + dir * (smile_radius + smile_thickness * 0.5f);
      smile[i * 2 + 1].color = sf::Color::Black;
  }

  bool dragging = false;
  sf::Vector2i right_pressed = {-1, 0}, right_released = {-1, 0};

  float iter_stiffness = 1.0f - std::pow(1.0f - kStiffness, 1.0f / kIterations);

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
                  pts[kSegments].pos = { pts[kSegments - 1].pos.x + kSegLength,
                                        pts[kSegments - 1].pos.y };
                  pts[kSegments].pred_pos = pts[kSegments].pos;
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
          pts[0].pred_pos = pts[0].pos;
          pts[0].vel = { 0.f, 0.f };
      }

      //1 интегрирование сил и предсказание позиции
      for (int i = 0; i <= kSegments; i++) {
          if (pts[i].inv_mass == 0.0f) {
              pts[i].pred_pos = pts[i].pos;
              continue;
          }

          pts[i].vel.y += kGravity * kDt;
          pts[i].vel *= kFriction;
          pts[i].pred_pos = pts[i].pos + pts[i].vel * kDt;
      }

      //2 проецирование ограничений
      for (int iter = 0; iter < kIterations; ++iter) {
          for (int i = 0; i < kSegments; ++i) {
              if (segment_broken[i]) continue;

              float w1 = pts[i].inv_mass;
              float w2 = pts[i + 1].inv_mass;
              float w_sum = w1 + w2;
              if (w_sum == 0.0f) continue;

              sf::Vector2f delta = pts[i + 1].pred_pos - pts[i].pred_pos;
              float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
              if (dist == 0.0f) continue;

              float diff = (dist - kSegLength) / dist;
              sf::Vector2f correction = delta * diff * iter_stiffness;

              pts[i].pred_pos += correction * (w1 / w_sum);
              pts[i + 1].pred_pos -= correction * (w2 / w_sum);
          }

          for (int i = 0; i <= kSegments; ++i) {
              if (pts[i].inv_mass == 0.0f) continue;

              float point_radius = (kHasWeight && i == kSegments) ? kWeightRadius : 0.f;

              if (pts[i].pred_pos.y > kFloorY - point_radius) {
                  pts[i].pred_pos.y = kFloorY - point_radius;
              }

              sf::Vector2f to_point = pts[i].pred_pos - kCirclePos;
              float dist = std::sqrt(to_point.x * to_point.x + to_point.y * to_point.y);
              float min_dist = kCircleRadius + point_radius;

              if (dist < min_dist) {
                  if (dist > 0.0001f) {
                      pts[i].pred_pos = kCirclePos + (to_point / dist) * min_dist;
                  }
                  else {
                      pts[i].pred_pos.y = kCirclePos.y - min_dist;
                  }
              }
          }
      }

      //3 обновление реальной скорости и позиции
      for (int i = 0; i <= kSegments; ++i) {
          if (pts[i].inv_mass == 0.0f) continue;

          pts[i].vel = (pts[i].pred_pos - pts[i].pos) / kDt;
          pts[i].pos = pts[i].pred_pos;
      }

      float max_error = 0.f;
          for (int i = 0; i < kSegments; ++i) {
              if (segment_broken[i])
                  continue;  // <-- разорванный сегмент не стягиваем

              sf::Vector2f delta = pts[i + 1].pos - pts[i].pos;
              float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
              float error = std::abs(dist - kSegLength) / kSegLength;
              max_error = std::max(max_error, error);
          }

          static int frame_count = 0;
          if (++frame_count % 30 == 0) {
              std::cout << "Maks. oshibka dliny: " << (max_error * 100.f) << "%\n";
          }

          // Отрисовка
          window.clear(sf::Color::Black);
          window.draw(floor_rect);
          window.draw(obstacle_circle);
          window.draw(left_eye);
          window.draw(right_eye);
          window.draw(smile);

          // Линии сегментов
          sf::VertexArray lines(sf::PrimitiveType::Lines, kSegments * 2);
          for (int i = 0; i < kSegments; ++i) {
              if (segment_broken[i]) {
                  // Дублируем точку, чтобы линия нулевой длины не рисовалась
                  lines[i * 2].position = pts[i].pos;
                  lines[i * 2 + 1].position = pts[i].pos;
              }
              else {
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
