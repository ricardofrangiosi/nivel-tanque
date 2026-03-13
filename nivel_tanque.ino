/*
 * ============================================================
 *  SISTEMA DE MONITORAMENTO DE NÍVEL DE TANQUE
 *  Desafio Prático – Prototipagem no Tinkercad
 * ============================================================
 *
 * Componentes:
 *   - Arduino Uno
 *   - Sensor Ultrassônico HC-SR04 (Trig=9, Echo=10)
 *   - LCD 16x2 – modo 4 bits (RS=12, EN=11, D4=5, D5=4, D6=3, D7=2)
 *   - LED Verde   → pino 6  (Nível Normal: 20% ≤ nível ≤ 80%)
 *   - LED Amarelo → pino 7  (LS  – Alarme:  nível > 80%)
 *   - LED Vermelho→ pino 8  (LSHH – Intertravamento: nível > 95%)
 *
 * Altura total do tanque: 200 cm
 * Velocidade do som:      340 m/s  →  0.034 cm/µs
 * ============================================================
 */

#include <LiquidCrystal.h>

// ── Pinagem ──────────────────────────────────────────────────
const int TRIG_PIN   = 9;
const int ECHO_PIN   = 10;
const int LED_VERDE  = 6;
const int LED_AMAR   = 7;
const int LED_VERM   = 8;

// LCD: RS, Enable, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// ── Constantes do processo ───────────────────────────────────
const float ALTURA_TANQUE = 200.0;   // cm
const float LIMIAR_BAIXO  = 20.0;    // % – abaixo: nível crítico (vazio)
const float LIMIAR_LS     = 80.0;    // % – acima: alarme LS
const float LIMIAR_LSHH   = 95.0;    // % – acima: intertravamento LSHH

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);

  // Sensor
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // LEDs
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMAR,  OUTPUT);
  pinMode(LED_VERM,  OUTPUT);

  // LCD
  lcd.begin(16, 2);
  lcd.print("Monit. Nivel    ");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...    ");
  delay(2000);
  lcd.clear();
}

// ── Medir distância (cm) ─────────────────────────────────────
float medirDistancia() {
  // Pulso de disparo de 10 µs
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Lê o tempo de eco em microssegundos (timeout = 30 ms)
  long duracao = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duracao == 0) return -1;  // sem eco → erro de leitura

  // Distância = (tempo × velocidade) / 2
  // v_som = 340 m/s = 0.034 cm/µs
  float distancia = (duracao * 0.034) / 2.0;
  return distancia;
}

// ── Loop principal ────────────────────────────────────────────
void loop() {
  float distancia = medirDistancia();

  if (distancia < 0 || distancia > ALTURA_TANQUE) {
    // Leitura inválida
    lcd.setCursor(0, 0);
    lcd.print("SENSOR ERRO!    ");
    lcd.setCursor(0, 1);
    lcd.print("Verifique cabo  ");
    desligarLEDs();
    delay(1000);
    return;
  }

  // ── Cálculo de nível ───────────────────────────────────────
  // O sensor fica no topo → nível = altura total − distância lida
  float nivel_cm  = ALTURA_TANQUE - distancia;
  float nivel_pct = (nivel_cm / ALTURA_TANQUE) * 100.0;

  // ── Limita valores ─────────────────────────────────────────
  nivel_cm  = constrain(nivel_cm,  0, ALTURA_TANQUE);
  nivel_pct = constrain(nivel_pct, 0, 100.0);

  // ── Lógica dos LEDs ────────────────────────────────────────
  desligarLEDs();

  if (nivel_pct > LIMIAR_LSHH) {
    // LSHH – nível crítico alto (> 95%): apenas LED vermelho
    digitalWrite(LED_VERM, HIGH);
  } else if (nivel_pct > LIMIAR_LS) {
    // LS – alarme alto (> 80%): apenas LED amarelo
    digitalWrite(LED_AMAR, HIGH);
  } else if (nivel_pct >= LIMIAR_BAIXO) {
    // Nível normal (20% a 80%): apenas LED verde
    digitalWrite(LED_VERDE, HIGH);
  }
  // Abaixo de 20% → todos apagados (tanque vazio/crítico baixo)

  // ── Determina status textual ───────────────────────────────
  String status;
  if (nivel_pct > LIMIAR_LSHH)        status = "LSHH";
  else if (nivel_pct > LIMIAR_LS)     status = "ALARM";
  else if (nivel_pct >= LIMIAR_BAIXO) status = "OK   ";
  else                                status = "BAIXO";

  // ── Atualiza LCD ───────────────────────────────────────────
  // Linha 0: "Nivel: XXX.X cm"
  lcd.setCursor(0, 0);
  lcd.print("Nivel:");
  lcd.print(nivel_cm, 1);
  lcd.print("cm  ");   // espaços para limpar resíduos

  // Linha 1: "Pct: XX.X% STAT"
  lcd.setCursor(0, 1);
  lcd.print("Pct:");
  lcd.print(nivel_pct, 1);
  lcd.print("% ");
  lcd.print(status);

  // ── Log Serial ─────────────────────────────────────────────
  Serial.print("Dist: ");  Serial.print(distancia, 1);
  Serial.print(" cm | Nivel: "); Serial.print(nivel_cm, 1);
  Serial.print(" cm | Pct: ");   Serial.print(nivel_pct, 1);
  Serial.print("% | Status: ");  Serial.println(status);

  delay(500);  // atualiza a cada 500 ms
}

// ── Auxiliar: desliga todos os LEDs ──────────────────────────
void desligarLEDs() {
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMAR,  LOW);
  digitalWrite(LED_VERM,  LOW);
}
