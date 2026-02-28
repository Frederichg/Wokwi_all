### Système de Contrôle de Levier Électromécanique (Bi-directionnel)

#### 1. Objectif du Système

Le système doit permettre le déplacement automatisé d'un levier entre deux positions fixes (Avant/Arrière) à l'aide d'un moteur à courant continu (DC), tout en assurant une protection matérielle contre les dépassements de course et en permettant l'inversion de direction logicielle.

#### 2. Composants et Architecture Matérielle

* **Actionneur :** Moteur DC (12V requis pour le levier).
* **Contrôle de Puissance :** Relais (ou pont en H, mais ici configuré via relais pour l'inversion de polarité).
  * *Configuration Relais :* Utilisation d'un relais DPDT (Double Pole Double Throw) pour inverser la polarité aux bornes du moteur.
* **Capteurs de Fin de Course (Limit Switches) :**
  * **LS_Avant :** Interrupteur normalement fermé (NC) placé à l'extrémité de la course avant.
  * **LS_Arriere :** Interrupteur normalement fermé (NC) placé à l'extrémité de la course arrière.
* **Circuit de Direction (Diodes de Bypass) :**
  * Deux diodes de redressement (ex: 1N4007) montées en parallèle inverse sur chaque  *limit switch* .
  * *Rôle :* Permettre le passage du courant pour le mouvement de retrait (inversion de polarité) même lorsque le switch de fin de course est ouvert (activé).

#### 3. Logique de Fonctionnement (Modèle d'États)

Le système opère selon trois états principaux :

1. **Mouvement Avant :** Le relais est activé. Le moteur tourne jusqu'à ce que le levier physique ouvre le contact de `LS_Avant`. La diode bloque le courant dans ce sens, arrêtant instantanément le moteur.
2. **Mouvement Arrière :** La polarité est inversée via le relais. Le courant passe alors par la diode de `LS_Avant` (qui était bloqué) pour alimenter le moteur en sens inverse. Le mouvement continue jusqu'à l'ouverture de `LS_Arriere`.
3. **Arrêt de Sécurité :** Si les deux switches sont ouverts ou si l'alimentation est coupée, le levier s'immobilise.

#### 4. Spécifications pour la Programmation (Wokwi/Firmware)

* **Gestion du "Debounce" :** Bien que les diodes gèrent l'arrêt physique, le microcontrôleur doit filtrer les signaux des switches pour éviter les déclenchements intempestifs dus aux vibrations mécaniques.
* **Protection Contre-Électromotrice (Flyback) :** Prévoir une diode de roue libre sur la bobine du relais pour protéger les sorties numériques du microcontrôleur.
* **Time-out de Sécurité :** Le code doit inclure une sécurité logicielle : si le levier n'atteint pas le switch opposé après XX**X** secondes, le moteur doit être coupé (détection de blocage mécanique).

#### 5. Schéma de Câblage Conceptuel (pour Wokwi)

* **VCC/GND** -> Relais (Bornes Communes).
* **Relais (NO/NC)** -> Série avec [Switch + Diode] -> Moteur.
* **Entrées Digitales** -> Points de test entre le switch et le moteur pour que le microcontrôleur sache quand une limite est atteinte.
* Un led indique que le circuit est alimenté en 12v, une autre led allume quand une entrée digitale est détecté.
* Une switch permet manuellement de mimer l'entrée digitale.
