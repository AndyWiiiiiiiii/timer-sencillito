#include "SevSeg.h"

SevSeg sevseg; 

// Pines de los Botones y Buzzer 
#define BTN_AJUSTE 4
#define BTN_PLAY_STOP 5
#define BTN_APAGAR 6
#define PIN_BUZZER 8

// Variables del Temporizador
int minutosConfigurados = 0;
long tiempoRestanteSegundos = 0;
bool timerCorriendo = false;
bool alarmaActiva = false;

unsigned long ultimoMilisegundo = 0;
unsigned long ultimoParpadeoBuzzer = 0;
bool estadoBuzzer = false;
bool mostrarPunto = true;

void setup() {
  Serial.begin(9600);

  // Configuración de botones con resistencias internas pull-up
  pinMode(BTN_AJUSTE, INPUT_PULLUP);
  pinMode(BTN_PLAY_STOP, INPUT_PULLUP);
  pinMode(BTN_APAGAR, INPUT_PULLUP);
  
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // configuracion del display
  byte numDigits = 4;
  
  // Mapeo digital de los pines A0-A3 para evitar conflictos en el procesador
  byte digitPins[] = {14, 15, 16, 17}; 
  byte segmentPins[] = {2, 3, 7, 9, 10, 11, 12, 13}; 
  
  bool resistorsOnSegments = false; 
  byte hardwareConfig = COMMON_CATHODE; // Tu display es cátodo común
  bool updateWithDelays = false; 
  bool leadingZeros = true; 
  bool disableDecPoint = false; 

  // Inicializar el controlador del display
  sevseg.begin(hardwareConfig, numDigits, digitPins, segmentPins, resistorsOnSegments,
               updateWithDelays, leadingZeros, disableDecPoint);
  sevseg.setBrightness(90);
}

void loop() {
  // Mantener el display encendido constantemente
  sevseg.refreshDisplay(); 

  // funciones de los botones

  // 1. Botón Ajuste: Suma de a 1 minuto por pulsación
  if (digitalRead(BTN_AJUSTE) == LOW && !timerCorriendo && !alarmaActiva) {
    minutosConfigurados += 1;
    if (minutosConfigurados > 99) minutosConfigurados = 0; 
    tiempoRestanteSegundos = minutosConfigurados * 60;
    
    // Espera a que sueltes el botón sin congelar los LEDs
    while(digitalRead(BTN_AJUSTE) == LOW) {
      sevseg.refreshDisplay(); 
    }
  }

  // 2. Botón Play / Stop: Arranca o pausa el temporizador
  if (digitalRead(BTN_PLAY_STOP) == LOW && tiempoRestanteSegundos > 0 && !alarmaActiva) {
    timerCorriendo = !timerCorriendo;
    while(digitalRead(BTN_PLAY_STOP) == LOW) {
      sevseg.refreshDisplay();
    }
  }

  // 3. Botón Apagar: Detiene el ruido y regresa a ceros
  if (digitalRead(BTN_APAGAR) == LOW && alarmaActiva) {
    alarmaActiva = false;
    noTone(PIN_BUZZER);
    minutosConfigurados = 0;
    tiempoRestanteSegundos = 0;
    while(digitalRead(BTN_APAGAR) == LOW) {
      sevseg.refreshDisplay();
    }
  }

  // como funciona ozi ozi
  if (timerCorriendo) {
    if (millis() - ultimoMilisegundo >= 1000) {
      ultimoMilisegundo = millis();
      tiempoRestanteSegundos--;
      
      // El punto del centro parpadea cada segundo corriendo
      mostrarPunto = !mostrarPunto;

      if (tiempoRestanteSegundos <= 0) {
        timerCorriendo = false;
        alarmaActiva = true;
      }
    }
  } else if (!alarmaActiva) {
    mostrarPunto = true; // Punto fijo si estás configurando
  }

  // Para que se vean los datos en la pantallita
  if (alarmaActiva) {
    // Si se acabó el tiempo, el display parpadea y se muere nah mentira se queda en ceros 
    if ((millis() / 300) % 2 == 0) {
      sevseg.setNumber(0, -1); 
    } else {
      sevseg.blank(); 
    }
    
    // El buzzer pita así de ke BEEP BEEP hasta lo apagues de un chingazo
    if (millis() - ultimoParpadeoBuzzer >= 250) {
      ultimoParpadeoBuzzer = millis();
      estadoBuzzer = !estadoBuzzer;
      if (estadoBuzzer) {
        tone(PIN_BUZZER, 1000); 
      } else {
        noTone(PIN_BUZZER);
      }
    }
  } else {
    // Conversión matemática para separar minutos de segundos en el display
    int minMostrar = tiempoRestanteSegundos / 60;
    int segMostrar = tiempoRestanteSegundos % 60;
    int tiempoTotal = (minMostrar * 100) + segMostrar;
    
    // Muestra el número y sitúa el punto decimal en medio para que puedas diferenciar minutos de segundos ozi ozi
    sevseg.setNumber(tiempoTotal, mostrarPunto ? 2 : -1);
  }
}
