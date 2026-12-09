/*
  Perfil de ganancia del amplificador de instrumentacion INA333,
  usando el potenciometro digital MAX5400 como resistencia de ganancia R_G.

  Montaje:
    MAX5400:  CS -> D3, SCLK -> D4, DIN -> D5, VDD -> 5V, GND -> GND
              W y L -> pines 1 y 8 (RG) del INA333, H sin conectar
    INA333:   7 (V+) -> 5V (con 100 nF a GND), 4 (V-) -> GND
              5 (REF) -> 3V3 del Nano
              2 (VIN-) -> punto medio del trimmer (1,65 V)
              3 (VIN+) -> punto entre R1 (1 MOhm) y R2 (22 kOhm)
              6 (VOUT) -> A7
    Divisor:  generador --- R1 ---+--- R2 --- punto del trimmer (1,65 V)
                                  |
                                VIN+
    Generador: seno de 10 Hz con offset 1,65 V (carga en "High Z").
               Su salida tambien va a A1.

  Medida de la ganancia:
    En cada codigo se toman N_PARES lecturas alternando A1 (entrada) y A7 (salida)
    durante unos 2 periodos del seno, y se calcula la pendiente de la recta
    salida frente a entrada (regresion lineal). Esa pendiente es G * K, con
    K = R2 / (R1 + R2 + R_TRIM), la fraccion del seno que llega al INA.
    No hace falta conocer la amplitud ni la frecuencia exactas del generador,
    y el valor exacto de los 5 V se cancela.

  Uso: Monitor Serie a 115200 baudios, con fin de linea "Nueva linea".
    b1       -> barrido 1 (ganancia alta): generador a 0,28 Vpp
    b2       -> barrido 2 (ganancia baja): generador a 3 Vpp
    0..255   -> pone el cursor en esa posicion y mide una vez
*/

// ---------------- Pines ----------------
const uint8_t PIN_CS   = 3;
const uint8_t PIN_SCLK = 4;
const uint8_t PIN_DIN  = 5;
const uint8_t PIN_ENTRADA = A1;   // seno del generador (antes del divisor)
const uint8_t PIN_SALIDA  = A7;   // salida del INA333

// ---------------- Divisor de entrada (mide R1 y R2 con el polimetro) ----------------
const float R1     = 0.982e6;    // ohmios
const float R2     = 21.9e3;   // ohmios
const float R_TRIM = 22.8e3;    // resistencia equivalente del trimmer de 100 kOhm en 1,69 V
const float K      = R2 / (R1 + R2 + R_TRIM);

// ---------------- Parametros de la medida ----------------
const uint16_t N_PARES     = 1000;  // pares de lecturas por codigo (unos 2 periodos a 10 Hz)
const uint16_t T_ESPERA_MS = 20;    // espera tras cambiar de codigo

// ---------------- Comunicacion con el MAX5400 ----------------
void escribirPot(uint8_t codigo) {
  digitalWrite(PIN_CS, LOW);
  shiftOut(PIN_DIN, PIN_SCLK, MSBFIRST, codigo);
  digitalWrite(PIN_CS, HIGH);
}

// ---------------- Medida de un punto ----------------
// El resultado se guarda en una variable global (res). Asi las funciones no usan
// el tipo Resultado en su cabecera, que el IDE de Arduino no sabe manejar.
struct Resultado {
  float pendiente;   // salida/entrada, en cuentas/cuentas (= G * K)
  float r2;          // coeficiente de determinacion de la regresion
  int entMin, entMax, salMin, salMax;   // extremos en cuentas del ADC
};
Resultado res;

void medir() {
  // Sumas en enteros de 64 bits para no perder precision
  int64_t sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
  Resultado &r = res;
  r.entMin = 1023; r.entMax = 0; r.salMin = 1023; r.salMax = 0;

  analogRead(PIN_ENTRADA);  // primeras lecturas descartadas al cambiar de canal
  analogRead(PIN_SALIDA);

  for (uint16_t i = 0; i < N_PARES; i++) {
    int x = analogRead(PIN_ENTRADA);
    int y = analogRead(PIN_SALIDA);
    sx += x;  sy += y;
    sxx += (int32_t)x * x;  syy += (int32_t)y * y;  sxy += (int32_t)x * y;
    if (x < r.entMin) r.entMin = x;
    if (x > r.entMax) r.entMax = x;
    if (y < r.salMin) r.salMin = y;
    if (y > r.salMax) r.salMax = y;
  }

  // Covarianzas (multiplicadas por N^2), calculadas en enteros
  int64_t n = N_PARES;
  int64_t cxy = n * sxy - sx * sy;
  int64_t cxx = n * sxx - sx * sx;
  int64_t cyy = n * syy - sy * sy;

  if (cxx <= 0) {            // no llega seno a la entrada
    r.pendiente = NAN;
    r.r2 = NAN;
  } else {
    r.pendiente = (float)cxy / (float)cxx;
    r.r2 = (cyy > 0) ? ((float)cxy / (float)cxx) * ((float)cxy / (float)cyy) : NAN;
  }
}

void imprimirCSV(const char *barrido, uint8_t codigo) {
  const Resultado &r = res;
  Serial.print(barrido);              Serial.print(',');
  Serial.print(codigo);               Serial.print(',');
  Serial.print(r.pendiente, 6);       Serial.print(',');
  Serial.print(r.r2, 6);              Serial.print(',');
  Serial.print(r.entMin);             Serial.print(',');
  Serial.print(r.entMax);             Serial.print(',');
  Serial.print(r.salMin);             Serial.print(',');
  Serial.print(r.salMax);             Serial.print(',');
  Serial.println(r.pendiente / K, 3);
}

void barrido(const char *etiqueta) {
  // Comprobacion previa: que llegue seno a A1
  escribirPot(255);
  delay(100);
  medir();
  if (res.entMax - res.entMin < 20) {
    Serial.println(F("# No llega seno a A1 (o es demasiado pequeno). Revisa el generador."));
    return;
  }

  Serial.println(F("barrido,codigo,pendiente,r2,ent_min,ent_max,sal_min,sal_max,G"));
  for (int c = 0; c <= 255; c++) {
    escribirPot(c);
    delay(T_ESPERA_MS);
    medir();
    imprimirCSV(etiqueta, c);
  }
  Serial.println(F("# fin del barrido"));
}

// ---------------- Utilidades ----------------
bool esNumero(const String &s) {
  if (s.length() == 0 || s.length() > 3) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s[i])) return false;
  }
  return true;
}

void imprimirMenu() {
  Serial.println(F("# Escribe:"));
  Serial.println(F("#   b1       -> barrido 1 (generador a 0,28 Vpp)"));
  Serial.println(F("#   b2       -> barrido 2 (generador a 3 Vpp)"));
  Serial.println(F("#   0..255   -> fijar el cursor en esa posicion y medir"));
}

// ---------------- Programa principal ----------------
void setup() {
  digitalWrite(PIN_CS, HIGH);
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_SCLK, LOW);
  pinMode(PIN_SCLK, OUTPUT);
  digitalWrite(PIN_DIN, LOW);
  pinMode(PIN_DIN, OUTPUT);

  analogReference(DEFAULT);  // referencia = 5 V

  Serial.begin(115200);
  delay(100);
  Serial.print(F("# K = "));
  Serial.println(K, 6);
  imprimirMenu();
}

void loop() {
  if (!Serial.available()) return;

  String linea = Serial.readStringUntil('\n');
  linea.trim();
  if (linea.length() == 0) return;

  if (linea == "b1") {
    barrido("1");
  } else if (linea == "b2") {
    barrido("2");
  } else if (esNumero(linea) && linea.toInt() <= 255) {
    uint8_t codigo = linea.toInt();
    escribirPot(codigo);
    delay(T_ESPERA_MS);
    medir();
    const Resultado &r = res;

    Serial.print(F("codigo = "));          Serial.print(codigo);
    Serial.print(F("   G = "));            Serial.print(r.pendiente / K, 2);
    Serial.print(F("   r2 = "));           Serial.print(r.r2, 4);
    Serial.print(F("   salida: "));        Serial.print(r.salMin * 5.0 / 1024, 2);
    Serial.print(F(" a "));                Serial.print(r.salMax * 5.0 / 1024, 2);
    Serial.print(F(" V   entrada: "));     Serial.print(r.entMin * 5.0 / 1024, 2);
    Serial.print(F(" a "));                Serial.print(r.entMax * 5.0 / 1024, 2);
    Serial.println(F(" V"));
  } else {
    Serial.println(F("# Orden no valida."));
    imprimirMenu();
  }
}