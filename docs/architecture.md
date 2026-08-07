# Arquitetura — CNC Laser CO2 40W

> Projeto: fork do FluidNC em ESP32 (38 pinos). Inteligência (carrossel, resume,
> periféricos) roda **no firmware**; o browser é só a interface.

## Camadas

```
 [Dashboard web] (servido do LittleFS, same-origin)
        | WS + HTTP
 [ESP32 — FluidNC fork]
   ├── Motion/GRBL (FluidNC base): XY, laser Gcode, homing
   ├── JobScheduler  : fila `jobs.csv`, offset por célula (G10 L2), loop/carrossel
   ├── Checkpoint    : rolling em RTC RAM; flush no LittleFS em eventos; resume
   ├── InterruptBus  : estop/tampa/água/temperatura/pausa/watchdog -> interrupt_and_checkpoint()
   ├── Log           : logA/logB no LittleFS (standby) + arquivo no SD + clone browser
   ├── PowerManager  : queda 5V -> checkpoint + deep-sleep; volta -> estabiliza -> retoma/dorme
   └── IOManager     : chiller, aquecedor, compressor, fluxo, INA231, MAX6675
 [HW]: DRV8825 X/Y, fonte laser CO2, chiller, aquecedor, compressor, sensores
```

## Fluxo de trabalho típico (carrossel)
1. Browser envia `.nc` de cada A4 p/ SD; editor de `jobs.csv` no LittleFS
2. Inicia carrossel (firmware) — **browser pode fechar**
3. Para cada job habilitado: `G10 L2 P1` (offset da célula) + `$SD:<file>` + aguarda idle
4. Fim da fila + loop ON -> reinicia (loop infinito)
5. Qualquer interrupção -> checkpoint (RTC RAM + LittleFS) + motivo no log

## Retomada (boot)
1. Homing (0,0 canto inferior direito)
2. Lê checkpoint (LittleFS) / RTC RAM
3. Modo A: G0 até posição salva + continua do **índice de linha** salvo
4. Modo B (fallback): reinicia o arquivo do job

## Energia
- 5V principal + 18650 (TP4056 + OR-ing + buck 3.3V) p/ ESP32
- Queda 5V -> checkpoint + deep-sleep; retorno -> N min estável -> retoma
   (se checkpoint de job interrompido) ou volta a dormir.

## Armazenamento
- **LittleFS**: `jobs.csv`, `resume_state.json`, `logs/events.log` (ativo), dashboard
- **SD**: arquivos `.nc` dos A4, logs arquivados (`/sd/logs/`), (opcional histórico)
- **RTC RAM**: checkpoint rolling (a cada comando, zero desgaste)

## Segurança
- Tampa: intertravamento **físico** no enable da fonte CO2 + software (termo linha + grava)
- Estop e fluxo de água ausente + laser ligado -> corte imediato
- Medição de corrente CO2 **somente no retorno (negativo)**, nunca na HV

## Status de implementação
- [x] Hardware pin map (docs/hardware.md)
- [x] `.config` inicial do FluidNC (config/machine.yaml)
- [x] Este documento
- [ ] Firmware: JobScheduler / Checkpoint / Interrupt / Log / IO+RPower (interface skeleton)
- [ ] Dashboard web (grade, fila, status, log, emergencia)
- [ ] Build + validação end-to-end