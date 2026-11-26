#pragma once
// Leitura e filtragem dos 2 sensores digitais (chegada e passagem).
#include <Arduino.h>
#include "DebounceFilter.h"
#include "GateController.h"

class SensorManager {
 public:
  void begin();
  // Le os pinos e atualiza os filtros. Chamar a cada ciclo do loop().
  void update(uint32_t now);
  // Copia as leituras para a estrutura usada pela maquina de estados.
  GateInputs inputs(uint32_t now) const;



 private:
  static bool readActive(uint8_t pin, bool activeLow) { return (digitalRead(pin) == LOW) == activeLow; }
  DebounceFilter arrival_, obstacle_;
};
