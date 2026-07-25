/**
* @file /home/roger/Nextcloud/Documents/Linux_kunheim/Cours/Mercred_2025_2026/Application_Brasserie_18_5/Application_Brasserie_18_5.ino
*
* @mainpage Logiciel de contrôle de la température et de la durée des paliers pour une unité de brassage de bière

* @section description Description
*Le système consiste en un microcontrôleur ESP32 (Firebeetle), de la mesure de la température par une
*sonde PT100 ou une sonde DS12B20 et du contrôle du chauffage par un relais électronique.
*Associé au système est le périphérique carte de contôle pour imprimante 3D comprenant comme éléments
*un afficheur graphique, un encodeur rotatif, un lecteur de carte SD et un bouton poussoir.
*Le logiciel gère plusieurs séquences de brassage comprenant 4 paliers dont la température et la durée 
*peuvent être fixées.
*
* @section circuit Circuit
* - Red LED connected to pin D2.
* - Momentary push button connected to pin D3.
*
* @section libraries Libraries
* - ????
*
* @section notes Notes
* - Modification version 15 : Ajout de paramètres PID pour avoir une régulation agressive si la différence
*   entre température mesurée et Consigne est plus grande qu'une valeur spécifiée et une régulation plus
*   modérée quand la différence devient plus petite. Le valeur Kp, Ki, Kd pour les deux modes, ainsi que
*   la valeur de la différence sont enrégistrées sur la carte SD dans le fichier /param.txt
* - Ajout du code pour la mesure de la température par sonde PT100

* - Modification version 17 :
* - Ajout du menu de sélection pour les modules de calibration
* - Ajout du module de calibration RTC
* - Ajout du module de définition du tableau LUT (linéarisation ADC)
* - Ajout du module de mesure et calcul des paramètres pente et ordonnée à l'origine pour la droite de régression
*   pour la sonde PT100

* - Modification version 18 :
* - Ajout d'une température initiale
* - Mise en mémoire SPIFF et lecture de la mémoire des valeurs suivantes :
*   - Ajout de la température initiale
*   - Ajout des paramètres pour la sonde PT100 : pente et ordonnée à l'origine
*   - Correction du bug changement de régime PID enlever la fonction abs()
*
* - Modification version 18_5 :
* - Modification du PID
* - Les paramètres du PID sont dans une ligne de texte sur la carte SD :
*   - Le nom du fichier est param.txt
*   - Les valeurs sont Kp, Ki, Kd pour la phase 1 suivis de Kp, Ki, Kd pour la phase 2 et finalement le Delta 
*     de la Température de passage de la phase 1 à la phase 2 les valeurs sont séparées par des ";"
*   - Exemple 50.0;0.7;0.0;600.0;0.5;0.0;2.0
*   - Les paramètres sont lus au démarrage et utilisés pour le cycle
*   - Dans la version 18_5 nous ajoutons une valeur supplémentaire pour le démarrage de la phase 1 
*   - Avant ce delta de température, le chauffage tourne à plein régime
*
* @section todo TODO
* - Ajout du systéme de sécurité
* - Ajout de la connexion WIFi
* - Revoir la mesure par la PT100 en ne linéarisant pas l'ADC, mais en évitant la bas de la plage de mesure
*   qui pose problème, le reste étant linéaire. L'ampli opérationnel nous permet de changer la valeur en conséquence
*
* @section author Author
* - Première version Roger Zink pour club informatique Linux Kunheim le 13/01/2023.
* - Dernière modification par Roger Zink le 12/01/2026.
*
* Copyright
*/

#include <Arduino.h>
#include <U8g2lib.h>
#include "EEPROM.h"
#include <FS.h>
#include <SPIFFS.h>
#include <OneWire.h>


#ifdef U8X8_HAVE_HW_SPI
#include <SPI.h>
#endif

#ifdef U8X8_HAVE_HW_I2C
#include <Wire.h>
#endif

#define PROG_NAME "Application_Brasserie_18_5" ///< Nom du programme

//#define PT100           ///< si défini la sonde PT100 est utilisée si non c'est la sonde DS18B20
#define EEPROM_SIZE 12  ///< Taille d'un enrégistrement en EEPROM
#define MENU_ITEMS 4    ///< Nombre d'éléments pour l'affichage du menu paramètres (nombre de lignes)
#define CONS_VAL 5      ///< Nombre maximum de palier par séquence

// Définition des GPIO pour l'encodeur
/*#define ENC_A  26     //26        ///< GPIO26
#define ENC_B  27     //25        ///< GPIO25
#define ENC_BTN  34   //27      ///< GPIO27
*/
#define ENC_A  26     //26        ///< GPIO26
#define ENC_B  25     //25        ///< GPIO25
#define ENC_BTN  27   //27      ///< GPIO27

#define STARTBUTTON 4   ///< GPIO4

/// Formatage de l'espace SPIFFS si non formaté, n'est en principe utilisé qu'une seule fois
#define FORMAT_SPIFFS_IF_FAILED true

/**
@brief Création d'une instance u8g2 de la classe U8G2_ST7920_128X64_1_SW_SPI et définition des GPIO

 - Afficheur avec un contrôleur ST7920
 - Taille de l'afficheur 128 x 64 points (largeur x  hauteur)
 - connecté par un interface software SPI (voir les paramètres du SPI ci dessous)

@param[in] U8G2_R0    Pas de rotation, mode paysage  
@param[in] clock      GPIO18

@param[in] CS         GPIO05
@param[in] reset      Utilliser U8X8_PIN_NONE si la broche reset pin nest pas connectée
@return u8g2 une instance de la classe U8G2_ST7920_128X64_1_SW_SPI
*/
U8G2_ST7920_128X64_1_SW_SPI u8g2(U8G2_R0, /* clock=*/18, /* data=*/23, /* CS=*/5, /* reset=*/U8X8_PIN_NONE);

/**
@brief Initialisation de l'interface I2C sur laquelle est connecté la sonde de température DS18B20

(une résistance de 4,7K doir connecter le GPIO vers 3.3V)
@param[in] GPIO15 ligne de données
@return Une instance de la classe OneWire pour la sonde de température
*/
OneWire  ds(15);

/**
* @struct seqData
* @brief Structure contenant l'état du system elle est stockée dans l'EEPROM et mise à jour toutes les minutes pendant le cycle de brassage
*/
struct seqData {
  /** 
  @brief État du système
   - false (0) démarrage d'une nouvelle séquence
   - true  (1) redémarrage après arrêt par panne de courant
  */
  bool state;         
  uint8_t lastseq;    ///< Numéro de séquence utilisée
  uint8_t statenum;   ///< Palier actuel
  uint8_t stateTime;  ///< Temps écoulé du palier actuel
  uint8_t totalSeq;   ///< Nombre de séquences enrégistrées
};


// Variables

// Pour les consignes de température et de durée de la séquence sélectionnée et active
uint8_t temp_strings[CONS_VAL];
uint8_t duree_strings[CONS_VAL];

// Variables pour la période de stabilisation
bool editMode = false;
uint8_t tempBase;

// paramètres pour la conversion de la valeur ADC en température
float pente = 1.1234, ordOrigine = 8.5678;

// Variables pour le compteur durée du Palier
unsigned long looptime, intdelay = millis();            ///< Palier temps écoulé en millisecondes, ?????
unsigned long moduloMs = 0;                             ///< Palier Calcul du temps écoulé (modulo secondes)

// Variables de comparaison pour mise en EEPROM de l'état
uint8_t dureePalierSec = 0;                             ///< Durée
uint8_t actuelPalier = 1;                               ///< Numéro de palier

uint8_t menu_current = 0, currentSeq = 1;               ///< ????, Séquence sélectionnée
bool modified = false, trigger = true, setTD = false;   ///<
int incomingByte = 0;                                   ///<
int numvalue = 0;                                       ///<
char cstr[3];                                           ///<
uint8_t counter = 0;                                    ///<
int8_t selection = 100, encResult = 1;                  ///< ???, Résultat de la lecture de l'encodeur
int encoder0Pos = 0;                                    ///<
uint8_t totalSeq = 3, oldSeq = 0;                       ///< Nombre total de séquences, 

boolean activerTemporisation = true;                   ///<

boolean calMode = true;                                ///< En mode calibration

uint8_t draw_state = 0;                                 ///<

float temp_mesuree;                                     ///< température actuelle mesurée

seqData valeurInitiale;                                 ///< contient les valeurs initiales lues dans l'EEPROM

// pid variables
boolean firstRun = true;                                ///<
boolean variationTemp = true;                           ///< = 1 si consigne température palier > palier -1, 0 si <

// variables pour enrégistrement sur la carte SD
unsigned long lastSDTime;                               ///< compteur pour enrégistrement sur carte SD
unsigned long saveSDDelay = 30000;                      ///< Fréquence d'enrégistrement sur carte SD em msec

// Inclusion des autres onglets dans le programme principal
#include "storage.h"
#include "SDCard.h"
#include "Display_Run.h"
#include "Mesure_Temp_PT100.h"
#include "Mesure_Temp_DS18B20.h"
#include "Display_Setting.h"
#include "MyPID.h"
#include "Func_Settings.h"
#include "Calibration.h"
#include "Menu_Calibration.h"
#include "Modification_ADC_PT100.h"

// Fonctions

/** 
@brief initialisation des paramètres de l'afficheur

 - Définition de la police de caractère et de sa taille\n
   <b>setFont(u8g2_font_resoledbold_tr)</b>\n
   Taille 6x10 points (largeur x hauteur)
   <img src="Font.png" align="right">
 - Définition du haut et bas de la police de caractères\n
   <b>u8g2.setFontRefHeightExtendedText</b>\n
   la méthode de calcul du haut et du bas de la police courante est la suivante\n
   Haut: la distance maximale au-dessus de la ligne de base pour le glyphe le plus haut "A" et "1"\n
   Bas: la distance maximale en dessous de la ligne de base pour le glyphe le plus bas "g".
 - Définition du mode\n
   <b>setFontMode(1)</b>\n
   Définit si les fonctions de dessin de caractères et de chaînes écriront la couleur d'arrière-plan\n
   mode 0: non transparent\n
   ou non\n
   mode 1: transparent
 - Définition de la couleur\n
   <b>setDrawColor(1)</b>\n
   1: les caractères et graphiques apparaissent en mode plein pas d'arrière plan couleur 
 - Définition de la position de référence pour les fonctions de dessin de caractères et de chaînes\n
   <b>setFontPosTop()</b>\n
   Dans ce cas en haut à gauche 
 - Définition de la direction de dessin de toutes les chaînes ou glyphes\n
   <b>setFontDirection(0)</b>\n
   0: horizontal de gauche à droite
*/
void u8g2_prepare(void) {
  //u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.setFont(u8g2_font_resoledbold_tr);
  //u8g2.setFont(u8g2_font_helvB08_tf);
  u8g2.setFontRefHeightExtendedText();
  u8g2.setFontMode(1);
  u8g2.setDrawColor(1);
  u8g2.setFontPosTop();
  u8g2.setFontDirection(0);     
}

void setup(void) {
  Serial.begin(115200);
  Serial.println();
  Serial.println(PROG_NAME);
  Serial.println();
  
  u8g2.begin();
  u8g2_prepare();
  

  /// Montage du système de fichiers SPIFFS en mode formatage si non existant
  if(!SPIFFS.begin(FORMAT_SPIFFS_IF_FAILED)){
    Serial.println("SPIFFS Mount Failed");
    return;
  }
  
  /// Montage du système de fichiers SPIFFS en mode formatage si existant 
  if (SPIFFS.begin()) {
    Serial.println(F("SPIFFS system mounted with success"));
  } else {
    Serial.println(F("An Error has occurred while mounting SPIFFS"));
  }
  
  /// Définition des GPIOS de l'encodeur en entrées
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(ENC_BTN, INPUT_PULLUP);
  pinMode(STARTBUTTON, INPUT_PULLUP);
  pinMode(RelayPin, OUTPUT);
  digitalWrite(RelayPin, HIGH);
  pinMode(SD_CS_PIN, OUTPUT);
  
  /// Définition des Interruptions générées par l'encodeur
  attachInterrupt(digitalPinToInterrupt(ENC_A), read_encoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), read_encoder, CHANGE);
  
  /// Définition des paramètres de l'ADC, si utilisé
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
    
  /// Lecture des valeurs initiales dans l'EEPROM
  valeurInitiale = readEEPROM();
  currentSeq = valeurInitiale.lastseq;
  totalSeq = valeurInitiale.totalSeq;
  
  /// Lecture des données dans le système de fichier SPIFFS pour la séquence active
  readFromFile(currentSeq);
  
  
  if (!digitalRead(STARTBUTTON)){
    valeurInitiale.state = false;
  }
  
  do {
    delay(250);
  }while (!digitalRead(STARTBUTTON));
  delay(250);
  
  initSDCard();
  
  /// If the data.txt file doesn't exist
  /// Create a file on the SD card and write the data labels
  File file = SD.open("/data.txt");
  Serial.println(valeurInitiale.state);
  if(!file) {
    Serial.println("Le fichier /data.txt n'existe pas");
    Serial.println("Creation du fichier...");
    writeFile(SD, "/data.txt", "Temps;consigne;Temperature;PID \r\n");
  }
  else {
    if (valeurInitiale.state == false) {
      Serial.println("Le fichier /data.txt existe");
      Serial.println("Effacer ce fichier");  
      deleteFile(SD, "/data.txt");
      Serial.println("Recréer le fichier /data.txt...");
      writeFile(SD, "/data.txt", "Temps;consigne;Temperature;PID \r\n");
    }
  }
  file.close();
  
  //counter = duree_strings[valeurInitiale.statenum];
  //valeurInitiale.stateTime = 0;
  
  /// Initialisation du PID  
  windowStartTime = millis();
  //tell the PID to range between 0 and the full window size
  myPID.SetOutputLimits(0, WindowSize);
  //turn the PID on
  myPID.SetMode(AUTOMATIC);
  
  File paramFile = SD.open("/param.txt");
  if(!paramFile) 
    Serial.println("Le fichier /param.txt n'existe pas");
  else {
    dataMessage = "";
    Serial.print("Read from file: /param.txt");
    while(paramFile.available()){
      dataMessage = dataMessage + (char) paramFile.read();
    }
    parseParam(dataMessage);
    myPID.SetTunings(Kp, Ki, Kd, P_ON_M);
  }
  paramFile.close();
  Serial.println();
  
  /// - Affichage dans moniteur des paramètres du PID lus sur la carte SD et utilisés
  Serial.println("Paramètres PID");
  Serial.println("==============");
  Serial.print("Kp = ");
  Serial.println(Kp);
  Serial.print("Ki = ");
  Serial.println(Ki);
  Serial.print("Kd = ");
  Serial.println(Kd);
  Serial.println();

  Serial.println("Paramètres PID1");
  Serial.println("===============");
  Serial.print("Kp1 = ");
  Serial.println(Kp1);
  Serial.print("Ki1 = ");
  Serial.println(Ki1);
  Serial.print("Kd1 = ");
  Serial.println(Kd1);
  Serial.println();
  
  Serial.println("Paramètres Différence");
  Serial.println("=====================");
  Serial.print("Différence = ");
  Serial.println(gapVal);
  Serial.println();

  Serial.println("Paramètre démarrage PID");
  Serial.println("=======================");
  Serial.print("Démarage à consigne - ");
  Serial.println(pidVal);
  Serial.println();
  
  Serial.println("Paramètres PID utilisés");
  Serial.println("=======================");
  Serial.print("Kp = ");
  Serial.println(myPID.GetKp());
  Serial.print("Ki = ");
  Serial.println(myPID.GetKi());
  Serial.print("Kd = ");
  Serial.println(myPID.GetKd());
  Serial.println();

  readTabSD();

  /// Si bouton Start appuyé depuis plus de 20 secondes entrer dans le mode calibration
  if (!digitalRead(STARTBUTTON)){
    long waitCal = millis();
    calMode = false;
    do {
      if (millis() >= (waitCal + 20000))
        calMode = true;
        searchDS18B20();
    }while (!digitalRead(STARTBUTTON));
  }
  
  configFromFile();
  
  Serial.println();
  Serial.print("ADC_LUT Size = ");
  Serial.println(sizeof(ADC_LUT));
  Serial.print("float pente length = ");
  Serial.println(sizeof(pente));
  configToFile();
  Serial.println();
  Serial.println("ici");
  configFromFile();
}  

void loop(void) {

/// Entrée en mode calibration
/*  while (calMode) {
    Serial.println("Calibrating mode");
    //display_cal_menu();
    Menu_Calibration();
  }
*/
/// Entrée en mode base si le système ne s'est pas mis en mode arrêt par coupure de courant
  //valeurInitiale.state = false;
  if (!valeurInitiale.state) {
    functionBasic();
  }

  /*
  Serial.println("Boucle sans fin");
  do {
    
  }
  while (true);
  */
  
  //calMode = true;

/// Entrée en mode setting si le système ne s'est pas mis en mode arrêt par coupure de courant

  while (!valeurInitiale.state) {
    functionSetting();
  }
  
  /// Entrée en mode mise en route de la séquence ou reprise au point d'arrêt en cas de coupure du courant
  /// Initialisation de la séquence au premier palier (uniquement exécuté à la première entrée) 
  if (firstRun == true) {
    //valeurInitiale.statenum = 1;
    Serial.print("/sequence = ");
    Serial.print(valeurInitiale.lastseq);
    Serial.print(" /palier = ");
    Serial.print(valeurInitiale.statenum);
    Serial.print(" /duree palier = ");
    Serial.print(valeurInitiale.stateTime);
    Serial.print(" /total des séquences = ");
    Serial.print(valeurInitiale.totalSeq);
    Serial.println();
    
    
    Setpoint = temp_strings[valeurInitiale.statenum-1];
    windowStartTime = millis();
    firstRun = false;
    looptime = millis() - ((valeurInitiale.stateTime) * 60000);
    if (valeurInitiale.stateTime >= duree_strings[valeurInitiale.statenum-1] ) {
      valeurInitiale.statenum++;
      Setpoint = temp_strings[valeurInitiale.statenum-1];
      looptime = millis();
    }
    //Serial.println(looptime);
    doSave();
  }
  
  #ifndef PT100
    searchDS18B20();
  #endif
  
  /// Mesure
  #ifdef PT100
  temp_mesuree = PT_Mesure_Temp()* pente + ordOrigine;
  #else
  temp_mesuree = DS_Mesure_Temp();
  #endif
  
  if ((millis() - lastSDTime) >= saveSDDelay) {
  
    /// Concatenate all info separated by semicolon
    dataMessage = String(millis()/1000) + ";" + String(Setpoint) + ";"
    + String(temp_mesuree) + ";" + String(Output) + "\r\n";
    dataMessage.replace('.' , ',');
    Serial.print("Saving data: ");
    Serial.print(dataMessage);

    /// Append the data to file
    appendFile(SD, "/data.txt", dataMessage.c_str());

    lastSDTime = millis();
  }
  
  /// Passage de la valeur de la température en entrée au régulateur PID
  Input = temp_mesuree;
  
  if((Setpoint - Input) < gapVal){
    myPID.SetTunings(Kp1, Ki1, Kd1, P_ON_M);
  }  
  else{
    myPID.SetTunings(Kp, Ki, Kd, P_ON_M);
  }
  
      
  if (activerTemporisation) {
    looptime = millis();
    if (variationTemp) {
      if (temp_mesuree >= temp_strings[valeurInitiale.statenum-1]) {
        Serial.println("*1*");
        activerTemporisation = false;
      }
    }
    else {
      if (temp_mesuree <= temp_strings[valeurInitiale.statenum-1]) {
        Serial.println("*2*");
        activerTemporisation = false;
      }
    }
  }
  else {
    valeurInitiale.stateTime = (millis() - looptime) / 60000;
    if (valeurInitiale.statenum > actuelPalier) {
      actuelPalier = valeurInitiale.statenum;
      dureePalierSec = 0;
    }
  }
  
  if (valeurInitiale.stateTime > dureePalierSec) {
    dureePalierSec = valeurInitiale.stateTime;
    actuelPalier = valeurInitiale.statenum;
    writeEEPROM(valeurInitiale);
    Serial.print("/palier = ");
    Serial.print(valeurInitiale.statenum);
    Serial.print(" /duree palier = ");
    Serial.print(valeurInitiale.stateTime);
    Serial.println();
  }
  moduloMs = ((millis() - looptime) % 60000) / 1000;
  
  //
  if (valeurInitiale.stateTime >= duree_strings[valeurInitiale.statenum - 1]) {
      valeurInitiale.statenum ++;
      valeurInitiale.stateTime = 0;
      Setpoint = temp_strings[valeurInitiale.statenum-1];
      looptime = millis();
      activerTemporisation = true;
      
      if (temp_mesuree <= temp_strings[valeurInitiale.statenum-1])
        variationTemp = true;
      else
        variationTemp = false;
  
      if (valeurInitiale.statenum >= 6) {
        digitalWrite(RelayPin, HIGH);
        Serial.println("Fin de séquence");
        valeurInitiale.state = 0;
        doSave();      
        u8g2.firstPage();
        do {
          u8g2.drawStr(0, 50, "   Fin de sequence");
          u8g2.nextPage();
          delay(100);
        }while (true);
      }
  }
  
  /// affichage de tous les paramètres (consignes et actuels)
  display_run();

  /// Lancement du régulateur PID
  myPID.Compute();
  
  if((Setpoint - Input) > pidVal)
    Output = 5000.0;
  
  //Serial.print("Output value = ");
  //Serial.println(Output, 1);
  //Serial.println("-------------------------------");
  
  /// Contrôle du relais
  if (millis() - windowStartTime >= WindowSize)
    windowStartTime = millis();
    
  if (Output <= millis() - windowStartTime) 
    digitalWrite(RelayPin, HIGH);
  else 
    digitalWrite(RelayPin, LOW);
  
}
