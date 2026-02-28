/*
 * Système de Contrôle de Levier — VERSION HARDWARE PURE
 * Simulation Wokwi
 *
 * ====================================================================
 * L'Arduino est UNIQUEMENT un observateur + alimentation.
 * Toute la logique repose sur le HARDWARE :
 *   - Diodes D1/D2 (simulées en code car Wokwi n'a pas de 1N4007)
 *   - 2x NPN transistors (Q1+Q2) en SÉRIE = porte AND matérielle
 *   - Le relais DPDT inverse la polarité du moteur
 * ====================================================================
 *
 * CÂBLAGE DES LIMIT SWITCHES (slide switches) :
 *
 *   Chaque slide switch a 3 broches:
 *     Pin 1 → GND          (position gauche = fermé = LOW)
 *     Pin 2 → Arduino pin  (signal commun)
 *     Pin 3 → 5V           (position droite = ouvert = HIGH)
 *
 *   Position gauche (par défaut) = LS FERMÉ = pin LOW = normal
 *   Position droite (togglé)     = LS OUVERT = pin HIGH = fin de course
 *
 * CÂBLAGE DE LA PORTE AND (NPN en série) :
 *
 *         5V
 *          |
 *        [R_pullup 10k]
 *          |
 *          +--- NODE ---+--- 5V-[R220]-LED_SAFETY-NODE
 *          |             |
 *       (C) Q1           +--- Arduino A0 (observe)
 *          |
 *   pin2 --[R 10k]--(B) Q1
 *          |
 *       (E) Q1 = (C) Q2
 *          |
 *   pin3 --[R 10k]--(B) Q2
 *          |
 *       (E) Q2
 *          |
 *         GND
 *
 *  Logique :
 *    - LS fermé (gauche) = LOW  → NPN OFF (ne conduit pas)
 *    - LS ouvert (droite) = HIGH → NPN ON  (conduit)
 *    - UN SEUL ouvert → un seul NPN conduit → circuit ouvert → NODE = HIGH
 *    - LES DEUX ouverts → les 2 NPN conduisent → NODE tiré à GND → LOW
 *    - LED SAFETY : 5V → R220 → LED → NODE
 *      S'allume quand NODE = LOW (courant passe de 5V vers GND via les NPN)
 */

// ======================== BROCHES ========================
// Entrées — Slide switches (pin1=GND, pin2=signal, pin3=5V)
#define PIN_LS_AVANT     2   // Limit switch Avant
#define PIN_LS_ARRIERE   3   // Limit switch Arrière
#define PIN_DIR_SWITCH   4   // Switch direction (Avant/Arrière)
#define PIN_AND_GATE    A0   // Lecture du noeud de la porte AND

// Sorties
#define PIN_RELAY        7   // Commande relais DPDT
#define PIN_MOTOR_EN     8   // Moteur ON/OFF
#define PIN_LED_POWER    9   // LED verte  : alimentation 12V
#define PIN_LED_FWD     10   // LED bleue  : moteur avant
#define PIN_LED_BWD     11   // LED rouge  : moteur arrière
#define PIN_LED_D1      12   // LED orange : diode D1 conduit
#define PIN_LED_D2      13   // LED orange : diode D2 conduit
// LED SAFETY (rouge) câblée directement au circuit AND (pas Arduino)

// ======================== CONSTANTES ========================
const unsigned long DEBOUNCE_DELAY = 50;
const int AND_GATE_THRESHOLD = 512;  // Seuil : <512 = LOW = danger

// ======================== VARIABLES ========================
bool relayState      = false;
bool lsAvantOpen     = false;   // true = switch ouvert (HIGH, fin de course)
bool lsArriereOpen   = false;
bool motorRunning    = false;
bool diodeD1Conduct  = false;
bool diodeD2Conduct  = false;
bool andGateDanger   = false;

// Debounce
unsigned long lastDebounceAvant   = 0;
unsigned long lastDebounceArriere = 0;
unsigned long lastDebounceDir     = 0;
bool lastReadAvant   = false;
bool lastReadArriere = false;
bool lastReadDir     = false;
bool dirSwitchState  = false;

// ======================== SETUP ========================
void setup() {
  Serial.begin(115200);

  // Slide switches fournissent GND ou 5V → pas besoin de pull-up
  pinMode(PIN_LS_AVANT,   INPUT);
  pinMode(PIN_LS_ARRIERE, INPUT);
  pinMode(PIN_DIR_SWITCH, INPUT);
  pinMode(PIN_AND_GATE,   INPUT);

  pinMode(PIN_RELAY,     OUTPUT);
  pinMode(PIN_MOTOR_EN,  OUTPUT);
  pinMode(PIN_LED_POWER, OUTPUT);
  pinMode(PIN_LED_FWD,   OUTPUT);
  pinMode(PIN_LED_BWD,   OUTPUT);
  pinMode(PIN_LED_D1,    OUTPUT);
  pinMode(PIN_LED_D2,    OUTPUT);

  digitalWrite(PIN_RELAY,    LOW);
  digitalWrite(PIN_MOTOR_EN, LOW);
  digitalWrite(PIN_LED_FWD,  LOW);
  digitalWrite(PIN_LED_BWD,  LOW);
  digitalWrite(PIN_LED_D1,   LOW);
  digitalWrite(PIN_LED_D2,   LOW);
  digitalWrite(PIN_LED_POWER, HIGH);

  Serial.println(F("============================================="));
  Serial.println(F(" Systeme de Levier - VERSION HARDWARE PURE  "));
  Serial.println(F("============================================="));
  Serial.println(F(""));
  Serial.println(F("PORTE AND MATERIELLE (2x NPN en serie) :"));
  Serial.println(F("  Q1 base <- LS_Avant, Q2 base <- LS_Arriere"));
  Serial.println(F("  Les 2 ouverts -> 2 NPN conduisent -> NODE=LOW"));
  Serial.println(F("  -> LED SAFETY rouge s'allume (HARDWARE pur)"));
  Serial.println(F("  -> Arduino observe via A0 mais ne controle pas"));
  Serial.println(F(""));
  Serial.println(F("CONTROLES (3 slide switches) :"));
  Serial.println(F("  Gauche  = LS_Avant  (gauche=ferme, droite=ouvert)"));
  Serial.println(F("  Centre  = LS_Arriere(gauche=ferme, droite=ouvert)"));
  Serial.println(F("  Droite  = Direction (gauche=avant, droite=arriere)"));
  Serial.println(F(""));
  Serial.println(F("LEDs :"));
  Serial.println(F("  Verte        = Alimentation 12V"));
  Serial.println(F("  Bleue        = Moteur AVANT"));
  Serial.println(F("  Rouge (LEDs) = Moteur ARRIERE"));
  Serial.println(F("  Orange (x2)  = Diodes D1/D2 en bypass"));
  Serial.println(F("  ROUGE (AND)  = DANGER: 2 limites ouvertes"));
  Serial.println(F("============================================="));
  Serial.println();
}

// ======================== LOOP ========================
void loop() {
  readInputs();
  readAndGate();
  simulateHardwareCircuit();
  updateOutputs();
  delay(10);
}

// ======================== LECTURE DES ENTRÉES ========================
void readInputs() {
  // Slide switches : gauche=GND(LOW)=fermé, droite=5V(HIGH)=ouvert
  bool readAvant   = digitalRead(PIN_LS_AVANT);    // HIGH = ouvert
  bool readArriere = digitalRead(PIN_LS_ARRIERE);   // HIGH = ouvert
  bool readDir     = digitalRead(PIN_DIR_SWITCH);   // HIGH = arrière

  // Debounce LS_Avant
  if (readAvant != lastReadAvant) lastDebounceAvant = millis();
  if ((millis() - lastDebounceAvant) > DEBOUNCE_DELAY) {
    if (readAvant != lsAvantOpen) {
      lsAvantOpen = readAvant;
      Serial.print(F(">> LS_Avant : "));
      Serial.println(lsAvantOpen ? F("OUVERT (fin de course)") : F("FERME (libre)"));
    }
  }
  lastReadAvant = readAvant;

  // Debounce LS_Arriere
  if (readArriere != lastReadArriere) lastDebounceArriere = millis();
  if ((millis() - lastDebounceArriere) > DEBOUNCE_DELAY) {
    if (readArriere != lsArriereOpen) {
      lsArriereOpen = readArriere;
      Serial.print(F(">> LS_Arriere : "));
      Serial.println(lsArriereOpen ? F("OUVERT (fin de course)") : F("FERME (libre)"));
    }
  }
  lastReadArriere = readArriere;

  // Debounce Direction
  if (readDir != lastReadDir) lastDebounceDir = millis();
  if ((millis() - lastDebounceDir) > DEBOUNCE_DELAY) {
    if (readDir != dirSwitchState) {
      dirSwitchState = readDir;
      relayState = dirSwitchState;
      Serial.print(F("=> Direction : "));
      Serial.println(relayState ? F("ARRIERE") : F("AVANT"));
    }
  }
  lastReadDir = readDir;
}

// ======================== LECTURE DE LA PORTE AND MATÉRIELLE ========================
void readAndGate() {
  // Le noeud (collecteur Q1 + pullup 10k) est lu sur A0 :
  //   ~5V (HIGH) = normal : au moins un NPN bloque, pas de chemin vers GND
  //   ~0V (LOW)  = DANGER : les 2 NPN conduisent, noeud tiré à GND
  int andValue = analogRead(PIN_AND_GATE);
  bool newDanger = (andValue < AND_GATE_THRESHOLD);

  if (newDanger != andGateDanger) {
    andGateDanger = newDanger;
    if (andGateDanger) {
      Serial.println(F(""));
      Serial.println(F("!! ========================================= !!"));
      Serial.println(F("!! PORTE AND HARDWARE : DANGER DETECTE       !!"));
      Serial.println(F("!! Les 2 NPN conduisent (2 limites ouvertes) !!"));
      Serial.println(F("!! LED SAFETY rouge allumee par le CIRCUIT   !!"));
      Serial.println(F("!! Moteur coupe par le HARDWARE              !!"));
      Serial.println(F("!! ========================================= !!"));
      Serial.println(F(""));
    } else {
      Serial.println(F("   Porte AND : normal (au moins un LS ferme)"));
    }
  }
}

// ======================== SIMULATION DU CIRCUIT HARDWARE ========================
void simulateHardwareCircuit() {
  diodeD1Conduct = false;
  diodeD2Conduct = false;
  motorRunning   = false;

  // Porte AND matérielle détecte danger → moteur coupé par hardware
  if (andGateDanger) {
    motorRunning = false;
    return;
  }

  if (!relayState) {
    // DIRECTION AVANT
    bool pathAvant;
    if (!lsAvantOpen) {
      pathAvant = true;
    } else {
      pathAvant = false;  // D1 bloque en sens avant
    }

    bool pathArriere;
    if (!lsArriereOpen) {
      pathArriere = true;
    } else {
      pathArriere = true;  // D2 bypass en sens avant
      diodeD2Conduct = true;
    }

    motorRunning = pathAvant && pathArriere;

  } else {
    // DIRECTION ARRIÈRE
    bool pathArriere;
    if (!lsArriereOpen) {
      pathArriere = true;
    } else {
      pathArriere = false;  // D2 bloque en sens arrière
    }

    bool pathAvant;
    if (!lsAvantOpen) {
      pathAvant = true;
    } else {
      pathAvant = true;  // D1 bypass en sens arrière
      diodeD1Conduct = true;
    }

    motorRunning = pathAvant && pathArriere;
  }

  static bool prevMotor = false;
  if (motorRunning != prevMotor) {
    if (motorRunning) {
      Serial.print(F("   MOTEUR: TOURNE ("));
      Serial.print(relayState ? F("arriere") : F("avant"));
      Serial.println(F(")"));
      if (diodeD1Conduct) Serial.println(F("   >> Diode D1 bypass LS_Avant"));
      if (diodeD2Conduct) Serial.println(F("   >> Diode D2 bypass LS_Arriere"));
    } else {
      Serial.println(F("   MOTEUR: ARRETE"));
    }
    prevMotor = motorRunning;
  }
}

// ======================== MISE À JOUR DES SORTIES ========================
void updateOutputs() {
  digitalWrite(PIN_RELAY, relayState ? HIGH : LOW);
  digitalWrite(PIN_MOTOR_EN, motorRunning ? HIGH : LOW);

  if (motorRunning && !relayState) {
    digitalWrite(PIN_LED_FWD, HIGH);
    digitalWrite(PIN_LED_BWD, LOW);
  } else if (motorRunning && relayState) {
    digitalWrite(PIN_LED_FWD, LOW);
    digitalWrite(PIN_LED_BWD, HIGH);
  } else {
    digitalWrite(PIN_LED_FWD, LOW);
    digitalWrite(PIN_LED_BWD, LOW);
  }

  digitalWrite(PIN_LED_D1, diodeD1Conduct && motorRunning ? HIGH : LOW);
  digitalWrite(PIN_LED_D2, diodeD2Conduct && motorRunning ? HIGH : LOW);
}
