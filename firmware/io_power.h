// I/O Manager + Power Manager — chiller, aquecedor, compressor, fluxo,
// corrente (INA231), temperatura (MAX6675 x2), e Power/Recovery (18650).
// REFERÊNCIA de interface p/ integrar no tree do FluidNC.
#ifndef CNC_IO_POWER_H
#define CNC_IO_POWER_H

#include <cstdint>

namespace cnc {

class EventLog;
class CheckpointMgr;
class JobScheduler;

// ------------------------------ Periféricos ------------------------------
class IOManager {
 public:
  void init();
  void poll();                // chamado periodicamente (ex.: 1 Hz, não-crítico)

  // Temperaturas (termopar) em °C.
  float tempLaserC();        // MAX6675 CS laser
  float tempReservoirC();    // MAX6675 CS reservatório

  // Fluxo de água em L/min.
  float flowLpm();

  // Corrente do laser (mA) via INA231 no retorno (negativo).
  float laserCurrentMa();

  // Saídas:
  void setChiller(bool on);
  void setHeater(bool on);
  void setCompressor(bool on);

  // Tensões ADC.
  float batteryV();  // 18650
  float psuV();      // 5V principal

  bool sensorOk() const;

 private:
  bool active = false;
};

// Lógica de acionamento (thresholds + histerese) vive em io_power.cpp:

// Chiller: liga se T_reservoir > t_on; desliga se < t_off.
// Aquecedor: liga se T_reservoir < t_cold; desliga se > t_rest.
// Compressor: liga air_before antes do laser; desliga air_after após o último.

// ------------------------------ Power / Recovery ------------------------------
class PowerManager {
 public:
  // Detecta queda da 5V principal (ADC PSU).
  bool mainPowerPresent() const;

  // Chamado quando a 5V cai: grava checkpoint (+ motivo Power) e entra em
  // deep-sleep (consumo ~µA). A 18650 mantém RTC RAM viva.
  void onPowerLoss(EventLog& log);

  // Acordado (EXT wake / RTC timer). Aguarda `stable_min` com energia estável.
  // Se estabilizar e houver checkpoint de job interrompido -> retoma (resume).
  // Senão -> volta a deep-sleep.
  void onPowerRestore(int stableMin, CheckpointMgr& cp, JobScheduler& sched);
};

#endif  // CNC_IO_POWER_H