# Prompt para o Android Studio Agent

> Cole tudo abaixo da linha no agent. Gere o projeto completo de uma vez, sem pedir confirmações.

---

## 1. Objetivo

Crie um app Android nativo, **simples**, em **Kotlin + Jetpack Compose (Material 3)**, para **controlar e monitorar um elevador de 2 andares** controlado por um ESP32, via **Wi-Fi (HTTP/JSON na rede local)**. O app é só interface: **o ESP32 decide, valida, move o motor e controla o tempo**. O app nunca decide se uma chamada é válida, nunca controla o motor e nunca mantém fila.

Faça **apenas** o que está descrito aqui. Sem banco de dados, login, navegação entre telas, injeção de dependência, bibliotecas de rede ou JSON externas, nem testes instrumentados.

## 2. Configuração do projeto

- Projeto "Empty Activity" (Compose), nome `Elevador`, pacote `br.ufpr.elevador`, linguagem Kotlin.
- `minSdk 26`, `targetSdk`/`compileSdk` na versão estável mais recente disponível no Android Studio.
- Dependências: apenas as do template Compose (Material 3, activity-compose, lifecycle-viewmodel-compose, lifecycle-runtime-compose). Use `HttpURLConnection` + coroutines e `org.json.JSONObject` (já inclusos no Android). Não adicionar Retrofit, OkHttp, Gson etc.
- `AndroidManifest.xml`:
  - `<uses-permission android:name="android.permission.INTERNET"/>`
  - `<uses-permission android:name="android.permission.ACCESS_NETWORK_STATE"/>` (opcional)
  - `android:usesCleartextTraffic="true"` no `<application>` (o ESP32 usa HTTP, não HTTPS).
- Orientação: apenas retrato (`android:screenOrientation="portrait"`) para simplificar.
- Idioma da interface: **português**.
- Arquivos (mantenha poucos): `MainActivity.kt`, `ElevadorViewModel.kt`, `ElevadorApi.kt`, `Modelos.kt`. Tudo em um único pacote.

## 3. Contrato de comunicação com o ESP32 (fixo, implemente exatamente assim)

O ESP32 roda um servidor HTTP na porta **80** (no Wokwi, redirecionada para a porta local **8180**). Todas as respostas são JSON UTF-8.

### 3.1 `GET /estado`
Resposta `200`:
```json
{"estado":"PARADO","andar":1,"destino":0}
```
- `estado` ∈ `"SEM_REFERENCIA"` | `"PARADO"` | `"MOVENDO"`
- `andar`: 1 ou 2 quando `PARADO`; `0` nos demais casos
- `destino`: 1 ou 2 quando `MOVENDO`; `0` nos demais casos

### 3.2 `POST /chamar?andar=N` (N = 1 ou 2; corpo vazio)
Resposta `200` (ou `400` se N inválido), sempre com o estado atualizado:
```json
{"resultado":"ACEITA","estado":"MOVENDO","andar":0,"destino":2}
```
- `resultado` ∈ `"ACEITA"` | `"MESMO_ANDAR"` | `"OCUPADO"` | `"INDISPONIVEL"` | `"INVALIDA"`
- Os campos `estado`, `andar`, `destino` têm o mesmo significado de `/estado`.

Mapeamento de `resultado` para mensagem ao usuário (RF06):
| resultado | Mensagem exibida | Tipo |
|---|---|---|
| ACEITA | "Chamada aceita: indo para o andar N" | sucesso |
| MESMO_ANDAR | "O elevador já está no andar N" | informativa |
| OCUPADO | "Chamada recusada: elevador em movimento" | recusa |
| INDISPONIVEL | "Chamada recusada: elevador sem posição de referência" | recusa |
| INVALIDA | "Chamada recusada: andar inválido" | recusa |

Qualquer resposta com `resultado` desconhecido, HTTP diferente de 200/400, JSON inválido ou campo ausente: tratar como **falha de comunicação** (seção 5), nunca como chamada aceita.

## 4. Interface (tela única)

Estrutura vertical, `Scaffold` com `TopAppBar` ("Elevador"):

1. **Campo de endereço** (`OutlinedTextField`) com `host:porta` e botão **"Conectar"**.
   - Valor padrão: `10.0.2.2:8180` (emulador Android falando com o Wokwi no PC).
   - Persistir o último valor em `SharedPreferences` (única persistência permitida).
   - Dica de texto abaixo: "Wokwi + emulador: 10.0.2.2:8180 • ESP32 real: IP do ESP32 (ex.: 192.168.0.50:80)".
   - Ao tocar "Conectar": salvar, reiniciar o monitoramento com o novo endereço (a sessão anterior é cancelada).
2. **Indicador de conexão** (RF01/RF09): chip/linha colorida:
   - "Conectando..." (cinza) no início,
   - "Conectado" (verde),
   - "Conexão perdida" (vermelho).
3. **Cartão de estado** (RF03/RF04), texto grande:
   - `PARADO`: "Parado no andar N".
   - `MOVENDO` com destino 2: "Subindo para o andar 2"; destino 1: "Descendo para o andar 1". **Nunca** mostrar "chegou" ou o andar como atual enquanto estiver em movimento.
   - `SEM_REFERENCIA`: "Aguardando referência: posicione a cabine no andar 1 e pressione o botão físico Chamar 1".
   - Sem conexão: mostrar "Estado desconhecido" (não exibir o último estado como se fosse atual); pode exibir em texto pequeno "Último estado conhecido: ..." em cinza.
4. **Representação visual simples dos 2 andares** (RF07): duas linhas/caixas empilhadas ("Andar 2" em cima, "Andar 1" embaixo); a do andar atual fica destacada (cor primária) **somente quando PARADO e conectado**; em movimento, nenhuma fica destacada e mostra-se uma seta ↑ ou ↓ entre elas. Reproduz a regra dos LEDs (só o andar atual aceso, ambos apagados em movimento).
5. **Dois botões grandes**: "Chamar andar 1" e "Chamar andar 2" (RF02).
   - Ficam **desabilitados** quando não há conexão confirmada. Não bloquear por outros motivos: a decisão (aceitar/recusar, ocupado, mesmo andar) é sempre do ESP32 e o app deve exibir a resposta (para que o professor veja a recusa "ocupado" em movimento). Evitar apenas duplo toque concorrente: enquanto uma requisição de chamada estiver em andamento, ignorar novos toques.
6. **Área de resultado da última chamada** (RF06): texto com a mensagem da tabela da seção 3.2, colorido (sucesso verde, informativa azul/cinza, recusa vermelho). Mantida até a próxima chamada ou até 5 s, o que ocorrer primeiro (um `LaunchedEffect`/timestamp simples).
7. Se houver falha ao enviar a chamada (timeout/erro de rede): mensagem "Falha ao enviar chamada: sem conexão. Nada foi enviado/confirmado." **Não reenviar automaticamente.**

Sem textos em inglês na UI. Sem animações complexas.

## 5. Comportamento de rede e estado (ViewModel)

`ElevadorViewModel` (`AndroidViewModel` ou `ViewModel` com `Application`/prefs injetados manualmente) expõe um único `StateFlow<UiState>`:

```kotlin
data class UiState(
    val endereco: String,
    val conexao: Conexao,            // CONECTANDO, CONECTADO, PERDIDA
    val estado: EstadoElevador?,     // null enquanto desconhecido
    val ultimoEstado: EstadoElevador?, // último válido, só para exibição secundária
    val resultadoChamada: ResultadoUi?, // mensagem + tipo + instante
    val enviandoChamada: Boolean
)
data class EstadoElevador(val estado: String, val andar: Int, val destino: Int)
```

Regras:
- **Polling automático (RF05):** corrotina em `viewModelScope` que faz `GET /estado` a cada **1 s** (intervalo após o término da requisição anterior, nunca requisições concorrentes de polling). Timeouts: conexão 1500 ms, leitura 1500 ms. Todo I/O em `Dispatchers.IO`.
- **Perda de conexão (RF09):** após **2 falhas consecutivas** do polling, `conexao = PERDIDA`, `estado = null`. O polling **continua** tentando a cada 1 s.
- **Reconexão (RF10):** na primeira resposta válida após `PERDIDA` (ou `CONECTANDO`), `conexao = CONECTADO` e o estado vem **da resposta de `/estado`** (consulta de estado). **Jamais** reenviar chamadas antigas; não existe fila de chamadas no app.
- Ao abrir o app / tocar "Conectar": estado inicial `CONECTANDO`, primeira consulta imediata (RF "ao conectar, mostra o estado atual").
- **Ciclo de vida:** o polling só roda com o app visível: use `repeatOnLifecycle(Lifecycle.State.STARTED)` (via `collectAsStateWithLifecycle` e um `LaunchedEffect` que inicia/para o polling) ou `onStart/onStop` equivalentes. Ao voltar para o primeiro plano, consultar imediatamente o estado.
- **Chamada:** `POST /chamar?andar=N` com timeout 2000 ms. Ao receber resposta válida: atualizar `resultadoChamada` com a mensagem e **também** atualizar `estado` com o estado da resposta (sem esperar o próximo polling). Em falha: mensagem do item 7 da seção 4 e contar como falha de comunicação para o limiar de perda de conexão.
- A mesma resposta de estado só é aceita se `estado` ∈ valores válidos e coerente (PARADO ⇒ andar 1/2; MOVENDO ⇒ destino 1/2); caso contrário, tratar como falha.
- O app **não** calcula tempos, **não** simula movimento, **não** infere chegada. O que a tela mostra é exatamente o último estado recebido do ESP32.
- O movimento iniciado pelos botões físicos (RF08) aparece naturalmente pelo polling; não há tratamento especial.

## 6. `ElevadorApi.kt`

- `object ElevadorApi` com `suspend fun estado(base: String): EstadoElevador` e `suspend fun chamar(base: String, andar: Int): RespostaChamada`.
- `base` é `host:porta` digitado; montar URL `http://$base/estado` e `http://$base/chamar?andar=$andar` (aceitar entrada com ou sem prefixo `http://`; remover espaços e barra final).
- `HttpURLConnection`, `requestMethod` GET/POST, `doOutput=false`, fechar `disconnect()` em `finally`. Ler `errorStream` quando o código for 400 para obter o JSON.
- Parse com `JSONObject`; lançar exceção em qualquer inconsistência (o ViewModel trata como falha).

## 7. Qualidade esperada

- Compila e executa sem erros/avisos relevantes no Android Studio atual (Gradle Kotlin DSL, versões do template).
- Sem `Thread.sleep` na UI; sem requisições na main thread.
- Rotação não necessária (retrato fixo); estado sobrevive em `ViewModel`.
- Comentários só onde necessário. Nomes em português coerentes com o domínio (`chamar`, `andar`, `destino`).
- Ao final, escreva um resumo curto dos arquivos criados e como rodar (emulador e aparelho real).

## 8. Contexto (não implementar no app; só para você entender o sistema)

- Trabalho 2: elevador de 2 andares (ESP32, driver A4988 + motor de passo, OLED, 1 LED por andar, 1 botão físico por andar), sem fila; só é chamado parado.
- Trabalho 3 (este app) requisitos RF01–RF10: conectar por Wi-Fi; chamar cada andar; mostrar andar atual quando parado; mostrar destino (subindo/descendo) em movimento sem indicar chegada antecipada; atualizar automaticamente; informar chamada aceita/recusada; app, OLED e LEDs sincronizados; refletir movimento dos botões físicos; informar perda de conexão; consultar estado após reconexão.
- Regras do ESP32: chamada ao andar atual = resposta informativa sem movimento; chamada em movimento = recusada como "ocupado", sem fila; chamada local ou remota usam a mesma lógica; perda de Wi-Fi não interrompe o controle local nem deixa o motor ligado; o app não reenvia chamadas antigas nem controla o motor.
- Firmware (será adaptado depois para expor o contrato da seção 3, reaproveitando `chamarAndar()` e `ResultadoChamada` do `Embarcados.ino`): mapeamento `ACEITA/MESMO_ANDAR/OCUPADO/INDISPONIVEL/INVALIDA` ↔ `resultado`; `POSICAO_DESCONHECIDA/PARADO/MOVENDO` ↔ `SEM_REFERENCIA/PARADO/MOVENDO`.
