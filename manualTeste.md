# Manual de Teste: ESP32 real + App

## 0. Preparação

- Tenha o app instalado no celular, o Arduino CLI, a plataforma `esp32:esp32` e a biblioteca U8g2 instalados. As versões usadas no projeto constam no [Roadmap.md](Roadmap.md).
- Com as fontes desligadas, confira a montagem conforme [diagram.json](diagram.json): OLED, botões, LEDs, A4988 e motor. O VMOT precisa de fonte externa compatível com o driver, capacitor junto ao VMOT e GND comum com o ESP32; ajuste a corrente do driver. Não alimente o motor pelo ESP32 nem conecte/desconecte o motor com o driver energizado.
- Instale proteção mecânica contra queda: o motor é desenergizado quando parado e não oferece torque de retenção. Inicie os testes sem carga, com o percurso livre e um meio de desligar a alimentação em caso de falha.
- Calibre `POSICAO_ANDAR_2`, `SENTIDO_SUBIDA` e `INTERVALO_PASSO_US` em [Embarcados.ino](Embarcados.ino). O firmware conta passos e **não mede a posição**: perda de passos ou movimento com o motor desligado podem invalidar a indicação.
- Use uma rede Wi-Fi **2,4 GHz** acessível pelo ESP32, celular e computador, sem isolamento entre clientes. O celular com o app deve estar na mesma rede.

### 0.1 Configurar, compilar e gravar

1. Em [Embarcados.ino](Embarcados.ino), ajuste `WIFI_SSID` e `WIFI_SENHA` para a rede real. Não compartilhe nem envie essas credenciais ao repositório. Para voltar ao Wokwi, restaure `Wokwi-GUEST` e senha vazia e recompile.
2. Conecte o ESP32 ao computador por um cabo USB de dados. No PowerShell, na pasta do projeto, identifique a porta COM:

   ```powershell
   arduino-cli board list
   ```

   Se necessário, confira a porta no Gerenciador de Dispositivos do Windows. A placa pode aparecer como desconhecida.
3. Compile e grave, substituindo `COM3` pela porta identificada. O FQBN abaixo é para ESP32 Dev Module; use o modelo correto se sua placa for diferente.

   ```powershell
   arduino-cli compile --clean --fqbn esp32:esp32:esp32 --output-dir build .
   arduino-cli upload --fqbn esp32:esp32:esp32 --port COM3 --input-dir build .
   ```

   Só execute a gravação se a compilação tiver terminado sem erros. Se a gravação não conectar, confira cabo, porta e driver USB; algumas placas exigem manter **BOOT** pressionado enquanto a gravação inicia. Feche outros monitores seriais antes de gravar.

### 0.2 Obter o IP e verificar a conexão

1. Abra o monitor serial na mesma porta:

   ```powershell
   arduino-cli monitor -p COM3 -c baudrate=115200
   ```

2. Após a conexão Wi-Fi, procure `Servidor HTTP em http://192.168.1.42`. O endereço é apenas um exemplo: anote o IP realmente exibido. Se perdeu a mensagem inicial, pressione **EN/RESET** e aguarde; após qualquer reinício, a posição volta a ser desconhecida e é necessário posicionar a cabine no andar 1 e confirmar com o botão físico **Chamar 1**.
3. Informe no app o IP exibido com a porta 80, por exemplo `192.168.1.42:80`. No computador conectado à mesma rede, teste, substituindo o IP de exemplo:

   ```powershell
   curl.exe http://192.168.1.42/estado
   curl.exe -i -X POST "http://192.168.1.42/chamar?andar=3"
   ```

   O primeiro retorna JSON com estado, andar e destino; o segundo retorna HTTP 400 e `INVALIDA`, sem movimento. Feche o monitor com **Ctrl+C** quando necessário.
4. Se o IP não aparecer, confira alimentação, serial a 115200, SSID, senha e rede 2,4 GHz. Se o IP aparecer, mas o app ou `curl` não conectar, confira a rede, o endereço e o isolamento de clientes. Se não houver mensagem de servidor, examine também as mensagens de inicialização e o OLED.

**Simulação opcional:** use `Wokwi-GUEST`, inicie **Wokwi: Start Simulator** no VS Code e mantenha a aba visível. Com o encaminhamento configurado em [wokwi.toml](wokwi.toml), teste `curl.exe http://localhost:8180/estado`; no emulador Android use `10.0.2.2:8180`. A simulação não comprova resistência, torque, alinhamento ou segurança físicos.

Marque cada item: ✅ passou / ❌ falhou (anote o motivo). Os tempos abaixo são metas do app previstas em [PromptApk.md](PromptApk.md), não limites explicitados nas especificações.

## 1. Hardware isolado (Trabalho 2, sem app)
| # | Teste | Esperado |
|---|---|---|
| 1.1 | Ligar o ESP32 | OLED e serial pedem "Posicione no andar 1 / Confirme: Chamar 1"; LEDs apagados; motor parado |
| 1.2 | Com cabine fora de referência, apertar Chamar 2 | Recusada (confirme a referência); sem movimento |
| 1.3 | Posicionar cabine no andar 1 e apertar Chamar 1 | "Referência confirmada"; LED 1 aceso; OLED "Parado no andar 1" |
| 1.4 | Chamar 2 | Sobe; ambos LEDs apagados; OLED "Subindo para andar 2"; ao chegar para, LED 2 aceso, OLED "Parado no andar 2", motor desenergizado |
| 1.5 | Chamar 1 | Desce com o mesmo comportamento; chega no andar 1 |
| 1.6 | Chamar o andar atual | Sem movimento (informativo) |
| 1.7 | Apertar o outro botão durante movimento | Recusada (ocupado); movimento continua; sem fila (não vai ao andar depois) |
| 1.8 | Boneco de Lego (~5 g, até 8 cm) na cabine, repetir 1.4 e 1.5 pelo menos 10 vezes | Posição final correta em todas; sem queda/deformação; sem perda de passos visível |
| 1.9 | Cabine para exatamente no nível do andar (ambos) | Alinhamento aceitável; se não, recalibrar `POSICAO_ANDAR_*` |

## 2. Conexão (RF01, RF05, RF09, RF10)
| # | Teste | Esperado |
|---|---|---|
| 2.1 | Abrir o app, informar endereço, tocar Conectar | "Conectando..." e logo "Conectado"; estado atual do elevador exibido (RF01/RF03) |
| 2.2 | Aguardar parado | Andar atual mostrado e destacado; atualização automática ~1 s sem ação do usuário (RF05) |
| 2.3 | Endereço errado, Conectar | Após ~3 s "Conexão perdida"; "Estado desconhecido"; botões de chamada desabilitados |
| 2.4 | Corrigir endereço e Conectar | "Conectado" com estado atual |
| 2.5 | Com conexão, desligar Wi-Fi do celular | Em até ~3-4 s "Conexão perdida" (RF09); estado não exibido como atual; botões desabilitados |
| 2.6 | Religar Wi-Fi do celular | O app volta a "Conectado" sozinho e mostra o estado **atual consultado** (RF10); **nenhuma chamada antiga é reenviada** (o elevador não se move ao reconectar) |
| 2.7 | Ver tela no primeiro plano → Home → voltar | Ao voltar, consulta imediata e estado correto |

## 3. Chamadas pelo app (RF02, RF04, RF06)
Elevador parado no andar 1, app conectado.
| # | Teste | Esperado |
|---|---|---|
| 3.1 | Tocar "Chamar andar 1" | "O elevador já está no andar 1"; sem movimento |
| 3.2 | Tocar "Chamar andar 2" | "Chamada aceita: indo para o andar 2"; app mostra "Subindo para o andar 2" com seta ↑; **não** mostra "andar 2" como atual antes da chegada (RF04) |
| 3.3 | Durante a subida, tocar "Chamar andar 1" e "Chamar andar 2" | "Chamada recusada: elevador em movimento"; elevador continua; sem fila |
| 3.4 | Ao chegar | App: "Parado no andar 2"; andar 2 destacado; OLED e LED 2 concordam (RF07) |
| 3.5 | Tocar "Chamar andar 2" | Informativa "já está no andar 2" |
| 3.6 | Tocar "Chamar andar 1" | Aceita; "Descendo para o andar 1"; chega; app, OLED e LED 1 concordam |
| 3.7 | Mensagem de resultado | Some após ~5 s ou ao próximo toque |
| 3.8 | Toques repetidos rápidos em "Chamar 2" parado no andar 1 | Apenas um movimento; demais respostas coerentes (ocupado); nunca fila |
| 3.9 | Estado `SEM_REFERENCIA` (reiniciar ESP32) | App mostra "Aguardando referência..."; "Chamar andar 2" retorna recusa "sem posição de referência"; confirmar com botão físico Chamar 1 e app passa a "Parado no andar 1" |

## 4. Botões físicos refletidos no app (RF08)
| # | Teste | Esperado |
|---|---|---|
| 4.1 | Parado no andar 1, apertar o botão físico Chamar 2 | Em ≤ ~1 s o app mostra "Subindo para o andar 2"; ao chegar "Parado no andar 2" |
| 4.2 | Durante o movimento, tocar chamada no app | Recusa por ocupado |
| 4.3 | Durante movimento pedido pelo app, apertar botão físico | Recusado (serial mostra ocupado); sem fila |

## 5. Falhas durante movimento (controle local e segurança)
| # | Teste | Esperado |
|---|---|---|
| 5.1 | Iniciar subida pelo app e desligar o Wi-Fi do celular | Elevador **completa** o movimento, para e desenergiza o motor; OLED/LEDs corretos |
| 5.2 | Com Wi-Fi do roteador fora, usar botões físicos | Funcionam normalmente (controle local) |
| 5.3 | Fechar o app durante o movimento | Elevador completa o movimento normalmente; ao reabrir mostra o estado atual |
| 5.4 | Comando inválido: `curl.exe -i -X POST "http://IP/chamar?andar=3"` (trocar `IP` pelo endereço real) | Resultado INVALIDA (HTTP 400); elevador não se move |
| 5.5 | `curl.exe "http://IP/estado"` em cada situação | JSON coerente com OLED/LEDs/app |

## 6. Sincronização (RF07), conferir em cada parada e movimento
| Situação | App | OLED | LEDs |
|---|---|---|---|
| Parado no andar 1 | Parado no andar 1 | Parado no andar 1 | só LED 1 |
| Parado no andar 2 | Parado no andar 2 | Parado no andar 2 | só LED 2 |
| Subindo | Subindo para o andar 2 | Subindo para andar 2 | ambos apagados |
| Descendo | Descendo para o andar 1 | Descendo para andar 1 | ambos apagados |
| Sem referência | Aguardando referência | Posicione no andar 1 | ambos apagados |

## 7. Checklist final de apresentação
- [ ] Estrutura autossustentável, 2 andares definidos, sem queda/deformação
- [ ] Boneco de Lego transportado com confiabilidade (10 ciclos completos sem erro)
- [ ] OLED + LEDs sempre sincronizados com o app
- [ ] Todos os testes 1–6 aprovados em ordem, no ambiente final (rede da sala; levar roteador/hotspot próprio e confirmar IP)
- [ ] App instalado (APK) e endereço correto previamente salvo
- [ ] Firmware final gravado; serial desconectada não é necessária
- [ ] Alimentação do motor (VMOT) e do ESP32 estáveis; cabos fixados; reserva de cabos/fonte
- [ ] Ensaio completo realizado antes da apresentação (sem correções ao vivo)
