// Checkpoint — resume universal de qualquer interrupção.
// REFERÊNCIA de interface p/ integrar no tree do FluidNC.
#ifndef CNC_CHECKPOINT_H
#define CNC_CHECKPOINT_H

#include <cstdint>
#include <string>

namespace cnc {

// Motivos de interrupção que disparam interrupt_and_checkpoint().
enum class StopReason : uint8_t {
  None = 0,
  ManualPause,     // dashboard/controle
  Estop,           // botão físico
  LidOpen,         // tampa
  NoFlow,          // sem circulação de água
  Overtemp,        // temperatura alta (laser/reservatório)
  SensorFault,     // falha de sensor (MAX6675/flow/INA231)
  PowerLoss,       // queda da 5V principal
  Watchdog,        // reset / crash / reboot quente
};

struct Checkpoint {
  bool        valid = false;
  std::string file;        // arquivo .nc em execução
  int         line = 0;    // índice de linha (exato/rolling)
  float       x = 0;       // posição salva (mm)
  float       y = 0;
  float       offsetX = 0; // offset da célula (G10 L2)
  float       offsetY = 0;
  size_t      jobIndex = 0;  // índice na fila
  bool        loop = false;
  StopReason  reason = StopReason::None;

  // Para "próxima linha" (tampa): registra a próxima linha a executar.
  int nextLine = -1;
};

class CheckpointMgr {
 public:
  // Chamado a cada comando executado — atualiza o rolling (RTC RAM, sem desgaste).
  void update(const char* file, int line, float x, float y);

  // Chamado por QUALQUER fonte de interrupção. Grava checkpoint no LittleFS
  // (e no RTC RAM) + motivo. Retorna imediatamente.
  void interrupt_and_checkpoint(StopReason r);

  // Grava o estado atual no LittleFS (usado em queda/estop).
  bool persist();

  // No boot: verifica se há trabalho interrompido.
  Checkpoint load();
  void        clear();

  // Retomada: homing já feito. Modo A: G0 até x,y e continua do `line`
  // (ou `nextLine`). Modo B (fallback): reinicia o arquivo do job.
  void resumeModeA(const Checkpoint& cp);
  void resumeModeB(const Checkpoint& cp);  // reinicia arquivo

  // RTC RAM: sobrevive a deep-sleep e resets quentes.
  Checkpoint rolling_;   // em memória RTC
};

}  // namespace cnc
#endif  // CNC_CHECKPOINT_H