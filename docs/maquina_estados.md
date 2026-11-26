# Máquina de estados

Implementada em `src/GateController.cpp` (lógica pura, sem Arduino, testada no PC).

## Diagrama

```mermaid
stateDiagram-v2
    [*] --> INICIALIZANDO
    INICIALIZANDO --> FECHADA: passagem livre (ângulo fechado comandado)

    FECHADA --> ABRINDO: veículo detectado (modo auto) / comando abrir
    ABRINDO --> ABERTA: ângulo aberto atingido (estimado por tempo)
    ABERTA --> FECHANDO: passagem livre por closeDelayMs (auto) / comando fechar sem obstáculo
    FECHANDO --> FECHADA: ângulo fechado atingido (estimado por tempo)
    FECHANDO --> ABRINDO: obstáculo OU comando abrir
    FALHA --> FECHANDO: recuperar (1 tentativa)

```

## Estados

| Estado | Entrada | Saída | LED vermelho | LED verde | Servo |
|---|---|---|---|---|---|
| INICIALIZANDO | Boot | Passagem livre (ou obstáculo sai, se havia) | aceso | apagado | **sem PWM** até ser seguro |
| FECHADA | Ângulo fechado atingido | Chegada (auto) ou comando abrir | aceso | apagado | mantém ângulo fechado |
| ABRINDO | Início de abertura | Ângulo aberto atingido (tempo) | aceso | apagado | rampa até `angleOpen` em `travelOpenMs` |
| ABERTA | Abertura concluída (estimada) | Fechamento autorizado ou falha | apagado | **aceso** (sem falha) | mantém `angleOpen` |
| FECHANDO | Fechamento autorizado | Ângulo fechado atingido, obstáculo ou comando abrir | pisca lento (500 ms) | apagado | rampa até `angleClosed` em `travelCloseMs` |
| FALHA | Nenhuma condição atual (ver nota abaixo) | Somente `reset-fault` válido | pisca rápido (150 ms) | apagado | mantém último ângulo, **nenhum movimento automático** |

## Transições permitidas e proibidas

| De \ Comando | `open` | `close` | `reset-fault` | `mode` |
|---|---|---|---|---|
| INICIALIZANDO | 409 | 409 | 409 | 200 |
| FECHADA | **200** | 409 (já fechada) | 409 (sem falha) | 200 |
| ABRINDO | 409 | 409 (aguarde) | 409 | 200 |
| ABERTA | 409 (já aberta) | **200** se sem obstáculo, senão 409 | 409 | 200 |
| FECHANDO | **200** (reverte, é seguro) | 409 | 409 | 200 |
| FALHA | 409 | 409 | 200 se sem obstáculo, senão 409 | 200 |

`mode` inválido (diferente de `auto`/`manual`) retorna **400**.

Transições **proibidas** (não existem no código): FECHADA→FECHANDO, ABRINDO→FECHANDO,
FALHA→ABRINDO/ABERTA, qualquer saída de FALHA sem `reset-fault`.

## Comandos de estacionamento

| Comando | Condições (senão 409) |
|---|---|
| `release-entry` | Sem FALHA/INICIALIZANDO; há vaga livre; nenhuma autorização pendente |
| `release-exit` | Sem FALHA/INICIALIZANDO; há veículo dentro; nenhuma autorização pendente |
| `parking/occupied` | Valor numérico (400 se inválido ou acima da capacidade) |

Em FECHADA/FECHANDO o comando inicia a abertura (reabrir é seguro); em ABRINDO/ABERTA apenas registra a autorização. A contagem ocorre na passagem (sensor de passagem), nunca no comando.

## Prioridade das condições de segurança

1. Obstáculo (filtrado **ou** bruto) em FECHANDO → reabre imediatamente. Vence qualquer comando.
2. `startClosing()` recusa iniciar se houver obstáculo (barreira final; contador `closeStartedWithObstacle` deve ficar em 0).
3. Falha ativa → bloqueia abrir e fechar.
4. Só depois vêm os comandos remotos e o modo automático.

Os modos AUTOMÁTICO e MANUAL **mantêm todas essas proteções**. Diferença: no manual a cancela não abre
na chegada do carro nem fecha sozinha.

## Comportamento seguro na inicialização

O ESP32 não sabe onde o palito está ao ligar. Regras:

- Nenhum pulso PWM é gerado enquanto o estado for INICIALIZANDO sem decisão.
- Passagem livre → FECHADA: o firmware **assume** o palito fechado e comanda `angleClosed` (não há como confirmar a posição real).
- Obstáculo presente → espera sem mover.


## Falhas

Sem fim de curso, o firmware não tem sensor que detecte falha de posição: **nenhum código de falha é gerado hoje**.
O estado FALHA, o `POST /api/reset-fault` e o campo `fault` da API continuam no código, mas nenhuma condição leva a FALHA.

**Não detectável:** posição real do palito (durante o movimento, aberta ou fechada), servo travado, com folga ou
sem energia, queda de tensão que não impeça o movimento. As posições são **estimadas por tempo**, nunca confirmadas.

## Recuperação (`POST /api/reset-fault`)

Só tem efeito se o estado for FALHA (hoje inalcançável; senão responde 409). Com obstáculo na passagem, responde 409.
Caso contrário faz **uma** tentativa de fechamento lento (o servo vai ao ângulo aberto e fecha em `travelCloseMs`).
## Perda de Wi-Fi

| Situação | Efeito | Tratamento |
|---|---|---|
| Cliente (celular) desconecta ou a aba fecha | Nenhum no firmware. Laço de sensores/estados é independente do HTTP | Segue o modo atual. Ao reconectar, o painel se atualiza sozinho. O frontend mostra "Sem conexão" após 2,5 s sem resposta |
| Access Point deixa de existir | Gate segue funcionando localmente | A tarefa web verifica o AP a cada 5 s, reinicia e registra o evento |
| Cliente travado no meio de uma requisição | Só a tarefa web (núcleo 0) é atrasada | Servo/sensores rodam no `loop()` (núcleo 1) |

Segurança em primeiro lugar: nenhum comando pendente é "guardado" para executar após a reconexão.
