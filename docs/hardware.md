# Mapa de Hardware — CNC Laser CO2 40W (ESP32 38 pinos)

## Visão geral da arquitetura

```
Painel/sensor               ┌──────────────────────────────────────────────┐
                            │  ESP32 DevKit (38 pinos) — FluidNC (fork)    │
  .nc (A4) ──► SD card ─────┤                                              │
  dashboard ─► LittleFS ────┤  JobScheduler + Checkpoint + Log + I/O        │
                            └──────────────┬───────────────────────────────┘
  Principal 5V ──► OR-ing ──► [buck 3.3V] ─┤
  18650 + TP4056 ◄──────────┘              └──► step/dir DRV8825 (X, Y)
                                           └──► Laser PWM ──► fonte TTL do tubo
                                           └── Relés: chiller, aquecedor, compressor
                                           └── MAX6675 x2 (termopar laser/reservatório)
                                           └── INA231 (I2C) corrente no retorno
                                           └── fluxo de água (pulso)
                                           └── estop (NC), tampa (NC), homing XY
                                           └── ADC: bateria, PSU
```

## Tabela de pinos (proposta inicial)

> Proposta de atribuição. Validar na montagem: evitar pinos de boot críticos
> (0, 2, 12, 15) e os de entrada-somente (34–39) em funções de saída.

| Função | GPIO | Observação |
|--------|------|------------|
| **Movimento** | | |
| X step | 26 | DRV8825 STEP_X (pulso) |
| X dir | 25 | DRV8825 DIR_X |
| Y step | 21 | DRV8825 STEP_Y |
| Y dir | 22 | DRV8825 DIR_Y |
| Enable | 23 | DRV8825 EN (ativo baixo, compartilhado X/Y) |
| **Homing** | | |
| Fim de curso X | 27 | NO -> GND; pull-up |
| Fim de curso Y | 14 | NO -> GND; pull-up |
| **Laser** | | |
| Laser PWM | 17 | Saída PWM p/ inversor da fonte do tubo |
| **Segurança** | | |
| Estop físico | 34 | NC -> GND (também no circuito de potência) |
| Tampa (lid) | 3 | NC -> GND (interlock físico + leitura) |
| **Relés auxiliares** | | |
| Chiller | 18 | ativo para ligar chiller |
| Aquecedor | 19 | ativo p/ resistência (anti-frio) |
| Compressor | 5 | ativo p/ ligar compressor (ar) |
| **Sensores** | | |
| Fluxo de água | 4 | entrada de pulsos (hall/flow) |
| MAX6675 SPI CLK | 13 | SPI CLK compartilhado |
| MAX6675 SPI MISO | 12 | SPI MISO compartilhado |
| MAX6675 CS (laser) | 33 | CS sensor termopar do laser |
| MAX6675 CS (reservatório) | 32 | CS sensor termopar do reservatório |
| INA231 SDA | 36 | I2C SDA |
| INA231 SCL | 39 | I2C SCL |
| ADC bateria | 35 | divisor p/ monitorar 18650 |
| ADC PSU | 34 | divisor p/ monitorar 5V principal |

> Notas:
> - `34` aparece duas vezes na tabela acima (estop e ADC PSU) — são candidatos;
>   escolher um dos dois na montagem conforme disponibilidade (a tabela final sai
>   da validação de pinos no build). `35` (ADC) e `34` (estop) podem ambos ser
>   entradas-somente.
> - SPI/I2C compartilham barramentos; apenas CS/SDA/SCL são exclusivos.
> - Confirmar pull-ups do I2C (padrão 4.7k).

## Esquema de energia

- **Fonte principal 5V** (PSU da máquina) -> alimenta o ESP32.
- **Backup 18650**: módulo **TP4056** (carga) + **OR-ing** (diodo Schottky ou
  PMOS) entre a 5V principal e a bateria; **buck 3.3V** (não LDO) da 18650 para
  a tensão do ESP32.
- **ADC PSU** detecta queda da 5V -> dispara checkpoint + deep-sleep.
- **ADC Bateria** -> dashboard % bateria; alerta de baixa.

## Cargas auxiliares (relés com diodo flyback)

- `chiller`: liga quando `T_reservatorio > T_chiller_on` (histerese); desliga em `T_chiller_off`.
- `aquecedor`: liga quando `T_reservatorio < T_min_cold`; desliga em `T_repouso`.
- `compressor`: liga `T_air_before` antes de iniciar o laser; desliga `T_air_after`
  depois do último corte. Durante o carrossel permanece ligado.
- `fluxo de água`: se fluxo == 0 **e** laser ativo -> corte de segurança do laser.

## Segurança

- **Intertravamento da tampa**: fio direto no `enable` da fonte CO2 (corta o laser
  se a tampa abrir), adicional ao software.
- **Estop**: botão NC no GPIO + também no circuito de potência do laser.

## Sensores

- **MAX6675 x2**: termopar Tipo K, SPI — laser (CS=33) e reservatório (CS=32).
- **INA231 (I2C)**: corrente no **retorno (negativo)** da fonte CO2 (shunt de baixa
  tensão, isolado). **NUNCA** na linha de alta tensão do tubo.
- **Fluxo de água** (hall): pulsos -> l/min.
