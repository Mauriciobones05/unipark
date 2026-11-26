# Testes e validação

## Situação real (leia primeiro)

| Item | Situação |
|---|---|
| Firmware principal e 7 programas de teste de hardware **compilam** (PlatformIO, espressif32 6.9.0) | ✅ executado |
| Imagem LittleFS (`buildfs`) gerada | ✅ executado |
| 23 testes de lógica no PC (`pio test -e native`) | ✅ executado, 23/23 passaram (inclui vagas, lotação, entrada/saída, expiração de autorização) |
| Simulador do painel (`node frontend/mock/smoke.mjs`) | ✅ executado, passou. Valida a API simulada, não o firmware |
| Gravação no ESP32 e qualquer teste com hardware | ❌ **NÃO executado** (sem hardware disponível ao desenvolver) |
| Resultados T01 a T06 | ⬜ **A medir por você**; as tabelas abaixo estão vazias de propósito |

## 1. Testes individuais de hardware

Cada um é um ambiente PlatformIO que compila só o seu arquivo de `hardware_tests/` (não conflita com o firmware principal).
Grave e abra o monitor serial no mesmo comando:

```
pio run -e <ambiente> -t upload ; pio device monitor
```

| # | Ambiente | Arquivo | O que verificar |
|---|---|---|---|
| 1 | `hw_leds` | `t1_leds.cpp` | Verde e vermelho alternam a cada 500 ms |
| 2 | `hw_arrival` | `t2_sensor_chegada.cpp` | Serial mostra VEICULO/livre; LED verde espelha o sensor |
| 3 | `hw_obstacle` | `t3_sensor_obstaculo.cpp` | Serial mostra OBSTACULO/livre; LED vermelho espelha |
| 4 | `hw_servo` | `t4_servo.cpp` | Servo alterna entre `angleClosed` e `angleOpen` a cada 2 s. **Use para calibrar** |
| 6 | `hw_wifi` | `t6_wifi_ap.cpp` | Rede `Cancela-ESP32` aparece; serial conta clientes |
| 7 | `hw_http` | `t7_http.cpp` | `http://192.168.4.1/` mostra "ola do ESP32" |

Ordem sugerida: 1 → 2 → 3 → 6 → 7 → 4 (servo por último, já com a fonte externa e o palito sem tocar na bancada).

## 1b. Teste do estacionamento no hardware (a executar)

1. Modo automático, 5 vagas livres. Aproxime o carrinho do sensor de chegada: a cancela abre; as vagas **só diminuem depois** que o carrinho cruzar o sensor de passagem.
2. Repita até lotar: a 6ª tentativa **não abre** e o painel mostra LOTADO.
3. `LIBERAR SAÍDA` + passagem: as vagas livres sobem 1. `LIBERAR ENTRADA` com lotado: recusado (409).
4. Autorização sem passagem: libere a entrada e não passe nada; a cancela fecha e a contagem não muda.
5. Registre os resultados na planilha.

## 2. Testes de lógica no PC

```
pio test -e native
```

Exige `gcc/g++` no PATH (no Windows: instale MSYS2/MinGW-w64). Cobre: boot, abertura, fechamento automático,
obstáculo (20 recusas), reversão, bloqueios, modo manual, estacionamento e o filtro.

## 3. Critérios de desempenho

**Critérios previstos / Testes implementados / Executados / Medidos** — preencha a última coluna após os ensaios.

| ID | Critério previsto | Mecanismo implementado | Implementado | Executado | Resultado medido |
|---|---|---|---|---|---|
| T01 | Abertura iniciada ≤ 500 ms após detecção válida (20 medições) | Firmware mede `agora − início da leitura bruta` a cada abertura automática; guarda as 20 últimas (`/api/metrics`, painel) | ✅ | ⬜ | _preencher_ |
| T02 | 20/20 tentativas de fechar com obstáculo bloqueadas | Contadores `closeBlockedByObstacle`, `reversals`, `closeStartedWithObstacle` (deve ser 0) | ✅ | ⬜ | _preencher_ |
| T03 | ≥ 19/20 comandos válidos em ≤ 1 s | `tools/t03_comunicacao.ps1` (mede no cliente, gera CSV) | ✅ | ⬜ | _preencher_ |
| T04 | Proteções locais continuam sem cliente | Laço de segurança independente do HTTP | ✅ | ⬜ | _preencher_ |
| T05 | _Removido_ (dependia do fim de curso) | – | – | – | – |
| T06 | _Removido_ (dependia da falha do T05) | – | – | – | – |

### T01 — Tempo de resposta

1. Reinicie o ESP32 (zera as medições), modo automático, cancela FECHADA.
2. Aproxime o carrinho do sensor de chegada; espere a cancela abrir e fechar.
3. Repita 20 vezes. Leia no painel (cartão "Medições") ou com `tools\metricas.ps1` o campo `response.lastMs`.
4. Critério: todos ≤ 500 ms. O valor inclui o filtro de 60 ms, portanto o mínimo esperado é ≈ 60 ms.

Observação: o T01 mede até o **início do comando** de abertura, não até o palito se mover fisicamente.

### T02 — Segurança contra obstáculos

Para cada tentativa (20):
1. Cancela ABERTA, coloque um objeto (dedo/borracha) no feixe do sensor de passagem.
2. Clique **FECHAR CANCELA**: deve vir mensagem de recusa (409) e a cancela continuar aberta.
3. Registre sucesso se continuou aberta. No fim confira `closeBlockedByObstacle = 20` e `closeStartedWithObstacle = 0`.
4. Variação complementar: com a cancela FECHANDO, coloque o obstáculo e confira a reabertura (`reversals`).

### T03 — Comunicação Wi-Fi

Conectado à rede do ESP32: `powershell -ExecutionPolicy Bypass -File tools\t03_comunicacao.ps1`. O script envia 20 comandos `POST /api/mode` (válidos, sem mover o servo), imprime tempos e grava `tools\t03_resultado.csv`.

### T04 / Falha 1 — Perda de comunicação Wi-Fi

1. Ligue o sistema; conecte o celular; confira o painel.
2. Desconecte o celular (desligue o Wi-Fi do telefone).
3. Aproxime o carrinho: a cancela deve abrir sozinha (modo automático). Cubra o sensor de passagem: ela não deve fechar.
4. Tire o obstáculo: deve fechar após `closeDelayMs`.
5. Reconecte e abra `http://192.168.4.1`: o painel volta a atualizar e a lista de eventos mostra o que ocorreu.
6. Anote tudo na planilha. *(O estado da conexão é "cliente desconectado". A queda do próprio Access Point só pode ser simulada reiniciando o ESP32.)*


## 4. Desafios técnicos (modelo de registro)

### Desafio 1 — Calibração e confiabilidade dos sensores

| Teste | Posição/distância do carrinho | Repetições | Detectou | Falsos positivos | Observações |
|---|---|---|---|---|---|
| 1 | Centro do feixe, 2 cm | 10 | _preencher_ | | |
| 2 | Centro, 5 cm | 10 | | | |
| 3 | Centro, 8 cm | 10 | | | |
| 4 | Deslocado para a lateral | 10 | | | |
| 5 | Carrinho em movimento (lento/rápido) | 10 | | | |
| 6 | Com luz forte/janela | 10 | | | |

Registrar: problema observado → teste → resultado → decisão (ex.: ajuste do potenciômetro, `FILTER_ARRIVAL`, posição do sensor).

### Desafio 2 — Segurança da movimentação

| Item | Procedimento | Resultado | Decisão técnica |
|---|---|---|---|
| Obstáculo | Ver T02 | _preencher_ | |
| Alimentação do servo | Medir a tensão do servo (multímetro) durante o movimento, com e sem capacitor; observar reinícios do ESP32 | _preencher_ | |

## 5. O que os testes NÃO provam

- A posição real do palito: aberta e fechada são estimadas por tempo (sem fim de curso).
- Funcionamento sob luz solar, carrinhos escuros/espelhados, vibração.
- Segurança elétrica da sua montagem: confira com o multímetro antes de energizar (ver `montagem.md`).

A planilha-modelo é `docs/planilha_resultados.csv`.
