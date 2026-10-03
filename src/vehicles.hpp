#pragma once

#include "audio.hpp"
#include "raylib.h"

enum class VehicleType { Car, Truck, Bus, FireEngine, Tractor, Train, Boat, Plane, Helicopter, Rocket, Count };
constexpr int kVehicleTypes = static_cast<int>(VehicleType::Count);

struct Vehicle {
  VehicleType type = VehicleType::Car;
  Vector2 pos{0, 0};   // ground / water contact point (centre), or belly for flyers
  float dir = 1.0f;    // +1 faces right, -1 faces left
  float speed = 200;   // px/s along dir
  float vy = 0.0f;     // vertical velocity (rocket, helicopter bob)
  float scale = 1.0f;
  float age = 0.0f;
  float boost = 0.0f;  // seconds of zoom left after being clicked
  float bounce = 0.0f; // honk squash timer
  float bob = 0.0f;    // boats / helicopters
  Color color{255, 80, 80, 255};
  bool alive = true;
};

const char* vehicleName(VehicleType t);
Sfx vehicleSound(VehicleType t);
float vehicleBaseSpeed(VehicleType t);
Color vehicleRandomColor(VehicleType t);
Rectangle vehicleBounds(const Vehicle& v);
bool vehicleFlies(VehicleType t);

// Draws the vehicle procedurally at v.pos, facing v.dir, scaled by v.scale.
void drawVehicle(const Vehicle& v);
