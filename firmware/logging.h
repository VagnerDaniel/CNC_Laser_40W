// Log — log de eventos da máquina.
// REFERÊNCIA de interface p/ integrar no tree do FluidNC.
#ifndef CNC_LOGGING_H
#define CNC_LOGGING_H

#include <cstdint>
#include <string>

namespace cnc {

enum class Evt : uint8_t {
  Startup,     // boot / homing feito
  Upload,      // upload/remoção de arquivo .nc
  JobStart,    // início de job
  JobEnd,      // término de job
  Interrupt,   // qualquer interrupção (motivo em msg)
  Checkpoint,  // checkpoint salvo
  PowerLoss,   // queda de energia
  PowerRestore,// energia normalizada
  PowerSleep,  // entrando em deep-sleep
  Resume,      // ação de retomada
  Abort,       // abortou/descartou retomada
  Config,      // mudança de config/fila
  Error,       // erro / falha de sensor
};

// Log híbrido: ring (RAM) p/ tempo real + logA/logB no LittleFS + arquivo no SD.
class EventLog {
 public:
  EventLog(size_t ringCap = 1024);

  void log(Evt type, const std::string& msg);
  void logUpload(const char* file);
  void logJob(bool start, const char* file, int cell);

  // Rotação: quando o ativo enche, o standby cheio é movido p/ SD (best-effort);
  // se o SD falhar, mantém no LittleFS (sempre há standby no ESP32).
  bool rotate();

  // Cliente (browser) espelha o log a cada 30 min (feito no JS, ver dashboard).
  const std::string& ringLatest() const;

 private:
  // logA/logB no LittleFS; arquivamento em /sd/logs/.
};
}  // namespace cnc

#endif  // CNC_LOGGING_H