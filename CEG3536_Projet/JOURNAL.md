# JOURNAL.md — Journal d'équipe, CEG 3536, projet final (automne 2026)

Équipe : Rawda et Alice Mpabuye — Section : A02 — Dépôt Git : https://github.com/ShotReady/CEG3536_equipeRawda-Alice.git
— Variante L4-A attribuée : 0 — Journal du laboratoire 3 : `JOURNAL_Lab3.md`

# Partie I

## Partie I — Rôles et rotation

| Séance | Réalise | Valide | Pilote I²C écrit par chacun | Pilote SPI ou routine assembleur de chacun |
|---|---|---|---|---|
| Séance 1 | Rawda et Alice, ensemble | Rawda et Alice, ensemble | Rawda | Rawda |
| Entre les séances | Rawda et Alice, ensemble | Rawda et Alice, ensemble | Rawda | Rawda |
| Séance 2 | Rawda et Alice, ensemble | Rawda et Alice, ensemble | Rawda | Rawda |

Mode de travail : le travail a été fait à deux sur l'ordinateur de Rawda, en discutant ensemble ; Rawda modifiait le code au besoin.

## Partie I — Calculs préalables

| Grandeur | Formule | Valeur | Vérifiée par |
|---|---|---|---|
| Pas de l'horloge I²C | (PRESC + 1) / 4 MHz | (0 + 1) / 4 MHz = 250 ns | T1 |
| SCL bas / SCL haut | (SCLL + 1) × pas / (SCLH + 1) × pas | (0x13 + 1) × 250 ns = 5 µs / (0x0F + 1) × 250 ns = 4 µs | T1 |
| Fréquence SCL (avec les délais de synchronisation) | 1 / (5 µs + 4 µs) | 111 kHz avant les délais de synchronisation ; calcul théorique | T1 |
| `TIMINGR` retenu | PRESC = 0, SCLDEL = 4, SDADEL = 2, SCLH = 0x0F, SCLL = 0x13 | 0x00420F13 | T1 |
| Durée d'une écriture de deux octets de données | 27 bits / fréquence SCL | 27 × 9 µs = 243 µs (théorique) ; calcul théorique | T1 (DWT) |
| Débit SPI | PCLK2 / 2^(BR + 1) | 4 MHz / 2^(1 + 1) = 1 MHz | T7 |
| Pire cas de réécriture du LCD | 32 caractères × (position + caractère) × 1 tick | 32 × 2 × 1 ms = 64 ms | T3 |
| Transactions I²C par seconde au repos | lecture des commutateurs toutes les 10 ms | environ 100 par seconde, plus les écritures de l'afficheur et des DEL quand l'affichage change | T10 |

## Partie I — Relevés des modules

| Module | Relevé | Valeur | Preuve (fichier) |
|---|---|---|---|
| Bus I²C | Adresses trouvées par `i2c_scan` | `I,5,2D,38,39,3E,5A` (5 adresses : rétroéclairage, DEL, commutateurs, LCD, TouchPad), à chaque démarrage | `98080fff-puttylog.txt` |
| Bus I²C | `GPIOF->IDR` bits 0 et 1 au repos ; `I2C2->ISR` après une transaction | | |
| Extenseur des DEL | Octet écrit pour allumer Y1 seule ; R4 seule | | |
| Extenseur des commutateurs | Octet lu au repos ; SW1 enfoncé ; SW8 enfoncé | | |
| LCD | Octets de commande confirmés (fonction, allumage, effacement, mode) | | |
| Rétroéclairage | Registres rouge / vert / bleu confirmés | | |
| TouchPad | Front actif de THI ; `0x5E` relu après `tp_init` ; deux seuils relus | | |
| Capteur environnemental | Identifiant lu ; page utilisée pour chaque registre | | |
| Capteur environnemental | Température / humidité / pression au repos ; écart avec le capteur analogique | BME680 : 24,6 à 24,7 °C ; 17,0 à 18,1 % ; 1034,5 à 1034,9 hPa. Capteur analogique : 25,6 à 26,0 °C (médiane 25,8) ; écart d'environ 1,1 °C | `98080fff-puttylog.txt` (trames `T`, colonnes `env_*` et `temp_c_x10`) |
| PIR | Durée du niveau haut ; `pir_t_ms` de deux fronts successifs | | |

Table des touches (électrode → touche), relevée au débogueur :

| Électrode | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Touche | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | Fn | Next |

## Partie I — Essais hôte (E11)

| Plateforme | Compilateur et version | `test_evq` (réussis / échecs) | `test_tableau` (réussis / échecs) | Date et validation Git |
|---|---|---|---|---|
| Windows | gcc 15.2.0 (Rev13, MSYS2 UCRT64) | 18 cas, 0 échec | 23 cas, 0 échec | |
| Linux | | | | |
| STM32 (cible) | arm-none-eabi-gcc | commande `q` : | commande `f` : | |

Cas ajoutés à `tableau_test.c` (au-delà des 6 fournis) :

| Cas | Description | Résultat |
|---|---|---|
| 7 | MARCHE_ARRIÈRE : 100,0 tr/min (6 553 600 en Q16.16), plafond 30 % | Réussi |
| 8 | ARRÊT_ÉVÉNEMENT par DEFAUT : « AUT -- DEFAUT » | Réussi |
| 9 | ARRÊT en fin de trajet : « AUT -- FIN » | Réussi |
| 10 | PAGE_VERROU : « VERROU » en ligne 1, ligne 2 de la conduite | Réussi |
| 11 | Mesure non valide : tirets, mais la température analogique reste affichée | Réussi |
| 12 | Températures négatives (T -5,2 °C, A -3,5 °C) | Réussi |
| 13 | Vitesse à quatre chiffres : 1234,5 tr/min (80 904 192 en Q16.16) | Réussi |
| 14 | Mode essai : astérisque dans la ligne 1 (« AUT*AV MARCHE ») | Réussi |
| 15 | État INIT : « MAN -- INIT » | Réussi |
| 16 | État DEFAUT : « AUT -- DEFAUT » | Réussi |
| 17 | Cause THERMIQUE : « AUT -- THERMIQUE » | Réussi |
| 18 | Message FILE (débordement de la file) : « AUT AV FILE » | Réussi |
| 19 | Page du trajet : segment 2/4, distance 12,5/105, consigne 250, vitesse 245,3, erreur +2 % | Réussi |
| 20 | Page du trajet sans segment actif : « S0/4 » et tirets | Réussi |
| 21 | Page du trajet, erreur négative : consigne 80, vitesse 100,0, −25 % | Réussi |
| 22 | Page du trajet en fin de trajet : « S4/4 D 104.9/105 », erreur +99 % | Réussi |
| 23 | Image des DEL : Y2 et R3 allumées | Réussi |

## Partie I — Banc de `trame_xor8` (T9)

| Cas | Attendu | Obtenu | Verdict |
|---|---|---|---|
| Chaîne vide | 0x00 | 0x00 | Conforme |
| « A » | 0x41 | 0x41 | Conforme |
| « T,0 » | 0x48 | 0x48 | Conforme |
| « 123456789 » | 0x31 | 0x31 | Conforme |
| Octets 0x00 à 0xFF | 0x00 | 0x00 | Conforme |

## Partie I — Journal des séances

### Séance 1 — 17 nov. 2026 — réalise : Rawda et Alice, ensemble / valide : Rawda et Alice, ensemble
- Objectifs :
- Fait :
- Décisions (découpage, répartition du bus, format des lignes) :
- Difficultés et solutions :
- Mesures :
- Validations Git :

### Entre les séances — travail sur hôte
- Fait (tableau.c, test_tableau, fsm.c, lecture de l4a_defaut.c) :
- Validations Git :

### Séance 2 — 24 nov. 2026 — réalise : Rawda et Alice, ensemble / valide : Rawda et Alice, ensemble
- Objectifs :
- Fait :
- Décisions :
- Difficultés et solutions : le capteur de mouvement (PIR) se déclenchait dès que l'on s'approchait de la carte, ce qui provoquait des détections non voulues pendant les essais. Solution : un petit morceau de papier a été placé sur le capteur pour l'empêcher de s'activer. L4-A : le TouchPad ne répondait pas avec la variante 0 ; cause trouvée dans le registre `0x5E` (voir la section L4-A).
- Mesures (capteur, PIR, télémétrie, L4-A) : capteur d'environnement 24,6 à 24,7 °C, 17,0 à 18,1 %, 1034,5 à 1034,9 hPa ; `i2c_erreurs` = 0 dans les trames `T` ; événements PIR de type 9 ; L4-A : voir la section dédiée. Essais T1 à T10 faits le 24 nov.
- Validations Git :

## Partie I — Composante L4-A : diagnostic d'un défaut TouchPad/I²C

Variante : 0 — validation Git de la version corrigée : `44b32af`

1. Symptôme (attendu, observé, conditions de reproduction) :
   - Attendu : chaque zone du pavé produit une ligne `E,<ms>,8,<k>` dans PuTTY (k = 0 à 11), comme avec le pilote d'origine (log PuTTY `98080fff-puttylog.txt` : les 12 touches donnent les bons événements, dans l'ordre 1 à 9, 0, Fn, Next).
   - Observé : avec le pilote `l4a_defaut.c` (variante 0), aucune ligne `E,…,8,…` n'apparaît quand on touche le pavé ; le TouchPad ne répond pas du tout.
   - Conditions de reproduction : `main.c` dont `tp_init` et `tp_lire` sont remplacés par `l4a_tp_init` et `l4a_tp_lire` (2 appels de lecture), avec `#include "l4a_defaut.h"`. Aucune capture de cet essai (rien ne s'affichait dans PuTTY).

2. Hypothèses, classées avant toute mesure :

| Rang | Hypothèse | Niveau (lignes et broches / adressage et protocole / configuration du composant / interruption et garde) | Ce qu'on observerait si elle était vraie |
|---|---|---|---|
| 1 | H1 : dans la variante 0, le pilote écrit `0x80` au lieu de `0x8C` dans le registre de service `0x5E` du TouchPad (adresse `0x5A`) ; aucune électrode n'est activée | configuration du composant | adresse `5A` présente au balayage, `i2c_erreurs` = 0, mais aucune touche détectée ; la relecture de `0x5E` donne `0x80` |
| 2 | H2 : la demande du TouchPad n'est pas prise en compte, soit parce que THI (PB6, EXTI6) ne lève pas `thi_flag`, soit parce que la garde `touch_enabled` bloque les touches | interruption et garde | `thi_flag` reste à 0 quand on touche, ou `touches_refusees` augmente |
| 3 | H3 : la lecture de l'état des électrodes ou le calcul de la touche (`tp_lire`, `tp_touche`) est erroné, bien que l'I²C ne compte aucune erreur | adressage et protocole | `thi_flag` se lève et `i2c_erreurs` = 0, mais l'état lu ne change pas ou donne un mauvais numéro de touche |

3. Mesures :

| Hypothèse visée | Mesure (registre, balayage, relecture, compteur) | Résultat | Preuve (fichier) |
|---|---|---|---|
| H1, H2, H3 | Balayage `i2c_scan` au démarrage ; compteur `i2c_erreurs` | `I,5,2D,38,39,3E,5A` à chaque démarrage ; `i2c_erreurs` = 0 dans les trames `T` : le bus et l'adresse sont corrects, ce qui n'écarte aucune des trois hypothèses à lui seul | `98080fff-puttylog.txt` |
| H1 | Correction de `0x80` en `0x8C` dans la variante 0 (essai discriminant) | les touches fonctionnent de nouveau : H1 confirmée | constat dans PuTTY, 1er déc. |
| H2, H3 | Pas de mesure directe de `thi_flag`, `touches_refusees` ni de l'état lu | Écartées par l'essai de H1 | |

4. Essai discriminant — prédiction écrite **avant** l'essai (date et heure) : non consignée
   Essai prévu : remplacer `0x80` par `0x8C` dans la variante 0 de `l4a_defaut.c` ; prédiction : si H1 est vraie, les 12 touches reviennent.

   Résultat de l'essai : avec `0x8C` à la place de `0x80` dans la variante 0, le TouchPad fonctionne : les touches répondent de nouveau (essai du 1er déc. 2026).

5. Interprétation (hypothèses écartées, hypothèse retenue, pourquoi) : H1 est retenue : le bus est en bon état, aucune touche ne répond avec `0x80`, et elles répondent de nouveau avec `0x8C` (essai discriminant). H2 et H3 sont écartées par l'essai discriminant (un seul changement, `0x80` en `0x8C`, rétablit les touches alors que THI, la garde et la lecture restent inchangés), et non par une mesure directe. Cause : le registre de service `0x5E` était écrit à `0x80` au lieu de `0x8C`, donc aucune électrode n'était activée.

6. Correction et non-régression (les 12 touches, la garde Touch En) : avant la correction, les touches ne marchaient pas ; après la modification de `0x80` en `0x8C`, elles marchent.

7. Conclusion et limites (ce qui est démontré, ce qui est supposé, ce qui reste à vérifier) : démontré : le pilote d'origine fonctionne (12 touches, log PuTTY), le pilote variante 0 ne produit aucune touche, le bus et l'adresse sont corrects. La cause est le registre `0x5E` (H1), confirmée par la correction `0x80` en `0x8C`, qui rétablit les touches. Limite : le registre `0x5E` n'a pas été relu directement.

## Partie I — Table des états et des priorités (en vue du jalon J3)

| État | Événement (par priorité décroissante) | Condition | État suivant | Sorties (moteur, DEL, avertisseur, LCD) |
|---|---|---|---|---|
| ARRÊT | 1. E-Stop ; 2. panne ; 3. demande de l'utilisateur (User) | E-Stop : tous états ; panne : sauf URGENCE ; User : mode et sens choisis | 1. ARRÊT_URGENCE ; 2. ARRÊT_ÉVÉNEMENT (DEFAUT) ; 3. MARCHE_AVANT ou MARCHE_ARRIÈRE | Moteur arrêté, DEL rouge, pas de son |
| MARCHE_AVANT | 1. E-Stop ; 2. panne ; 3. température critique ; 4. obstacle (PIR) ; 5. feu rouge (SW1, mode autonome) ; 6. fin du trajet (mode autonome) ; 7. User | Un événement seulement à la fois, le plus prioritaire d'abord | 1. ARRÊT_URGENCE ; 2 à 5. ARRÊT_ÉVÉNEMENT (cause : défaut, thermique, obstacle, feu) ; 6 et 7. ARRÊT | Moteur autorisé, DEL verte ; son selon la cause à l'arrêt |
| MARCHE_ARRIÈRE | Mêmes événements et mêmes priorités que MARCHE_AVANT | Idem | Idem | Moteur autorisé, DEL bleue |
| ARRÊT_URGENCE | 1. Acquittement (Fn) | Seul l'acquittement sort de cet état ; les autres événements sont ignorés | ARRÊT | Moteur coupé, avertisseur continu, rétroéclairage rouge clignotant |
| ARRÊT_ÉVÉNEMENT | 1. E-Stop ; 2. panne ; 3. température critique ; 4. obstacle (depuis feu rouge) ; 5. Acquittement (Fn) | E-Stop : tous états ; le message affiché est celui de la cause | 1. ARRÊT_URGENCE ; 2 à 4. ARRÊT_ÉVÉNEMENT (nouvelle cause) ; 5. ARRÊT | Moteur arrêté, message de la cause (OBSTACLE, FEU ROUGE, THERMIQUE ou DEFAUT), bips pour obstacle et thermique |

Priorités des interruptions (valeur, justification) : E-Stop 0 : l'arrêt de sécurité doit passer avant tout (le gestionnaire coupe le moteur et allume l'avertisseur lui-même) ; encodeur 1 : les fronts ne doivent pas être manqués ; SysTick 2 : base de temps de 1 ms ; PIR 2 et THI 3 : leurs gestionnaires ne font que lever un drapeau, lu ensuite par la boucle principale.

## Partie I — Tableau des essais (T1 à T10)

| Essai | Date | Résultat observé | Verdict | Preuve (fichier) |
|---|---|---|---|---|
| T1 Bus I²C et balayage | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T2 Extenseurs | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T3 LCD et rétroéclairage | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T4 TouchPad et garde | 24 nov. 2026 | Pilote d'origine : les 12 touches produisent `E,<ms>,8,<k>` dans l'ordre 1 à 9, 0, Fn, Next | Conforme | `98080fff-puttylog.txt` |
| T5 Commandes du TouchPad | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T6 PIR | 24 nov. 2026 | Événements de type 9 (`E,<ms>,9,1`) dans le log PuTTY | Conforme | `98080fff-puttylog.txt` |
| T7 Capteur environnemental | 24 nov. 2026 | Mesures valides dans les trames `T` : 24,6 à 24,7 °C, 17,0 à 18,1 %, 1034,5 à 1034,9 hPa | Conforme | `98080fff-puttylog.txt` |
| T8 Événements et priorités | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T9 Télémétrie contrôlée | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |
| T10 Robustesse et non-régression | 24 nov. 2026 | Conforme, validé par le TA | Conforme |  |

# Partie II

## Partie II — Rôles et rotation

| Période | Réalise | Valide | Module sans matériel de chacun | Routine assembleur ou intégration de chacun |
|---|---|---|---|---|
| Entre les séances 1 et 2 (prise en main de l'outil) | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |
| Séance 2 (24 / 27 nov.) | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |
| Jalon J3 (27 nov.) | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |
| Entre les séances 2 et 3 | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |
| Séance 3 (1er / 4 déc.) | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |
| Démonstration finale (4 / 8 déc.) | Rawda et Alice, ensemble | Rawda et Alice, ensemble | | |

## Partie II — Calculs préalables

| Grandeur | Formule | Valeur | Vérifiée par |
|---|---|---|---|
| Fronts par fenêtre à 100 tr/min | 100 × 748 / 600 | 124,67 fronts par fenêtre de 100 ms | T14 |
| Résolution de la vitesse à 100 tr/min | 1 front / fronts par fenêtre | 1 / 124,67 = 0,8 % | T14 |
| Constante Q16.16 de la fenêtre de 100 ms | 600 × 65 536 / 748, arrondie | 52 569 | banc du lab. 3 |
| Fronts du trajet de référence | 105 × 748 | 78 540 fronts | T13 |
| Durée prévue du trajet de référence | somme des tours / (tr/min / 60) | 20 / 2,5 + 40 / 4,167 + 15 / 1,667 + 30 / 3,333 = 8 + 9,6 + 9 + 9 = 35,6 s | T13 |
| Commande initiale du régulateur à 150 tr/min | 150 × 100 / 340 | 44,1 % | T14 |
| Durée de masquage admise | 200 cycles / 4 MHz | 50 µs | T11 |
| Occupation de la file au pire cas prévu | capacité de la file : 32 événements | `evq_max` = 32 dans le log du 1er déc. (file pleine), 2 à 3 au repos | T11 |

## Partie II — Automate (L5-B)

| Date | Version de la table (somme) | Résultat du vérificateur | Erreurs et contre-exemples | Correction |
|---|---|---|---|---|
| 25 nov. 2026 (dépôt J3) | 43985C1A | RÉSULTAT : OK — 11 états accessibles, 13 entrées, 15 invariants, 24 transitions écrites | aucune erreur ni avis | — |
| | 9687CB17 (version fautive, `automate_fautif.json`) | RÉSULTAT : ÉCHEC — 1 erreur | invariant 2 : transition interdite `DEFAUT --ACQUIT--> MANUEL_AV` | transition retirée : retour à la version 43985C1A |

Invariants imposés et ajoutés par l'équipe :

| Invariant | Type | Pourquoi | Résultat |
|---|---|---|---|
| 1 | sortie | moteur autorisé faux dans INIT, PRET, ARRET_x, URGENCE et DEFAUT | OK |
| 2 | interdit | aucune reprise directe d'un arrêt ou d'un défaut vers MANUEL ou AUTONOME | OK |
| 3 | toujours | ESTOP mène à URGENCE depuis tous les états | OK |
| 4 | interdit | changement de sens ou de mode seulement par PRET (manuel) | OK |
| 5 | interdit | changement de sens ou de mode seulement par PRET (manuel arrière) | OK |
| 6 | interdit | changement de sens ou de mode seulement par PRET (autonome) | OK |
| 7 | interdit | changement de sens ou de mode seulement par PRET (autonome arrière) | OK |
| 8 | sortie | moteur arrêté implique sens nul | OK |
| 9 | sortie | moteur autorisé implique aucune cause d'arrêt | OK |
| 10 | sortie | mode autonome implique moteur autorisé (DEL Y2 seulement en marche) | OK |
| 11 | sortie | le son continu n'existe qu'en URGENCE | OK |
| 12 | toujours | PANNE mène à DEFAUT sauf en URGENCE et DEFAUT | OK |
| 13 | interdit | URGENCE ne se quitte que vers PRET | OK |
| 14 | retour | aucun état piège : PRET reste atteignable | OK |
| 15 | accessible | tous les états sont accessibles | OK |

Aucun invariant n'a été ajouté par l'équipe.

Version fautive conservée : fichier `hote/automate/automate_fautif.json`, contre-exemple :

```
INVARIANT : « aucune reprise directe d'un arret ou d'un defaut vers MANUEL ou AUTONOME » : transition interdite DEFAUT --ACQUIT--> MANUEL_AV (transition n. 15)
contre-exemple : INIT --PANNE--> DEFAUT --ACQUIT--> MANUEL_AV
suite d'entrees : PANNE ACQUIT
RESULTAT : ECHEC — 1 erreur(s), 0 avis
```

Correspondance entre les événements de la file et les entrées du modèle
(traduction faite dans `fsm.c`) :

| Événement, garde | Entrée du modèle |
|---|---|
| `EV_ESTOP` | ESTOP |
| `EV_USER` à l'arrêt (PRET) | DEM_MAN_AV / DEM_MAN_AR / DEM_AUTO_AV / DEM_AUTO_AR (selon le mode et le prochain sens) |
| `EV_USER` en marche | USER_ARRET |
| `EV_TOUCH`, ou touche Fn acquittant un arrêt | ACQUIT |
| `EV_PIR` (mouvement détecté) | OBSTACLE |
| `EV_DEFAUT` | PANNE |
| `EV_THERMIQUE` | THERMIQUE |
| Commutateur feu rouge (SW1) | FEU |
| `EV_FIN` | FIN_TRAJET |
| Fin de l'initialisation (`fsm_init_fin`) | INIT_OK |

Comparaison des traces (au moins trois séquences) :

| Séquence | Pas | Hôte Windows | Hôte Linux | Cible (commande `g`) |
|---|---|---|---|---|
| sequence1.txt | 8 | traces identiques (9 lignes) |  | |
| sequence2.txt | 10 | traces identiques (11 lignes) |  | |
| sequence3.txt | 13 | traces identiques (14 lignes) |  | |
| sequence4.txt | 15 | traces identiques (16 lignes) |  | |

## Partie II — File d'événements et sections critiques (L5-A)

| Question | Réponse de l'équipe | Preuve |
|---|---|---|
| Producteurs (gestionnaires) et consommateur | Producteurs : la boucle principale (boutons, commutateurs, touches, vitesse, consigne, environnement, télémétrie, défauts), à partir des drapeaux levés par les gestionnaires E-Stop, PIR et THI ; la rafale de test `e` pousse aussi depuis le gestionnaire EXTI15. Consommateur : la boucle principale (`evq_pop`, puis `fsm_traiter`). | `Core/Src/main.c` |
| Instructions placées dans la section critique | `crit_entrer` lit PRIMASK (`mrs r0, primask`) puis masque (`cpsid i`) ; `crit_sortir` rend à PRIMASK sa valeur d'avant (`msr primask, r0`). Dedans : la lecture et la mise à jour des indices de tête et de queue, du compteur, du total, de l'occupation maximale, et la copie de l'élément. | `Core/Src/crit.s`, `Core/Src/evq.c` |
| Politique de débordement retenue, et pourquoi | Un `push` refusé quand la file est pleine : il est compté (`debordements`) et la file n'est jamais corrompue. Capacité 32 événements, plus 8 places réservées aux événements prioritaires (E-Stop et DEFAUT). | `Core/Src/evq.c` |
| Mécanisme de garantie pour E-Stop et défaut | Réserve de 8 places : E-Stop et DEFAUT sont acceptés jusqu'à 40 événements, les autres jusqu'à 32. De plus, le gestionnaire E-Stop coupe le moteur et allume l'avertisseur directement, sans passer par la file. | `Core/Src/evq.c`, `Core/Src/estop.s` |
| `crit_autotest` (commande `c`) : cas réussis | Cinq cas ; commande `c` démontrée au TA à la démonstration | `Core/Src/crit_test.c` |
| `crit_max_cycles` relevé (repos, scénario S3, rafale) | 144 à 145 cycles sur tout le log du 24 nov. (limite : 200) ; scénario S3 et rafale : 51 à 52 cycles sur tout le log du 1er déc. | `98080fff-puttylog.txt`, `44ccadb9-puttylog1.txt` |
| `evq_max` relevé (repos, scénario S3, rafale) | 2 à 3 événements sur tout le log du 24 nov. (capacité : 32) ; scénario S3 et rafale : 32 (file pleine) dans le log du 1er déc. | `98080fff-puttylog.txt`, `44ccadb9-puttylog1.txt` |
| Rafale `e` : événements acceptés, refusés, consommés | Log du 1er déc. : `evq_debordements` = 24 au total (trois saturations de 8 refus), occupation maximale 32 ; autres valeurs non consignées | `44ccadb9-puttylog1.txt` |
| Délai de E-Stop pendant une rafale | Mesuré à la démonstration, validé par le TA (valeurs non consignées) | |

## Partie II — Réglage du régulateur

Consigner chaque essai, y compris ceux qui échouent : c'est la justification
des gains retenus.

| Essai | Kp (Q8) | Ki (Q8) | Consigne (tr/min) | Vitesse à 2 s | Erreur (%) | Dépassement | Observation |
|---|---|---|---|---|---|---|---|
| 1 | 26 | 26 | 150, 250, 100, 200 | 150,8 / 249,5 / 100,3 / 198,1 | +0,5 / −0,2 / +0,3 / −0,9 | | Valeurs de départ de `projet.h` ; erreurs relevées dans `44ccadb9-puttylog1.txt` (premier trajet, 2 s après chaque changement de segment) |
| | | | | | | | |

Gains retenus : Kp = `26`, Ki = `26` — raison : valeurs de départ conservées, aucun réglage n'a été jugé nécessaire ; l'erreur à 2 s relevée dans le log reste sous 1 % sur les quatre segments du premier trajet.

## Partie II — Relevés de la partie II

| Essai | Relevé | Valeur | Preuve (fichier) |
|---|---|---|---|
| T13 | Distance aux changements de segment (20, 60, 75) et à la fin (105) | 20,4 / 60,5 / 75,4 tours au premier passage, 20,4 / 60,0 / 75,1 au second ; fin à 105,0 tours (trames toutes les 200 ms, donc précision d'environ 1 tour) | `44ccadb9-puttylog1.txt` |
| T13 | Reprise après un arrêt au feu rouge : distance avant / après | Feu rouge : 18,8 tours avant et 18,8 après ; obstacle : 35,2 avant et 35,2 après (le trajet reprend où il s'était arrêté) | `44ccadb9-puttylog1.txt` |
| T14 | Erreur 2 s après chaque changement de consigne (quatre segments) | Consignes 150 / 250 / 100 / 200 tr/min : vitesses 150,8 / 249,5 / 100,3 / 198,1 ; erreurs +0,5 / −0,2 / +0,3 / −0,9 % | `44ccadb9-puttylog1.txt` |
| T14 | Plafond abaissé pendant S2 : commande et vitesse | Plafond à 10 % : commande ramenée à 10 %, vitesse stabilisée à 32,9 tr/min (elle était de 355 tr/min avant) | `44ccadb9-puttylog1.txt` |
| T15 | Délai entre la commande `s` et l'état DÉFAUT | Essai fait et montré au TA pendant la démo du 1 déc. 2026 | Démo du 1 déc. 2026 |
| T15 | Délai entre la commande `n` et l'état DÉFAUT | Essai fait et montré au TA pendant la démo du 1 déc. 2026 | Démo du 1 déc. 2026 |
| T16 | Limitation à 42,0 °C ; arrêt à 52,0 °C ; sortie à 25,0 °C | Limitation (niveau 1) 78 ms après l'injection de 42,0 °C ; arrêt THERMIQUE 61 ms après 52,0 °C ; retour normal (niveau 0) 64 ms après 25,0 °C | `44ccadb9-puttylog1.txt` |
| T18 | Initialisation : durée de INIT, ressources vérifiées | INIT dure entre 232 et 432 ms (état INIT dans la trame à 232 ms, PRÊT dans celle à 432 ms ; trames toutes les 200 ms) ; ressources vues : `I,5,2D,38,39,3E,5A` | `44ccadb9-puttylog1.txt` |
| T18 | Démarrage avec un module absent (commande `d`) | Commande `d` : écran simulé absent environ 2 s (défaut du LCD à 17,375 s, rétabli à 19,310 s, soit 1 935 ms), sans RESET. Un démarrage est aussi passé directement à l'état DEFAUT (code 1) à 432 ms | `44ccadb9-puttylog1.txt` |

## Partie II — Portage (L5-C)

| | Windows x86-64 | Linux x86-64 | STM32 |
|---|---|---|---|
| Compilateur et version | gcc 15.2.0 (Rev13, MSYS2 UCRT64) |  | arm-none-eabi-gcc 14.3.1 (GNU Tools for STM32 14.3.rel1.20251027-0700, STM32CubeIDE 2.2.0) |
| Options | `-std=gnu11 -Wall -Wextra -O0 -g` |  | `-mcpu=cortex-m33 -std=gnu11 -Wall -Wextra`, `-O2` (niveau d'optimisation final) |
| Tailles : `int`, `long`, pointeur, `size_t` | 4, 4, 8, 8 octets |  | 4, 4, 4, 4 octets |
| Fichiers remplacés (couche d'adaptation) | `crit_hote.c` remplace `crit.s` (`evq.c` appelle `crit_entrer` et `crit_sortir`) |  | aucun |
| `test_evq` / `test_tableau` | 18 cas, 0 échec / 23 cas, 0 échec |  | commandes `q` et `f` : `Q,echecs=0` et `F,echecs=0` (démonstration, validé par le TA) |
| `test_trajet` / `test_regul` / `test_surv` | `test_trajet` : 21 cas, 0 échec ; `test_regul` : 20 cas, 0 échec ; `test_surv` : 45 cas, 0 échec |  | — |
| `test_automate` (traces) | 4 séquences, 0 écart |  | commande `g` : `G,echecs=0,somme=43985C1A` (log du 1er déc.) |
| Rejeu de la trace du scénario `…` | | | |
| Rejeu de la trace du scénario `…` | | | |

Différences observées et explication :

## Partie II — Décision collective et désaccord (L5-D)

Décision technique prise en équipe :

| Élément | Contenu |
|---|---|
| Question à trancher | Comment empêcher le capteur de mouvement (PIR) de se déclencher dès qu'on s'approche de la carte pendant les essais |
| Options envisagées | Couvrir le capteur avec un bout de papier |
| Critères | Que le capteur ne s'active plus au moindre mouvement |
| Choix et raison | Un bout de papier placé sur le capteur, choisi ensemble ; raison : le capteur s'activait dès qu'on faisait un petit mouvement |
| Résultat observé après coup | Le capteur ne s'active plus quand on s'approche de la carte |

Désaccord (réel, ou scénario de `dossier/scenario_desaccord.md`) :

| Élément | Contenu |
|---|---|
| Objet du désaccord | Format de la vidéo de présentation : une seule vidéo longue montrant tous les scénarios, ou plusieurs courtes, une par scénario |
| Position de chacun | Rawda : une seule vidéo longue. Alice : plusieurs vidéos courtes |
| Démarche suivie | Discussion entre les deux membres, puis compromis |
| Issue | Deux vidéos de durée moyenne, parce que c'est plus facile à monter. Désaccord réglé |

## Partie II — Séances

### Séance 2 — date : 24 nov. 2026 (démonstration intermédiaire, partie I)

- Objectifs :
- Réalisé :
- Problèmes rencontrés, hypothèses, essais :
- Validations Git (auteur, identifiant, objet) :
- À faire avant la séance 3 :

### Entre les séances 2 et 3

- Réalisé : code de la partie II (trajet, régulateur, surveillances, mode essai) et essais hôte ; second trajet `TRAJET_2` et ses 3 cas de test dans `test_trajet.c` (21 cas au total) ; table des touches relevée ; compilation avec `-Wall -Wextra` sans avertissement ; jalon J3 déposé le 25 nov. sur Brightspace et dans Git.
- Validations Git : `44b32af` (code final)

### Séance 3 — date : 1er déc. 2026

- Objectifs :
- Réalisé :
- Problèmes rencontrés, hypothèses, essais :
- Validations Git :
- À faire avant la démonstration finale :

### Démonstration finale — date : 1er déc. 2026

- Scénarios S1 à S5 : résultat de chacun : tous conformes, validés par le TA à la démonstration du 1er déc.
- Questions posées et réponses à approfondir dans le rapport :

## Vidéo de présentation (énoncé, section 7.2)

Durée visée : 7 à 10 minutes. Filmer les scénarios dès qu'ils fonctionnent, sans attendre la veille de la remise.

| Séquence | Durée prévue | Qui parle | Ce qui est montré (véhicule, afficheur, télémétrie, code) | Tournée le |
|---|---|---|---|---|
| Présentation de l'équipe, du véhicule et de l'architecture | 1 min | | | |
| Démonstration : conduite manuelle, trajet autonome, arrêt et reprise, E-Stop, défaut injecté | 4 min | | | |
| Explication technique du membre A : `…` | 1 min 30 | | | |
| Explication technique du membre B : `…` | 1 min 30 | | | |
| Bilan : limites, ce qui serait fait autrement | 1 min | | | |

Durée finale : `…` — fichier ou lien : `…` — outils de montage : CapCut

## Sources et outils

| Source ou outil | Usage |
|---|---|
| Compléments du laboratoire 4 et du projet | Base du projet (CEG3536_Projet_Complement.zip) |
| Outil `automate.py` | Vérification, génération du C et comparaison des traces de l'automate |
| Corrigé du laboratoire 3 (le cas échéant) | |
| Fiches techniques, manuel | |
| Outils d'IA générative (outil, version, usage) ou « aucun usage » | Claude (Anthropic), modèle Sonnet 5.5 :aide à la préparation des essais, de certaines parties du code  et de la documentation. |
