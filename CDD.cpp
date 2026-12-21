/*#include <SFML/Graphics.hpp>
#include <iostream>

float g = 20.f;
float e = 0.03f;

float base_speed_x = 2000.f;
float base_speed_y = 0.0f;

float b_start_x = 100.f;
float b_start_y = 150.f;
float b_wide = 10.f;

float w_x = 450.f;

float speed_x = base_speed_x;
float speed_y = base_speed_y;
float dt = 1.f / 60.f;
float fps = 1.f / dt;

float CrashTime() { return (w_x - (b_start_x+b_wide)) / base_speed_x; }

float NewBV() { return -speed_x * e; }

int main() {
    //visual setup
  sf::RenderWindow window(sf::VideoMode({800, 600}), "Task1");
  sf::RectangleShape bullet({b_wide, 10.f});  
  bullet.setFillColor(sf::Color::Cyan);       
  bullet.setPosition({b_start_x, b_start_y});  
  sf::RectangleShape rect2({120.f, 600.f});  
  rect2.setFillColor(sf::Color::White);   
  rect2.setPosition({w_x, 0.0f});            

  //time setup
  sf::Clock clock;
  sf::Clock global_clock;
  //window.setFramerateLimit(60);


  float crash_time = CrashTime();
  bool is_crash = false;

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window.close();
      }
    }
    if (global_clock.getElapsedTime().asSeconds() <= crash_time &&
        crash_time <= global_clock.getElapsedTime().asSeconds()+dt && !is_crash) {
      is_crash = true;
      bullet.setPosition({w_x - b_wide, b_start_y});
      speed_x = NewBV();
      std::cout << speed_x;
     // is_crash = false;
    }
    if (clock.getElapsedTime().asSeconds() >= dt) {
      clock.restart();
      bullet.move(sf::Vector2f(speed_x*dt, speed_y*dt));
      speed_y = base_speed_y + g * global_clock.getElapsedTime().asSeconds();
      std::cout << speed_x << " " << speed_y << "\n";
      window.clear(sf::Color::Black);

      window.draw(bullet);
      window.draw(rect2);

      window.display();
    }
  }

  return 0;
}*/