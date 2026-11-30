# Roadmap — elevador de dois andares

1. **Definir a montagem:** usar ESP32, motor de passo bipolar com driver A4988 (pontes H), dois botões de chamada, dois LEDs com resistores, OLED I2C e protoboard. Escolher motor, fonte, tração e retenção mecânica compatíveis com a cabine e a carga.
2. **Simplificar o controle:** remover do diagrama os dois sensores simulados e, do firmware, a lógica específica deles. Contar os pulsos enviados ao motor até um número configurável de passos entre andares; aceitar chamadas apenas parado e manter OLED e LEDs coerentes com o estado.
3. **Testar os cenários:** verificar a referência inicial, subida e descida, chamada para o andar atual, chamada durante movimento e reinício. Confirmar o número de passos, o sentido do motor e as indicações no OLED e nos LEDs.
4. **Construir e integrar:** fazer estrutura autossustentável com dois andares e cabine para boneco de até 8 cm e aproximadamente 5 g. Instalar tração e proteção contra queda; calibrar os passos entre andares, o sentido e a velocidade.
5. **Validar o protótipo físico:** dimensionar e testar fonte, corrente do driver, torque, retenção da cabine e curso com carga. Verificar repetibilidade e funcionamento completo antes da apresentação; se a precisão não for suficiente, reavaliar a necessidade de sensores.
6. **Preparar o trabalho 3:** reaproveitar a mesma função de chamada e o estado do controlador para os botões e futuros comandos Wi-Fi. Depois, implementar app, conexão, atualizações, respostas de aceitação/recusa e consulta após reconexão, sem reenviar chamadas antigas.
7. **Limpar dependências:** após concluir toda a implementação e os testes, verificar e remover somente instalações e arquivos usados exclusivamente neste projeto:
   - Arduino CLI 1.6.0 e plataforma ESP32 2.0.17, incluindo compiladores, ferramentas de gravação e depuração e ferramentas auxiliares instaladas com eles.
   - Biblioteca U8g2 2.36.19, mantendo-a enquanto o projeto precisar ser compilado.
   - Wokwi CLI 0.29.1 e compilador Zig (`ziglang` 0.17.1), usados na validação.
   - Acrescentar à lista eventuais dependências instaladas nas próximas etapas.

   As cópias temporárias usadas nas validações anteriores já foram removidas. Antes de qualquer limpeza adicional, verificar o que ainda existe e evitar remover dependências ou caches compartilhados com outros projetos.

## Posição e limites da solução proposta

- Antes de ligar ou após reiniciar, posicionar manualmente a cabine no andar 1 e confirmar essa referência usando um dos botões existentes. O sistema não consegue verificar essa posição sozinho.
- A contagem de passos estima a posição: perda de passos, deslizamento, variação no enrolamento do fio ou movimento da cabine com o motor desligado podem causar erro. O OLED e os LEDs refletem essa estimativa, não uma medição. A precisão e a confiabilidade exigidas pela especificação dependem de testes físicos.
- A revisão identificou os sensores de andar como componentes adicionais, não exigidos expressamente. Os demais componentes do diagrama atendem aos requisitos ou dão suporte à montagem: a protoboard foi solicitada, e os resistores e a alimentação adequada são necessários ao circuito. Preservar a lógica simples de chamadas e a possibilidade de compartilhá-la com o futuro app.

## Uso da simulação atual

- Crie um projeto ESP32 no Wokwi, copie `diagram.json` e `sketch.ino` e adicione a biblioteca **U8g2** pelo Library Manager.
- **Até a etapa 2 ser implementada**, o diagrama e o firmware ainda usam os sensores simulados; as instruções a seguir correspondem à versão atual.
- Os interruptores `Sensor 1` e `Sensor 2` representam sensores acionados quando ligados à esquerda. Inicie com apenas o sensor do andar da cabine acionado. Durante uma viagem, desative o sensor de origem e acione o de destino; os botões `Chamar 1` e `Chamar 2` solicitam os andares.
- Exemplo: começando no andar 1, clique em `Chamar 2`, mova `Sensor 1` para a direita e depois `Sensor 2` para a esquerda, antes do limite de 20 segundos. Para descer, inverta o procedimento. Não acione os dois sensores simultaneamente.
- Se houver falha, o movimento fica bloqueado: corrija a causa, posicione a cabine em um andar, acione somente o sensor correspondente e reinicie o ESP32. O monitor serial informa chamadas aceitas ou recusadas e falhas.
- O motor só representa a tração: o Wokwi não movimenta a cabine nem aciona os sensores automaticamente. Os valores de velocidade e tempo limite da versão atual são exemplos; não comprovam torque, frenagem, precisão ou segurança reais.
- Na protoboard, os trilhos vermelho e azul distribuem respectivamente 3,3 V e GND da lógica. Confira a continuidade dos trilhos na protoboard real e a corrente admissível antes de passar os fios do motor por ela.
- O A4988 é desabilitado quando parado ou em falha, inclusive na inicialização com o resistor de pull-up em ENABLE: não há torque de retenção. Na montagem real, instale uma solução mecânica contra queda; não dependa do software.
- Nunca alimente o motor pelo ESP32: o VMOT não é simulado nem alimentado no diagrama; no circuito real, use fonte externa compatível com o A4988 (8–35 V), capacitor junto ao VMOT, aterramento comum e ajuste de corrente. Mantenha o motor conectado antes de energizar o driver.
