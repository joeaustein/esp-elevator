# Manual de Teste: App + Elevador

## 0. Pré-requisitos
- Firmware do ESP32 adaptado ao contrato HTTP da seção 3 do [PromptApk.md](PromptApk.md) (`GET /estado`, `POST /chamar?andar=N`), com Wi-Fi.
- App compilado no Android Studio.
- Cenário A (simulação): Wokwi (rede `Wokwi-GUEST`, porta 80 do ESP32 encaminhada para `localhost:8180`; requer Wokwi com Private Gateway/CLI ou plano que permita) + emulador Android. Endereço no app: `10.0.2.2:8180`.
- Cenário B (real): ESP32 e celular na **mesma rede Wi-Fi** (sem isolamento de clientes; roteador do celular/hotspot serve). Endereço: IP mostrado na serial do ESP32 (porta 80).
- Hardware calibrado: `POSICAO_ANDAR_2`, `SENTIDO_SUBIDA`, `INTERVALO_PASSO_US` ajustados; proteção mecânica contra queda; VMOT com fonte externa e GND comum.
- Teste rápido sem app (validação do firmware): `curl http://IP/estado` e `curl -X POST "http://IP/chamar?andar=2"`.

Marque cada item: ✅ passou / ❌ falhou (anote o motivo).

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
| 2.5 | Com conexão, desligar Wi-Fi do celular (ou o ESP32) | Em até ~3-4 s "Conexão perdida" (RF09); estado não exibido como atual; botões desabilitados |
| 2.6 | Religar Wi-Fi/ESP32 | O app volta a "Conectado" sozinho e mostra o estado **atual consultado** (RF10); **nenhuma chamada antiga é reenviada** (o elevador não se move ao reconectar) |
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
| 5.4 | Comando inválido: `curl -X POST "http://IP/chamar?andar=3"` | Resultado INVALIDA (HTTP 400); elevador não se move |
| 5.5 | `curl "http://IP/estado"` em cada situação | JSON coerente com OLED/LEDs/app |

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
- [ ] Todos os testes 1–6 aprovados em ordem, no ambiente final (rede da sala; levar roteador/hotspot próprio e IP fixo/anotado)
- [ ] App instalado (APK) e endereço correto previamente salvo
- [ ] Firmware final gravado; serial desconectada não é necessária
- [ ] Alimentação do motor (VMOT) e do ESP32 estáveis; cabos fixados; reserva de cabos/fonte
- [ ] Ensaio completo realizado antes da apresentação (sem correções ao vivo)
