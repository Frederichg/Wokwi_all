/*
 * Système de Contrôle de Levier Électromécanique (Bi-directionnel)
 * Simulation Wokwi — Modèle HARDWARE FIDÈLE
 *
 * ====================================================================
 * CE CODE SIMULE LE COMPORTEMENT DU CIRCUIT HARDWARE RÉEL.
 * L'Arduino n'est PAS le "cerveau" — il MODÉLISE le comportement des
 * diodes, limit switches et relais comme si c'était un circuit pur.
 * L'Arduino ajoute uniquement : timeout sécurité + moniteur série.
 * ====================================================================
 *
 * Circuit réel (sans Arduino) :
 *
 *   DPDT Relay (direction)
 *      │
 *      ├──── Branche AVANT : LS_Avant (NC) en série
 *      │     Diode D1 (1N4007) en anti-parallèle sur LS_Avant
 *      │     → D1 bloque le courant AVANT, laisse passer le courant ARRIÈRE
 *      │
 *      ├──── Branche ARRIÈRE : LS_Arriere (NC) en série
 *      │     Diode D2 (1N4007) en anti-parallèle sur LS_Arriere
 *      │     → D2 bloque le courant ARRIÈRE, laisse passer le courant AVANT
 *      │
 *      └──── MOTEUR DC
 *
 * Fonctionnement des diodes de bypass :
 *   - Mouvement AVANT : courant passe par LS_Avant (fermé).
 *     Si LS_Avant s'ouvre (fin de course) → D1 BLOQUE → moteur arrête.
 *     D2 laisse passer (bypass LS_Arriere même si ouvert).
 *
 *   - Mouvement ARRIÈRE : polarité inversée par relais.
 *     Courant passe par LS_Arriere (fermé).
 *     D1 laisse passer (bypass LS_Avant même si ouvert).
 *     Si LS_Arriere s'ouvre → D2 BLOQUE → moteur arrête.
 *
 * LEDs de visualisation des diodes :
 *   - LED D1 (orange) : allumée quand la diode D1 conduit (bypass LS_Avant)
 *   - LED D2 (orange) : allumée quand la diode D2 conduit (bypass LS_Arriere)
 */

// ======================== BROCHES ========================
// Entrées
#define PIN_LS_AVANT     2   // Limit switch Avant  (INPUT_PULLUP, pressé = ouvert/atteint)
#define PIN_LS_ARRIERE   3   // Limit switch Arrière (INPUT_PULLUP, pressé = ouvert/atteint)
#define PIN_DIR_SWITCH   4   // Switch de direction : LOW = Avant, HIGH = Arrière

// Sorties
#define PIN_RELAY        7   // Commande relais DPDT (direction)
#define PIN_MOTOR_EN     8   // Activation moteur (résultat du circuit)
#define PIN_LED_POWER    9   // LED verte  : alimentation 12V
#define PIN_LED_FWD     10   // LED bleue  : courant direction avant
#define PIN_LED_BWD     11   // LED rouge  : courant direction arrière
#define PIN_LED_D1      12   // LED orange : diode D1 conduit (bypass LS_Avant)
#define PIN_LED_D2      13   // LED orange : diode D2 conduit (bypass LS_Arriere)

// ======================== CONSTANTES ========================
const unsigned long SAFETY_TIMEOUT  = 10000;  // Timeout sécurité : 10 s (ajout Arduino)
const unsigned long DEBOUNCE_DELAY  =    50;  // Anti-rebond : 50 ms

// ======================== VARIABLES ========================
bool relayState      = false;   // false = Avant, true = Arrière
bool lsAvantOpen     = false;   // true = switch ouvert (fin de course atteinte)
bool lsArriereOpen   = false;
bool motorRunning    = false;
bool diodeD1Conduct  = false;   // D1 conduit (bypass LS_Avant)
bool diodeD2Conduct  = false;   // D2 conduit (bypass LS_Arriere)

bool lastDirSwitch   = false;
unsigned long moveStartTime = 0;
bool movementActive  = false;
bool safetyTripped   = false;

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

  pinMode(PIN_LS_AVANT,   INPUT_PULLUP);
  pinMode(PIN_LS_ARRIERE, INPUT_PULLUP);
  pinMode(PIN_DIR_SWITCH, INPUT_PULLUP);

  pinMode(PIN_RELAY,     OUTPUT);
  pinMode(PIN_MOTOR_EN,  OUTPUT);
  pinMode(PIN_LED_POWER, OUTPUT);
  pinMode(PIN_LED_FWD,   OUTPUT);
  pinMode(PIN_LED_BWD,   OUTPUT);
  pinMode(PIN_LED_D1,    OUTPUT);
  pinMode(PIN_LED_D2,    OUTPUT);

  // État initial
  digitalWrite(PIN_RELAY,    LOW);
  digitalWrite(PIN_MOTOR_EN, LOW);
  digitalWrite(PIN_LED_FWD,  LOW);
  digitalWrite(PIN_LED_BWD,  LOW);
  digitalWrite(PIN_LED_D1,   LOW);
  digitalWrite(PIN_LED_D2,   LOW);
  digitalWrite(PIN_LED_POWER, HIGH);  // 12V toujours allumé

  Serial.println(F("============================================="));
  Serial.println(F(" Systeme de Controle de Levier              "));
  Serial.println(F(" Simulation fidele du circuit hardware       "));
  Serial.println(F("============================================="));
  Serial.println(F(""));
  Serial.println(F("Switch BLEU      = Direction (Avant/Arriere)"));
  Serial.println(F("Bouton JAUNE (G) = LS_Avant  (fin de course)"));
  Serial.println(F("Bouton JAUNE (D) = LS_Arriere(fin de course)"));
  Serial.println(F(""));
  Serial.println(F("LEDs:"));
  Serial.println(F("  Verte       = Alimentation 12V"));
  Serial.println(F("  Bleue       = Courant moteur AVANT"));
  Serial.println(F("  Rouge       = Courant moteur ARRIERE"));
  Serial.println(F("  Orange (x2) = Diodes D1/D2 en conduction"));
  Serial.println(F(""));
  Serial.println(F("Le circuit fonctionne meme sans Arduino."));
  Serial.println(F("L'Arduino ajoute: timeout securite + log."));
  Serial.println(F("============================================="));
  Serial.println();
}

// ======================== LOOP ========================
void loop() {
  readInputs();
  simulateHardwareCircuit();
  checkSafetyTimeout();
  updateOutputs();
  delay(10);
}

// ======================== LECTURE DES ENTRÉES ========================
void readInputs() {
  // Limit switches : pressé (LOW) = switch NC ouvert = fin de course atteinte
  bool readAvant   = !digitalRead(PIN_LS_AVANT);
  bool readArriere = !digitalRead(PIN_LS_ARRIERE);
  bool readDir     = !digitalRead(PIN_DIR_SWITCH);

  // --- Debounce LS_Avant ---
  if (readAvant != lastReadAvant) lastDebounceAvant = millis();
  if ((millis() - lastDebounceAvant) > DEBOUNCE_DELAY) {
    if (readAvant != lsAvantOpen) {
      lsAvantOpen = readAvant;
      Serial.print(F(">> LS_Avant : "));
      Serial.println(lsAvantOpen ? F("OUVERT (fin de course)") : F("FERME (libre)"));
    }
  }
  lastReadAvant = readAvant;

  // --- Debounce LS_Arriere ---
  if (readArriere != lastReadArriere) lastDebounceArriere = millis();
  if ((millis() - lastDebounceArriere) > DEBOUNCE_DELAY) {
    if (readArriere != lsArriereOpen) {
      lsArriereOpen = readArriere;
      Serial.print(F(">> LS_Arriere : "));
      Serial.println(lsArriereOpen ? F("OUVERT (fin de course)") : F("FERME (libre)"));
    }
  }
  lastReadArriere = readArriere;

  // --- Debounce Direction switch ---
  if (readDir != lastReadDir) lastDebounceDir = millis();
  if ((millis() - lastDebounceDir) > DEBOUNCE_DELAY) {
    if (readDir != dirSwitchState) {
      dirSwitchState = readDir;
      relayState = dirSwitchState;
      moveStartTime = millis();
      movementActive = true;
      safetyTripped = false;
      Serial.print(F("=> Direction : "));
      Serial.println(relayState ? F("ARRIERE (relay ON)") : F("AVANT (relay OFF)"));
    }
  }
  lastReadDir = readDir;
}

// ======================== SIMULATION DU CIRCUIT HARDWARE ========================
/*
 * Ceci modélise exactement ce que font les diodes + switches dans le vrai circuit.
 * Aucune "intelligence" — juste les lois de l'électricité.
 *
 * Pour chaque direction de courant, on vérifie :
 *   1. Le switch en série est-il fermé?  → courant passe directement
 *   2. Le switch est ouvert mais la diode est-elle passante dans ce sens?
 *      → courant passe par la diode (bypass)
 *   3. Sinon → courant bloqué
 */
void simulateHardwareCircuit() {
  diodeD1Conduct = false;
  diodeD2Conduct = false;
  motorRunning   = false;

  if (!relayState) {
    // ===== DIRECTION AVANT =====
    // Courant : +VCC → LS_Avant → Moteur → LS_Arriere → GND
    //
    // Branche LS_Avant:
    //   Switch fermé → courant passe (D1 ne conduit pas, pas besoin)
    //   Switch ouvert → D1 bloque dans ce sens → COURANT BLOQUÉ ICI
    //
    // Branche LS_Arriere:
    //   Switch fermé → courant passe directement
    //   Switch ouvert → D2 conduit dans ce sens (bypass!) → courant passe

    bool pathAvant;
    if (!lsAvantOpen) {
      pathAvant = true;   // Switch fermé, courant passe normalement
    } else {
      pathAvant = false;  // Switch ouvert, D1 BLOQUE dans le sens avant
      // (D1 est orientée pour conduire uniquement en sens arrière)
    }

    bool pathArriere;
    if (!lsArriereOpen) {
      pathArriere = true;   // Switch fermé, courant passe
    } else {
      pathArriere = true;   // Switch ouvert mais D2 CONDUIT en sens avant (bypass!)
      diodeD2Conduct = true;
    }

    motorRunning = pathAvant && pathArriere;

  } else {
    // ===== DIRECTION ARRIÈRE =====
    // Courant inversé : +VCC → LS_Arriere → Moteur → LS_Avant → GND
    //
    // Branche LS_Arriere:
    //   Switch fermé → courant passe
    //   Switch ouvert → D2 BLOQUE dans le sens arrière → COURANT BLOQUÉ
    //
    // Branche LS_Avant:
    //   Switch fermé → courant passe
    //   Switch ouvert → D1 CONDUIT dans le sens arrière (bypass!)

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
      pathAvant = true;    // D1 conduit en sens arrière (bypass!)
      diodeD1Conduct = true;
    }

    motorRunning = pathAvant && pathArriere;
  }

  // Log quand le moteur change d'état
  static bool prevMotor = false;
  if (motorRunning != prevMotor) {
    if (motorRunning) {
      Serial.print(F("   MOTEUR: TOURNE ("));
      Serial.print(relayState ? F("arriere") : F("avant"));
      Serial.println(F(")"));
      if (diodeD1Conduct) Serial.println(F("   >> Diode D1 conduit (bypass LS_Avant)"));
      if (diodeD2Conduct) Serial.println(F("   >> Diode D2 conduit (bypass LS_Arriere)"));
    } else {
      Serial.println(F("   MOTEUR: ARRETE"));
    }
    prevMotor = motorRunning;
  }
}

// ======================== TIMEOUT SÉCURITÉ (AJOUT ARDUINO) ========================
void checkSafetyTimeout() {
  if (motorRunning && movementActive && !safetyTripped) {
    if ((millis() - moveStartTime) > SAFETY_TIMEOUT) {
      Serial.println(F("!! TIMEOUT SECURITE -> Moteur coupe par Arduino"));
      Serial.println(F("   (Cette protection n'existe PAS dans le circuit sans Arduino)"));
      safetyTripped = true;
      motorRunning = false;
    }
  }
}

// ======================== MISE À JOUR DES SORTIES ========================
void updateOutputs() {
  // Relais
  digitalWrite(PIN_RELAY, relayState ? HIGH : LOW);

  // Moteur
  digitalWrite(PIN_MOTOR_EN, motorRunning ? HIGH : LOW);

  // LEDs direction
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

  // LEDs diodes (montrent quand une diode conduit = bypass actif)
  digitalWrite(PIN_LED_D1, diodeD1Conduct && motorRunning ? HIGH : LOW);
  digitalWrite(PIN_LED_D2, diodeD2Conduct && motorRunning ? HIGH : LOW);
}
