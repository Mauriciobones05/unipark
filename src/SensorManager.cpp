#include "SensorManager.h"

void SensorManager::begin() {
  // FC-51 tem saida ativa (comparador LM393), nao precisa de pull-up.
  pinMode(PIN_ARRIVAL, INPUT);
  pinMode(PIN_OBSTACLE, INPUT);
  uint32_t now = millis();
  arrival_.begin(FILTER_ARRIVAL, readActive(PIN_ARRIVAL, ARRIVAL_ACTIVE_LOW), now);
  obstacle_.begin(FILTER_OBSTACLE, readActive(PIN_OBSTACLE, OBSTACLE_ACTIVE_LOW), now);
}

void SensorManager::update(uint32_t now) {
  arrival_.update(readActive(PIN_ARRIVAL, ARRIVAL_ACTIVE_LOW), now);
  obstacle_.update(readActive(PIN_OBSTACLE, OBSTACLE_ACTIVE_LOW), now);

}

GateInputs SensorManager::inputs(uint32_t now) const {
  GateInputs in;
  in.now = now;
  in.arrival = arrival_.active();
  in.arrivalRawSince = arrival_.rawChangedAt();
  in.obstacle = obstacle_.active();
  in.obstacleRaw = obstacle_.rawActive();
  in.obstacleChangedAt = obstacle_.changedAt();
  return in;
}
