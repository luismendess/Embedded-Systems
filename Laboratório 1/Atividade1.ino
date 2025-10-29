class Transmissor {
  public:
    void enviarMsg(const String& mensagem) {
      for (int i = 0; i < mensagem.length(); i++) {
        Serial1.write(mensagem.charAt(i));
      }
      Serial1.write('\n');
    }
};

class Receptor {
  public:
    String mensagem = "";
    void receberMsg() {
      while (Serial1.available()) {
        char letra = Serial1.read();
        if (letra == '\n') {
          Serial.print("\nMensagem recebida: ");
          Serial.println(mensagem);
          mensagem = "";
        } else {
          mensagem += letra;
        }
      }
    }
};

Transmissor transmissor;
Receptor receptor;

#define USE_TIMER_1 true
#include "TimerInterrupt.h"

void TimerHandler() {
  String mensagem = "opa";
  transmissor.enviarMsg(mensagem);
}

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);
  while (!Serial);

  ITimer1.init();
  if (ITimer1.attachInterruptInterval(3000, TimerHandler)) {
    Serial.print(F("Starting ITimer1 OK, millis() = "));
    Serial.println(millis());
  } else {
    Serial.println(F("Can't set ITimer1."));
  }
}

void loop() {
  receptor.receberMsg(); // <- ler sempre no loop
}

