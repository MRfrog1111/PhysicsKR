#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

struct Node {
  sf::Vector2f pos;
  sf::Vector2f prev_pos;
  float inv_mass;  // 0.0f для неподвижной точки крепления
};

struct DistanceConstraint {
  int idx_a;
  int idx_b;
  float rest_length;
};

struct SimulationStats {
  float max_relative_error = 0.f;
  double step_time_ms = 0.0;
};

inline float Length(sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

inline void PredictPositions(std::vector<Node>& nodes, float dt, float gravity,
                             float damping) {
  for (auto& node : nodes) {
    if (node.inv_mass == 0.f) {
      continue;
    }
    sf::Vector2f velocity = (node.pos - node.prev_pos) * damping;
    node.prev_pos = node.pos;
    node.pos += velocity + sf::Vector2f{0.f, gravity} * (dt * dt);
  }
}

inline void SolveConstraints(std::vector<Node>& nodes,
                             const std::vector<DistanceConstraint>& constraints,
                             int iterations, float floor_y,
                             float floor_friction) {
  for (int iter = 0; iter < iterations; ++iter) {
    // 1. Коррекция длин сегментов (PBD)
    for (const auto& c : constraints) {
      Node& a = nodes[c.idx_a];
      Node& b = nodes[c.idx_b];

      float w_sum = a.inv_mass + b.inv_mass;
      if (w_sum <= 0.f) {
        continue;
      }

      sf::Vector2f delta = b.pos - a.pos;
      float current_len = Length(delta);
      if (current_len < 1e-6f) {
        continue;
      }

      float diff = (current_len - c.rest_length) / current_len;
      sf::Vector2f correction = delta * diff;

      a.pos += correction * (a.inv_mass / w_sum);
      b.pos -= correction * (b.inv_mass / w_sum);
    }

    // 2. Взаимодействие с плоским полом
    for (auto& node : nodes) {
      if (node.inv_mass == 0.f) {
        continue;
      }
      if (node.pos.y > floor_y) {
        node.pos.y = floor_y;
        float dx = node.pos.x - node.prev_pos.x;
        node.prev_pos.x = node.pos.x - dx * floor_friction;
      }
    }
  }
}

inline float ComputeMaxRelativeError(
    const std::vector<Node>& nodes,
    const std::vector<DistanceConstraint>& constraints) {
  float max_err = 0.f;
  for (const auto& c : constraints) {
    float current_len = Length(nodes[c.idx_b].pos - nodes[c.idx_a].pos);
    float rel_err = std::abs(current_len - c.rest_length) / c.rest_length;
    max_err = std::max(max_err, rel_err);
  }
  return max_err;
}

inline SimulationStats StepSimulation(
    std::vector<Node>& nodes,
    const std::vector<DistanceConstraint>& constraints, int iterations,
    float dt, float gravity, float damping, float floor_y,
    float floor_friction) {
  auto start = std::chrono::high_resolution_clock::now();

  PredictPositions(nodes, dt, gravity, damping);
  SolveConstraints(nodes, constraints, iterations, floor_y, floor_friction);

  auto end = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double, std::milli> elapsed = end - start;

  SimulationStats stats;
  stats.max_relative_error = ComputeMaxRelativeError(nodes, constraints);
  stats.step_time_ms = elapsed.count();
  return stats;
}
