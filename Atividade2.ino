// Biblioteca para controlar display LCD
#include <LiquidCrystal.h>

// Pinos do LCD (RS, E, D4, D5, D6, D7)
const int rs = 8, e = 9, d4 = 10, d5 = 11, d6 = 12, d7 = 13;
LiquidCrystal lcd(rs, e, d4, d5, d6, d7);

// Pinos do joystick (e botão integrado) e do buzzer
const int pinJoystickX = A0;     // Eixo X do joystick (analógico)
const int pinJoystickY = A1;     // Eixo Y do joystick (analógico)
const int pinJoystickButton = 2; // Botão do joystick (digital)
const int pinBuzzer = 4;         // Buzzer (para tocar o alarme)

// Estados principais da máquina de estados
enum EstadoPrincipal{
  ESPERA,
  AJUSTA_HORA,
  AJUSTA_ALARME,
  TOCANDO
};
EstadoPrincipal estadoAtual = ESPERA; // Estado inicial

// Estrutura simples para armazenar horas, minutos e segundos
struct Tempo{
  int horas;
  int minutos;
  int segundos;
} horarioAtual = {0, 0, 0}, horarioAlarme = {0, 0, 0};

// Variáveis para controle do tempo baseado em millis()
unsigned long ultimoTempo = 0;        // último registro de tempo (ms)
const unsigned long intervalo = 1000; // intervalos de 1 segundo para atualizar relógio

// Debounce / controle de repetição do joystick
bool joystickPressionado = false;           // estado do botão (para detectar borda)
const unsigned long debounceJoystick = 200; // tempo mínimo entre movimentos aceitos (ms)
unsigned long ultimoMovJoystick = 0;        // último movimento válido registrado

// Estado do buzzer (pode ser usado para lógica adicional)
bool estadoBuzzer = false;

// Atualiza a hora interna a cada segundo usando millis() (sem bloquear)
void atualizaHora(){
  unsigned long tempoAtual = millis();
  // Se passou o intervalo de 1 segundo desde a última atualização
  if (tempoAtual - ultimoTempo >= intervalo){
    ultimoTempo = tempoAtual;
    horarioAtual.segundos++;
    // Rola segundos, minutos e horas corretamente
    if (horarioAtual.segundos >= 60){
      horarioAtual.segundos = 0;
      horarioAtual.minutos++;
      if (horarioAtual.minutos >= 60){
        horarioAtual.minutos = 0;
        horarioAtual.horas++;
        if (horarioAtual.horas >= 24){
          horarioAtual.horas = 0;
        }
      }
    }
  }
}

// Mostra um tempo formatado no LCD na linha especificada.
// Parâmetros: info (texto antes do tempo), tempo (struct Tempo) e linha (0 ou 1 para displays 16x2)
void relogio(const char *info, Tempo tempo, int linha){
  lcd.setCursor(0, linha);
  lcd.print(info);
  // Adiciona zero à esquerda quando necessário (formato HH:MM:SS)
  lcd.print(tempo.horas < 10 ? "0" : "");
  lcd.print(tempo.horas);
  lcd.print(":");
  lcd.print(tempo.minutos < 10 ? "0" : "");
  lcd.print(tempo.minutos);
  lcd.print(":");
  lcd.print(tempo.segundos < 10 ? "0" : "");
  lcd.print(tempo.segundos);
}

// Verifica se o horário atual coincide com o horário do alarme.
// Se houver coincidência exata (HH:MM:SS), mudamos para o estado TOCANDO.
void verificaAlarme(){
  if (horarioAtual.horas == horarioAlarme.horas && horarioAtual.minutos == horarioAlarme.minutos 
      && horarioAtual.segundos == horarioAlarme.segundos){
    estadoAtual = TOCANDO;
  }
}

// Lê o joystick (e seu botão) e altera o estado/valores conforme ações do usuário.
// - Pressionar o botão muda entre os modos: ESPERA -> AJUSTA_HORA -> AJUSTA_ALARME -> ESPERA
// - Movimentos do joystick (eixo X) ajustam horas; eixo Y ajusta minutos quando em modo de ajuste
void leituraJoystick(){
  int xValor = analogRead(pinJoystickX);
  int yValor = analogRead(pinJoystickY);
  bool botaoPressionado = digitalRead(pinJoystickButton) == LOW; // pullup: LOW = pressionado
  unsigned long tempoAtual = millis();

  // Detecta borda de pressão do botão (apenas quando antes não estava pressionado)
  if (botaoPressionado && !joystickPressionado){
    joystickPressionado = true;
    // Ciclo simples de estados
    if (estadoAtual == ESPERA){
      estadoAtual = AJUSTA_HORA;
    }else if (estadoAtual == AJUSTA_HORA){
      estadoAtual = AJUSTA_ALARME;
    }else if (estadoAtual == AJUSTA_ALARME){
      estadoAtual = ESPERA;
    }else if (estadoAtual == TOCANDO){
      // Se o alarme estiver tocando, um botão deve parar o som e voltar para ESPERA
      estadoAtual = ESPERA;
      digitalWrite(pinBuzzer, LOW);
      estadoBuzzer = false;
    }
  }
  else if (!botaoPressionado){
    // Reseta a sinalização quando o botão for solto
    joystickPressionado = false;
  }

  // Ajuste de hora/alarme via joystick (com debounce simples)
  if (estadoAtual == AJUSTA_HORA || estadoAtual == AJUSTA_ALARME){
    Tempo *ajusteTempo = (estadoAtual == AJUSTA_HORA) ? &horarioAtual : &horarioAlarme;
    if (tempoAtual - ultimoMovJoystick >= debounceJoystick){
      // Movimento para a esquerda (x < 400): decrementa hora com wrap-around
      if (xValor < 400){
        ajusteTempo->horas = (ajusteTempo->horas + 23) % 24; // -1 com wrap
        ultimoMovJoystick = tempoAtual;
      }else if (xValor > 600){
        // Movimento para a direita (x > 600): incrementa hora
        ajusteTempo->horas = (ajusteTempo->horas + 1) % 24;
        ultimoMovJoystick = tempoAtual;
      }

      // Movimento para cima/baixo no eixo Y ajusta minutos
      if (yValor < 400){
        ajusteTempo->minutos = (ajusteTempo->minutos + 59) % 60; // -1 com wrap
        ultimoMovJoystick = tempoAtual;
      }else if (yValor > 600){
        ajusteTempo->minutos = (ajusteTempo->minutos + 1) % 60; // +1 com wrap
        ultimoMovJoystick = tempoAtual;
      }
    }
  }
}

// Toca o alarme no buzzer. Aqui usamos tone() para gerar uma frequência.
// Nota: em versões posteriores poderíamos alternar padrões sonoros, etc.
void tocaAlarme(){
  digitalWrite(pinBuzzer, HIGH);
  tone(pinBuzzer, 100); // 100 Hz (tom baixo) — o comportamento depende do buzzer
}

// Configuração inicial: inicializa LCD, pinos e mensagem de boas-vindas
void setup(){
  lcd.begin(16, 2);                         // Inicializa display 16x2
  pinMode(pinJoystickButton, INPUT_PULLUP); // Botão com pull-up interno
  pinMode(pinBuzzer, OUTPUT);               // Buzzer como saída
  lcd.print("Alarme Arduino");
  delay(200);
  lcd.clear(); // Limpa antes de entrar no loop principal
}

// Loop principal: atualiza o relógio, lê controles e exibe estado no LCD
void loop(){
  atualizaHora();    // atualiza `horarioAtual` com base em millis()
  leituraJoystick(); // processa entrada do usuário

  switch (estadoAtual){
    case ESPERA:
      // Mostra hora atual e horário do alarme
      relogio("Hora:", horarioAtual, 0);
      relogio("Alarme:", horarioAlarme, 1);
      verificaAlarme(); // verifica se deve tocar o alarme
      break;
    case AJUSTA_HORA:
      // Modo de ajuste de hora: mensagem na primeira linha e hora na segunda
      lcd.setCursor(0, 0);
      lcd.print("Ajuste a Hora");
      relogio("Hora:", horarioAtual, 1);
      break;
    case AJUSTA_ALARME:
      // Modo de ajuste de alarme
      lcd.setCursor(0, 0);
      lcd.print("Ajuste Alarme");
      relogio("Alarme:", horarioAlarme, 1);
      break;
    case TOCANDO:
      // Mensagem e som do alarme
      lcd.setCursor(0, 0);
      lcd.print("DEU A HORA!! ");
      tocaAlarme();
      noTone(pinBuzzer); // remove tom (pode ser redundante dependendo do hardware)
      break;
  }
}
