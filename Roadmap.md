# Roadmap — elevador de dois andares

1. **Definir a montagem:** usar ESP32, motor de passo bipolar com driver A4988 (pontes H), dois botões de chamada, dois sensores de fim de curso, dois LEDs com resistores e OLED I2C. Escolher motor, fonte, tração e retenção mecânica compatíveis com a cabine e a carga.
2. **Simular o controle:** montar o circuito no Wokwi; usar interruptores para representar os sensores. Confirmar a posição por sensor, aceitar chamadas apenas parado e parar no destino ou por tempo limite.
3. **Testar os cenários:** verificar partida com posição desconhecida, chamadas para ambos os andares e para o andar atual, chamada mantida durante a chegada, sensores contraditórios e falha de chegada. Conferir OLED, LEDs e sentido do motor.
4. **Construir e integrar:** fazer estrutura autossustentável com dois andares e cabine para boneco de até 8 cm e aproximadamente 5 g. Instalar fins de curso, tração e proteção contra queda; ajustar sentido, velocidade e tempo limite.
5. **Validar o protótipo físico:** dimensionar e testar fonte, corrente do driver, torque, retenção da cabine e curso com carga. Verificar repetibilidade, falhas e funcionamento completo antes da apresentação.
6. **Preparar o trabalho 3:** reaproveitar a mesma função de chamada e o estado do controlador para os botões e futuros comandos Wi-Fi. Depois, implementar app, conexão, atualizações, respostas de aceitação/recusa e consulta após reconexão, sem reenviar chamadas antigas.
7. **Limpar dependências:** após concluir toda a implementação e os testes, verificar e remover somente instalações e arquivos usados exclusivamente neste projeto:
   - Arduino CLI 1.6.0 e plataforma ESP32 2.0.17, incluindo compiladores, ferramentas de gravação e depuração e ferramentas auxiliares instaladas com eles.
   - Biblioteca U8g2 2.36.19, mantendo-a enquanto o projeto precisar ser compilado.
   - Wokwi CLI 0.29.1 e compilador Zig (`ziglang` 0.17.1), usados na validação.
   - Acrescentar à lista eventuais dependências instaladas nas próximas etapas.

   As cópias temporárias usadas nas validações anteriores já foram removidas. Antes de qualquer limpeza adicional, verificar o que ainda existe e evitar remover dependências ou caches compartilhados com outros projetos.

## Uso da simulação

- Crie um projeto ESP32 no Wokwi, copie `diagram.json` e `sketch.ino` e adicione a biblioteca **U8g2** pelo Library Manager.
- Os interruptores `Sensor 1` e `Sensor 2` representam sensores acionados quando ligados à esquerda. Inicie com apenas o sensor do andar da cabine acionado. Durante uma viagem, desative o sensor de origem e acione o de destino; os botões `Chamar 1` e `Chamar 2` solicitam os andares.
- Exemplo: começando no andar 1, clique em `Chamar 2`, mova `Sensor 1` para a direita e depois `Sensor 2` para a esquerda, antes do limite de 20 segundos. Para descer, inverta o procedimento. Não acione os dois sensores simultaneamente.
- Se houver falha, o movimento fica bloqueado: corrija a causa, posicione a cabine em um andar, acione somente o sensor correspondente e reinicie o ESP32. O monitor serial informa chamadas aceitas ou recusadas e falhas.
- O motor só representa a tração: o Wokwi não movimenta a cabine nem aciona os sensores automaticamente. Os valores de velocidade e tempo limite são exemplos; não comprovam torque, frenagem, precisão ou segurança reais.
- Na protoboard, os trilhos vermelho e azul distribuem respectivamente 3,3 V e GND da lógica. Confira a continuidade dos trilhos na protoboard real e a corrente admissível antes de passar os fios do motor por ela.
- O A4988 é desabilitado quando parado ou em falha, inclusive na inicialização com o resistor de pull-up em ENABLE: não há torque de retenção. Na montagem real, instale uma solução mecânica contra queda; não dependa do software.
- Os sensores do exemplo são normalmente abertos e não detectam fio rompido. No hardware, use fins de curso normalmente fechados ou outra solução apropriada e adapte o firmware. Nunca alimente o motor pelo ESP32: o VMOT não é simulado nem alimentado no diagrama; no circuito real, use fonte externa compatível com o A4988 (8–35 V), capacitor junto ao VMOT, aterramento comum e ajuste de corrente. Mantenha o motor conectado antes de energizar o driver.
