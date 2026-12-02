# Documentação do código – Leitura do medidor Finder 7M via Modbus

Este documento descreve cada função usada no sketch que lê o medidor de energia **Finder 7M** por Modbus (RS485) usando a biblioteca `Finder7M.h`.

> **Observação importante:** a documentação abaixo foi escrita a partir do uso das funções no sketch (nomes, parâmetros e forma como os retornos são tratados). O arquivo `Finder7M.h` não foi fornecido, então os **tipos exatos** (por exemplo, `Finder7MModelNumber`) e as **unidades** devem ser confirmados no header da biblioteca e no mapa de registradores Modbus do 7M. Os pontos incertos estão sinalizados com ⚠️.

---

## Índice

1. [Visão geral do fluxo](#1-visão-geral-do-fluxo)
2. [Objetos, tipos e constantes](#2-objetos-tipos-e-constantes)
3. [Como ler o valor de um `Measure`](#3-como-ler-o-valor-de-um-measure)
4. [Funções do Arduino (`setup` e `loop`)](#4-funções-do-arduino)
5. [Inicialização da biblioteca](#5-inicialização-da-biblioteca)
6. [Identificação do equipamento](#6-identificação-do-equipamento)
7. [Contadores de energia MID](#7-contadores-de-energia-mid)
8. [Medição de tensão](#8-medição-de-tensão)
9. [Medição de corrente](#9-medição-de-corrente)
10. [Medição de potência, frequência e tempo](#10-medição-de-potência-frequência-e-tempo)
11. [Contadores configuráveis (C1 a C16)](#11-contadores-configuráveis-c1-a-c16)
12. [Medições adicionais](#12-medições-adicionais)
13. [Distorção harmônica (THD)](#13-distorção-harmônica-thd)
14. [Funções auxiliares do sketch](#14-funções-auxiliares-do-sketch)

---

## 1. Visão geral do fluxo

1. `setup()` abre a serial de depuração e inicializa a biblioteca (`f7m.init()`).
2. `loop()` espera 3 segundos e, a cada ciclo, consulta o medidor no endereço Modbus `1`.
3. Cada leitura é impressa na serial por `printMeasure()` ou `printUint()`.
4. Toda função de leitura recebe o **endereço Modbus** do medidor como primeiro parâmetro, então é possível ler vários medidores no mesmo barramento chamando as mesmas funções com endereços diferentes.

---

## 2. Objetos, tipos e constantes

### Objetos

| Objeto | Tipo | Descrição |
|---|---|---|
| `f7m` | `Finder7M` | Objeto global da biblioteca. É por ele que todas as leituras Modbus são feitas (`f7m.getXxx(...)`). |
| `Serial` | `Serial_` / `UART` do core Arduino | Porta serial de depuração, aberta a 38400 baud. Só imprime os resultados; **não** é o barramento do medidor. ⚠️ O RS485 usado no Modbus é configurado dentro de `f7m.init()`. |

### Constantes

| Nome | Tipo | Valor | Descrição |
|---|---|---|---|
| `MODBUS_7M_ADDRESS` | `constexpr uint8_t` | `1` | Endereço Modbus (slave ID) do medidor. Deve coincidir com o endereço configurado no 7M. |
| `INVALID_MANTISSA` | código de erro | definido pela biblioteca | Falha ao ler a mantissa do registrador. |
| `INVALID_EXPONENT` | código de erro | definido pela biblioteca | Falha ao ler o expoente do registrador. |
| `INVALID_READ` | código de erro | definido pela biblioteca | Falha geral de leitura (sem resposta, CRC inválido, etc.). |
| `INVALID_DATA` | valor sentinela | definido pela biblioteca | Valor especial devolvido por funções que retornam `uint16_t` quando a leitura falhou (ver [`printUint`](#printuint)). |

### Tipos próprios da biblioteca

| Tipo | Usado em | Descrição |
|---|---|---|
| `Measure` | Quase todas as leituras | Classe que guarda uma medida no formato **mantissa × 10^expoente**, mais o estado de erro da leitura. Detalhada na [seção 3](#3-como-ler-o-valor-de-um-measure). |
| `Finder7MModelNumber` | `getModelNumber` | Tipo que recebe o número do modelo. Pelo uso (`String(modelBuffer, 16)`), é um tipo numérico inteiro. ⚠️ Confirmar o tipo real no header. |
| `Finder7MSerialNumber` | `getSerialNumber` | Tipo que recebe o número de série. Pelo uso (`String(serialBuffer, 8)`), também é um tipo numérico inteiro. ⚠️ Confirmar no header. |

---

## 3. Como ler o valor de um `Measure`

A grande maioria das funções retorna um objeto `Measure`, **que não é um tipo padrão da linguagem**. Ele não é um número simples: é um "pacote" com a medida e o status da leitura. O medidor 7M entrega os valores em formato de **mantissa e expoente**, e o `Measure` guarda as duas partes.

```
valor real = mantissa × 10^expoente
```

### Métodos do `Measure`

| Método | Retorno | Descrição |
|---|---|---|
| `m.mantissa()` | `int32_t` | Parte inteira significativa do valor. |
| `m.exponent()` | `int32_t` | Potência de 10 que multiplica a mantissa (pode ser negativa). |
| `m.toFloat()` | `float` | Converte para um número decimal comum (aplica `mantissa × 10^expoente`). **É o método que você normalmente quer usar.** |
| `m.isReadError()` | `bool` | `true` se a leitura falhou. **Sempre verifique antes de usar o valor.** |
| `m.getErrorCode()` | `uint8_t` | Código do erro: `INVALID_MANTISSA`, `INVALID_EXPONENT` ou `INVALID_READ`. Só faz sentido quando `isReadError()` é `true`. |

### Exemplo: pegar o valor como `float`

```cpp
Measure v1 = f7m.getVoltagePhase1(MODBUS_7M_ADDRESS);

if (!v1.isReadError())
{
    float tensao = v1.toFloat();   // valor final, ex.: 127.4
    Serial.println(tensao);
}
else
{
    Serial.println("Falha na leitura, código " + String(v1.getErrorCode()));
}
```

### Exemplo: o que `mantissa` e `exponent` representam

| mantissa | exponent | valor (`toFloat`) |
|---|---|---|
| `1274` | `-1` | `127.4` |
| `50` | `0` | `50.0` |
| `2` | `3` | `2000.0` |

> ⚠️ A unidade (V, A, W, Hz, etc.) **não vem no `Measure`**: ela é definida pelo tipo da grandeza. As unidades usuais estão indicadas nas tabelas abaixo, mas confirme no mapa Modbus do 7M.

---

## 4. Funções do Arduino

### `setup`

```cpp
void setup()
```

| Item | Descrição |
|---|---|
| **Retorno** | `void` |
| **Parâmetros** | Nenhum |
| **Descrição** | Executada uma vez na inicialização. Abre a serial de depuração a 38400 baud e chama `f7m.init()`. Se a inicialização falhar, o programa fica preso em um `while (1)` vazio (trava intencional, para não ler com a biblioteca não inicializada). |

### `loop`

```cpp
void loop()
```

| Item | Descrição |
|---|---|
| **Retorno** | `void` |
| **Parâmetros** | Nenhum |
| **Descrição** | Executada repetidamente. Aguarda 3 s (`delay(3000)`), depois lê todas as grandezas do medidor no endereço `MODBUS_7M_ADDRESS` e imprime cada uma na serial. As leituras são feitas na ordem: identificação, referências, energia MID, corrente, tensão, medições gerais, contadores C1–C16, medições adicionais e THD. |

---

## 5. Inicialização da biblioteca

### `f7m.init`

```cpp
bool init()
```

| Item | Descrição |
|---|---|
| **Retorno** | `bool`: `true` se a biblioteca/interface Modbus foi inicializada com sucesso, `false` caso contrário. |
| **Parâmetros** | Nenhum |
| **Como usar o retorno** | Use em um `if`. No sketch, se retornar `false`, o programa trava. |

```cpp
if (!f7m.init()) { while (1) {} }
```

---

## 6. Identificação do equipamento

Funções que lêem dados de cadastro do medidor.

### `f7m.getModelNumber`

```cpp
bool getModelNumber(uint8_t address, Finder7MModelNumber &buffer)
```

| Item | Descrição |
|---|---|
| **Retorno** | `bool`: `true` se a leitura foi bem-sucedida, `false` em caso de erro. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus do medidor.<br>`buffer` (`Finder7MModelNumber`): variável **preenchida pela função** com o número do modelo (passagem por referência). |
| **Como pegar o valor** | O valor **não vem no retorno**. Ele é gravado em `buffer`. O retorno `bool` só diz se deu certo. Depois de `true`, use a variável. |

```cpp
Finder7MModelNumber modelo;
if (f7m.getModelNumber(MODBUS_7M_ADDRESS, modelo))
{
    Serial.println(String(modelo, 16));  // imprime em hexadecimal
}
```

> No sketch o segundo argumento de `String(valor, base)` é a **base numérica**: o modelo é impresso em base 16 (hexadecimal).

### `f7m.getSerialNumber`

```cpp
bool getSerialNumber(uint8_t address, Finder7MSerialNumber &buffer)
```

| Item | Descrição |
|---|---|
| **Retorno** | `bool`: `true` se leu com sucesso. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus.<br>`buffer` (`Finder7MSerialNumber`): preenchido com o número de série. |
| **Como pegar o valor** | Igual ao `getModelNumber`: o valor fica em `buffer`. |

> No exemplo o número de série é impresso com `String(serialBuffer, 8)` (base 8, octal). Se o número de série impresso não bater com a etiqueta do equipamento, teste outra base (10 ou 16). ⚠️ Confirme a base correta na documentação do 7M.

### `f7m.getSoftwareReference`

```cpp
uint16_t getSoftwareReference(uint8_t address)
```

| Item | Descrição |
|---|---|
| **Retorno** | `uint16_t`: referência (versão) do software/firmware do medidor. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus. |
| **Tratamento de erro** | Em caso de falha, o valor retornado equivale ao sentinela `INVALID_DATA` quando convertido para `int16_t` (veja [`printUint`](#printuint)). |

### `f7m.getHardwareReference`

```cpp
uint16_t getHardwareReference(uint8_t address)
```

| Item | Descrição |
|---|---|
| **Retorno** | `uint16_t`: referência da versão de hardware. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus. |
| **Tratamento de erro** | Igual ao `getSoftwareReference`. |

---

## 7. Contadores de energia MID

Contadores de energia acumulada certificados (MID). Todas as funções têm a mesma assinatura:

```cpp
Measure getMIDxxxEnergy(uint8_t address)
```

| Item | Descrição |
|---|---|
| **Retorno** | `Measure` (ver [seção 3](#3-como-ler-o-valor-de-um-measure)). Use `toFloat()` para obter o valor. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus. |

### Energia ativa e reativa

| Função | Grandeza | Unidade usual ⚠️ |
|---|---|---|
| `getMIDInActiveEnergy` | Energia ativa **importada** (consumida) | Wh |
| `getMIDExActiveEnergy` | Energia ativa **exportada** (gerada/injetada) | Wh |
| `getMIDInReactiveEnergy` | Energia reativa importada | varh |
| `getMIDExReactiveEnergy` | Energia reativa exportada | varh |

### Versões "XK" (×1000)

As funções com sufixo `XK` retornam a mesma grandeza em escala ×1000 (é o contador de "ordem superior", útil quando o contador base estoura o limite do registrador).

| Função | Grandeza |
|---|---|
| `getMIDInActiveEnergyXK` | Energia ativa importada ×1000 |
| `getMIDExActiveEnergyXK` | Energia ativa exportada ×1000 |
| `getMIDInReactiveEnergyXK` | Energia reativa importada ×1000 |
| `getMIDExReactiveEnergyXK` | Energia reativa exportada ×1000 |

> ⚠️ Confirme na documentação do 7M como combinar o contador normal e o XK para obter o total acumulado.

---

## 8. Medição de tensão

Todas retornam `Measure` e recebem `address` (`uint8_t`). Unidade usual: **V** (graus nas funções de ângulo).

### Tensão de fase (fase-neutro)

| Função | Grandeza |
|---|---|
| `getVoltagePhase1` | Tensão da fase 1 (L1-N) |
| `getVoltagePhase2` | Tensão da fase 2 (L2-N) |
| `getVoltagePhase3` | Tensão da fase 3 (L3-N) |

### Tensão de linha (entre fases)

| Função | Grandeza |
|---|---|
| `getVoltagePhase12` | Tensão entre as fases 1 e 2 (L1-L2) |
| `getVoltagePhase23` | Tensão entre as fases 2 e 3 (L2-L3) |
| `getVoltagePhase31` | Tensão entre as fases 3 e 1 (L3-L1) |

### Ângulo de fase entre tensões

| Função | Grandeza | Unidade usual ⚠️ |
|---|---|---|
| `getPhaseAngleVoltage12` | Ângulo entre as tensões 1 e 2 | graus |
| `getPhaseAngleVoltage23` | Ângulo entre as tensões 2 e 3 | graus |
| `getPhaseAngleVoltage31` | Ângulo entre as tensões 3 e 1 | graus |

```cpp
Measure v12 = f7m.getVoltagePhase12(MODBUS_7M_ADDRESS);
if (!v12.isReadError()) { float v = v12.toFloat(); }
```

---

## 9. Medição de corrente

Todas retornam `Measure` e recebem `address` (`uint8_t`). Unidade usual: **A**.

| Função | Grandeza |
|---|---|
| `getCurrentPhase1` | Corrente da fase 1 |
| `getCurrentPhase2` | Corrente da fase 2 |
| `getCurrentPhase3` | Corrente da fase 3 |

---

## 10. Medição de potência, frequência e tempo

Todas retornam `Measure` e recebem `address` (`uint8_t`).

| Função | Grandeza | Unidade usual ⚠️ |
|---|---|---|
| `getFrequency` | Frequência da rede | Hz |
| `getActivePowerTotal` | Potência ativa total (P) | W |
| `getReactivePowerTotal` | Potência reativa total (Q) | var |
| `getApparentPowerTotal` | Potência aparente total (S) | VA |
| `getRunTime` | Tempo de funcionamento do medidor | conforme manual do 7M (ex.: horas) |

---

## 11. Contadores configuráveis (C1 a C16)

```cpp
Measure getEnergyCounterC1(uint8_t address)
// ... até ...
Measure getEnergyCounterC16(uint8_t address)
```

| Item | Descrição |
|---|---|
| **Funções** | `getEnergyCounterC1`, `getEnergyCounterC2`, ..., `getEnergyCounterC16` (16 funções idênticas, uma por contador). |
| **Retorno** | `Measure`: valor acumulado do contador. |
| **Parâmetros** | `address` (`uint8_t`): endereço Modbus. |
| **Descrição** | O 7M possui 16 contadores cuja grandeza contada (energia ativa, reativa, por tarifa, etc.) é **configurada no próprio medidor**. A função só devolve o valor; o que cada contador mede depende da configuração feita no equipamento. |

---

## 12. Medições adicionais

Todas retornam `Measure` e recebem `address` (`uint8_t`).

| Função | Grandeza | Unidade usual ⚠️ |
|---|---|---|
| `getPowerAngleTotal` | Ângulo de potência total (defasagem tensão/corrente) | graus |
| `getInternalTemperature` | Temperatura interna do medidor | °C |

---

## 13. Distorção harmônica (THD)

Todas retornam `Measure` e recebem `address` (`uint8_t`). Valor usual em **%**.

### THD de tensão

| Função | Grandeza |
|---|---|
| `getVoltagePhase1THD` | THD da tensão da fase 1 |
| `getVoltagePhase2THD` | THD da tensão da fase 2 |
| `getVoltagePhase3THD` | THD da tensão da fase 3 |

### THD de corrente

| Função | Grandeza |
|---|---|
| `getCurrentPhase1THD` | THD da corrente da fase 1 |
| `getCurrentPhase2THD` | THD da corrente da fase 2 |
| `getCurrentPhase3THD` | THD da corrente da fase 3 |

---

## 14. Funções auxiliares do sketch

Estas duas funções **não são da biblioteca**: foram escritas no próprio sketch para imprimir resultados.

### `printMeasure`

```cpp
void printMeasure(String label, Measure m)
```

| Item | Descrição |
|---|---|
| **Retorno** | `void` |
| **Parâmetros** | `label` (`String`): nome da grandeza a ser impresso.<br>`m` (`Measure`): medida lida do medidor. |
| **Descrição** | Imprime `label = [ mantissa=..., exponent=..., float=... ]` se a leitura foi válida. Se `m.isReadError()` for `true`, imprime uma mensagem conforme o código de erro. |

Tratamento de erro interno:

| `m.getErrorCode()` | Mensagem impressa |
|---|---|
| `INVALID_MANTISSA` | `error while reading mantissa!` |
| `INVALID_EXPONENT` | `error while reading exponent!` |
| `INVALID_READ` | `read error!` |

### `printUint`

```cpp
void printUint(String label, uint16_t n)
```

| Item | Descrição |
|---|---|
| **Retorno** | `void` |
| **Parâmetros** | `label` (`String`): nome da grandeza.<br>`n` (`uint16_t`): valor lido (usado com `getSoftwareReference` e `getHardwareReference`). |
| **Descrição** | Converte `n` para `int16_t` e compara com `INVALID_DATA`. Se for diferente, imprime o valor; se for igual, imprime `read error!`. |

> Essas funções (`uint16_t`) não retornam um `Measure`, então **não há `isReadError()`**. O erro é sinalizado por um valor especial (`INVALID_DATA`) dentro do próprio número, e por isso o teste é feito com a conversão `(int16_t)n`.

---

## Resumo rápido dos tipos de retorno

| Tipo de retorno | Funções | Como obter o valor |
|---|---|---|
| `bool` | `init`, `getModelNumber`, `getSerialNumber` | O `bool` indica sucesso. Nas funções `getModelNumber` e `getSerialNumber`, o dado fica no parâmetro `buffer` (referência). |
| `uint16_t` | `getSoftwareReference`, `getHardwareReference` | O próprio retorno é o valor; erro = `INVALID_DATA` (após conversão para `int16_t`). |
| `Measure` | Todas as demais leituras (energia, tensão, corrente, potência, contadores, THD, etc.) | Verifique `isReadError()` e use `toFloat()` (ou `mantissa()` e `exponent()`). |
| `void` | `setup`, `loop`, `printMeasure`, `printUint` | Não retornam valor. |