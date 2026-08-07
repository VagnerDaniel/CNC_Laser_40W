// JobScheduler — carrossel no firmware.
// Este arquivo é REFERÊNCIA de interface para integrar no tree do FluidNC
// (normalmente em src/). Não compila sozinho.
#ifndef CNC_JOB_SCHEDULER_H
#define CNC_JOB_SCHEDULER_H

#include <cstdint>
#include <string>
#include <vector>

namespace cnc {

// Uma célula/job na fila.
struct Job {
  bool        enabled = true;
  std::string file;      // nome do .nc no SD
  float       offsetX;   // mm (G10 L2 P1)
  float       offsetY;
  int         line;      // índice de linha corrente (checkpoint)
  bool        running = false;
  bool        done    = false;
};

// Estado geral do carrossel.
enum class SchedState { Idle, Running, Paused, Interrupted, Completed };

class JobScheduler {
 public:
  // Carrega/recarrega a fila de jobs.csv (LittleFS).
  bool loadQueue(const std::string& path);
  bool saveQueue(const std::string& path);

  // Inicia o carrossel. `loop` reinicia quando a fila termina (loop infinito).
  void start(bool loop);
  void stop();                 // pára ao final do job atual
  void pause();                // completar linha + checkpoint + hold
  void resume();

  // Edição em tempo real da fila (dashboard).
  void toggleJob(size_t idx, bool enable);   // desliga job futuro
  void removeJob(size_t idx);
  bool addJob(const Job& j);

  // Loop do firmware: chamar a cada ciclo livre.
  void poll();

  // Executa um job (aplica G10 L2 e roda $SD:<file>) — bloco.
  void runJob(Job& j);

 private:
  std::vector<Job> jobs_;
  size_t     cur_ = 0;
  bool       loop_ = false;
  SchedState state_ = SchedState::Idle;
};

}  // namespace cnc
#endif  // CNC_JOB_SCHEDULER_H