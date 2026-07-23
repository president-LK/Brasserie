//#include "esp32-hal.h"
//#include "esp32-hal-gpio.h"
//#include "HardwareSerial.h"
#include <WiFi.h>
#include "time.h"
#include <DS3231.h>
#include <driver/dac.h>

int   calMes[2] = {};         ///< [0] Première température mesurée, [1] Deuxième température mesurée (points ADC) <PT100>
float calRef[2] = {};         ///< [0] Première température mesurée, [1] Deuxième température mesurée (float °C) <DS18B20>
float meanDs;                 ///< valeur moyenne de la température mesurée (°C) <DS18B20>
float meanPt;                 ///< valeur moyenne de la température mesurée (points ADC) <PT100>
float resolution;             ///< valeur de la pente de la droite de régression


/**
* @file /home/roger/Nextcloud/Documents/Linux_kunheim/Cours/Sessions_2022_2023/Controleur_brasseur/Logiciel_Application/Application_Brasserie_18/Calibration.h
*
*
* @brief Modules de calibrage
*
* - RT clock DS3231\n
* - LTU pour correction de la linéarité de l'ADC\n
* - PT100 pente et ordonnée à l'origine\n\n
*.
* L'appui sur la touche "Settings" pendant la mise en route pour plus de 20 secondes appelle un menu donnant accès à ces modules
*/


/**
@brief Module de mise à jour du module RTC DS3231

Le module communique avec un serveur temps ntp (Network Time Protocol) et initialise le module RTC DS3231.

  - Pour cela il faut se connecter à internet et donc sur le serveur dans notre cas "pool.ntp.org" c'est le plus utilisé
  - pour se connecter à internet la fonction utilise la capacité de l'ESP32 pour se connecter par wifi à un réseau local
  - Il faut donc être à proximité d'une boxe internet et connaître son SSID et son mot de passe de connexion
    - Ces deux paramètres doivent se trouver sur la carte SD dans un fichier "wifi.txt"
    - ce fichier peut être édité pour contenir les deux paramètres sous le format SSID;MDP
    - Exemple:\n
      AndroidAP4219;e91bf7e5a802
      CXNK004B35EB_2GEXT;179adf600791ee74

*/
void SetRTClockDS3231() {
  const char* ssid = "AndroidAP4119"; //"CXNK004B35EB_2GEXT"; // Nom de la box Wi-Fi
  const char* password = "e91bf7e5a902"; //179adf600791ee74"; // MDP de la box Wi-Fi
  
  const String wdaytable[] = {"Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi", "Dimanche"};
  const String wmontable[] = {"janvier", "fevrier", "mars", "avril", "mai", "juin", "juillet"
                              "aout", "septembre", "octobre", "novembre", "decembre"};
  
  byte year, month, date, dOW, hour, minute, second;

  const char* ntpServer = "pool.ntp.org";       // uid du serveur NTP
  const long  gmtOffset_sec = 3600 * 1;         // Offset par rapport au méridien de Grennwitch
  const int   daylightOffset_sec = 3600 * 1;    // Décalage du changement d'horaire
  
  struct tm timeinfo;
  
  String wifiAdd, reDate, reTime, reDay;
  
  // Création de l'instance myRTC
  DS3231 myRTC;

  // Connexion au réseau WIFI
  WiFi.mode(WIFI_STA); // Optional
  WiFi.begin(ssid, password);
  Serial.println("\nConnecting");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }

  Serial.println("\nConnected to the WiFi network");
  Serial.print("Local ESP32 IP: ");
  Serial.println(WiFi.localIP());
  
  wifiAdd = WiFi.localIP().toString();
  Serial.println(wifiAdd);
  char arrayDisplay [wifiAdd.length()+1];
  wifiAdd.toCharArray(arrayDisplay, wifiAdd.length()+1);

  // Configureation du seveur NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  
  // Lexture des infos date et horaire locales
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");

  year   = timeinfo.tm_year + 1900 - 2000; 
  month  = timeinfo.tm_mon + 1;
  date   = timeinfo.tm_mday;
  dOW    = timeinfo.tm_wday;
  hour   = timeinfo.tm_hour;
  minute = timeinfo.tm_min;
  second = timeinfo.tm_sec;
  
  // Mise à jour du module DS3231
  myRTC.setClockMode(false);    // set to 24h
  myRTC.setYear(year);
  myRTC.setMonth(month);
  myRTC.setDate(date);
  myRTC.setDoW(dOW);
  myRTC.setHour(hour);
  myRTC.setMinute(minute);
  myRTC.setSecond(second);
  
  // Arrêter les alarmes
  myRTC.turnOffAlarm(1);
  myRTC.turnOffAlarm(2);
 
  // Affichage de la date et dz l'horaire
  reDay = wdaytable[timeinfo.tm_wday - 1];
  Serial.println(reDay);
  char arrayDay [reDay.length()+1];
  reDay.toCharArray(arrayDay, reDay.length()+1);
  
  reDate = (String) timeinfo.tm_mday + " " + wmontable[timeinfo.tm_mon] + " " + (String) (timeinfo.tm_year + 1900);
  Serial.println(reDate);
  char arrayDate [reDate.length()+1];
  reDate.toCharArray(arrayDate, reDate.length()+1);
  
  reTime = (String) timeinfo.tm_hour + ":" + (String) (timeinfo.tm_min) + ":" + (String) timeinfo.tm_sec;
  Serial.println(reTime);
  char arrayTime [reTime.length()+1];
  reTime.toCharArray(arrayTime, reTime.length()+1);
  
  u8g2.firstPage();
  do {
        u8g2.drawStr(0, 0, "RTC Setting");
        u8g2.drawStr(0, 15, "IP: ");
        u8g2.drawStr(20, 15, arrayDisplay);
        u8g2.drawStr(0, 30, arrayDay);
        u8g2.drawStr(0, 40, arrayDate);
        u8g2.drawStr(0, 50, arrayTime);
        
      } while (u8g2.nextPage());
  do {
  
  }while (true);
}

/**
@brief Module d'affichage des étapes et des valeurs valeurs pour le calcul des paramètres de la droite de régression

  Le calcul des paramètres demande plusieurs étapes d'acquisition de valeurs. La fonction est utilisée par la fonction calTemp()
  - Lecture d'une première paire de valeurs (Référence DS18B20 et de mesure ADC)
  - Lecture d'une première paire de valeurs (Référence DS18B20 et de mesure ADC)
  - Calcul des paramètres à l'aide de la fonction calcCoeff()
  - Affichage du résultat et mise en mémoire EEPROM

  @param[in] cycleCnt   Numéro d'étape (0-2)

*/
void dispVal(int cycleCnt) {
  char buf[10];       ///< buffer pour affichage d'un float (u8g2.drawStr) 
  char cstr[3];       ///< buffer pour affichage d'un integer (u8g2.drawStr) 
  u8g2.firstPage();
  do {
    switch (cycleCnt) {
      case 0:                                       // Affichage de départ, attente d'activation de Startbutton pour la lecture 1
        u8g2.drawStr(10, 0, "PT100 Regression");
        u8g2.drawStr(35, 20, "C");
        u8g2.drawStr(35, 30, "ADC");
        dtostrf(meanDs, 5, 1, buf);
        u8g2.drawStr(0, 20, buf);
        itoa(meanPt, cstr, 10);
        u8g2.drawStr(6, 30, cstr);
        u8g2.drawStr(0, 44, "Appuyer sur Start");
        u8g2.drawStr(0, 53, "pour lecture 1");
        break;
      case 1:                                       // Affichage d'attente d'activation de Startbutton pour la lecture 2
        u8g2.drawStr(10, 0, "PT100 Regression");
        u8g2.drawStr(35, 20, "C");
        u8g2.drawStr(35, 30, "ADC");
        dtostrf(calRef[0], 5, 1, buf);
        u8g2.drawStr(0, 20, buf);
        itoa(calMes[0], cstr, 10);
        u8g2.drawStr(6, 30, cstr);
        u8g2.drawStr(95, 20, "C");
        u8g2.drawStr(95, 30, "ADC");
        dtostrf(meanDs, 5, 1, buf);
        u8g2.drawStr(60, 20, buf);
        itoa(meanPt, cstr, 10);
        u8g2.drawStr(66, 30, cstr);
        u8g2.drawStr(0, 44, "Appuyer sur Start");
        u8g2.drawStr(0, 53, "pour lecture 2");
        break;
      case 2:                                       // Affichage du résultat, attente d'activation de Startbutton pour la sortie du module   
        u8g2.drawStr(10, 0, "PT100 Regression");
        u8g2.drawStr(35, 15, "C");
        u8g2.drawStr(35, 25, "ADC");
        dtostrf(calRef[0], 5, 1, buf);
        u8g2.drawStr(0, 15, buf);
        itoa(calMes[0], cstr, 10);
        u8g2.drawStr(6, 25, cstr);
        u8g2.drawStr(95, 15, "C");
        u8g2.drawStr(95, 25, "ADC");
        dtostrf(calRef[1], 5, 1, buf);
        u8g2.drawStr(60, 15, buf);
        itoa(calMes[1], cstr, 10);
        u8g2.drawStr(66, 25, cstr);
        u8g2.drawStr(0, 35, "Resolution");
        u8g2.drawStr(100, 35, "C");
        dtostrf(resolution, 3, 3, buf);
        u8g2.drawStr(65, 35, buf);
        u8g2.drawStr(0, 44, "Appuyer sur Start");
        u8g2.drawStr(0, 53, "pour terminer");
        break;
      default:
        break;
    }
  } while (u8g2.nextPage());
}

/**
@brief Module de calcul des paramètres pour la formule de régression du capteur PT100

*/
void calcCoeff()  {
  configFromFile();
  resolution = (calRef[1] - calRef[0]) / (calMes[1] - calMes[0]);
  pente = (calRef[1] - calRef[0]) / (calMes[1] - calMes[0]);
  ordOrigine = calRef[1] - (pente * calMes[1]);
      
  Serial.print(pente,4);
  Serial.print(" > ");
  Serial.println(ordOrigine,4);
  configToFile();
}


/**
@brief Module de définition des paramètres pour la formule de régression du capteur PT100

Pour convertir le résultat de la conversion ADC donnée en points ADC en une valeur de la température en °C, 
il faut appliquer une formule y = ax + b, il faut donc déterminer les deux coefficients "a" et "b"

Cette mesure se fait en deux étapes:
 - Mettre les deux sondes dans un récipient contenant de l'eau à une température basse du domaine d'utilisation
    Attendre que les valeurs affichées des deux paramètres soient stables
    En appuyant le bouton "start" une première mesure est faite et mise en mémoire
 - Mettre les deux sondes dans un récipient contenant de l'eau à une température haute du domaine d'utilisation
    Attendre que les valeurs affichées des deux paramètres soient stables
    En appuyant le bouton "start" une deuxième mesure est faite et mise en mémoire
 - Les deux coefficients sont calculés mis en mémoire sous forme de fichier SPIFF

*/    
void calTemp() {
  boolean endCal = true;
  int8_t cycleCnt = 0;
  long nextMes = millis() + 1000;
  do {
    if (millis() >= nextMes) {                        //Calcul de la valeur moyenne des deux mesures DS18B20 et PT100
      meanDs = meanDs + ((DS_Mesure_Temp() - meanDs)/3.0);
      meanPt = meanPt + ((float)(PT_Mesure_Temp() - meanPt)/3.0);
      nextMes = millis() + 1000;
    }
    
    dispVal(cycleCnt);
  
    
    if (!digitalRead(STARTBUTTON)) {                // Validation des étapes par appui sur le Startbutton
      switch (cycleCnt) {
        case 0:
          calMes[cycleCnt] = meanPt;
          calRef[cycleCnt] = meanDs;
          cycleCnt ++;
          break;
        case 1:
          calMes[cycleCnt] = meanPt;
          calRef[cycleCnt] = meanDs;
          calcCoeff();
          cycleCnt ++;
          break;
        case 2:
          endCal = false;
          //mettre valeurs en mémoire dans fichier SPIFF pente et "/data/config"
          break;
        default:
          break;        
      }
    }
    

    do {                                   //Attendre que le bouton soit relaché
      delay(5);
    }while (!digitalRead(STARTBUTTON));
    delay(200);
   
  } while(endCal);
}



/**
@brief Module de génération du tableau LUT pour la linéarisation de l'ADC pe l'ESP32

L'ADC de l'ESP32 n'est pas très linéaire, pour corriger cela il faut générer un tableau de correspondance des valeurs lues et corrigées. 
La méthode est de générer une rampe de 255 valeurs à l'aide du DAC canal 1 et de comparer la mesure lue par le DAC pour créer le tableau
de correction.

Il faut bien entendu relier la sortie du DAC (GPIO25) et l'entrée de l'ADC (GPIO36)
Cela se fait en trois étapes:
 - Mesure de la linéarité le résultat de la mesure se trouve sur la carte SD dans le fichier "/LUT.txt"
 - Calculer les valeurs d'interpolation et Génération du tableau de 4097 valeurs
    Ce calcul se fait à l'aide d'un programme externe sur un PC (Linux de préférence ou Windows). Pour cela il faut copier le fichier 
    "/LUT.txt" de la carte SD sur le PC et démarrer le logiciel "Generateur_Tableau_Linearisation".
    Le résultat se trouve dans un fichier "/table.txt"
 - Enregistrer le tableau sur la carte SD dans le fichier "/table.txt"

*/
void geneLUT() {

  dac_output_enable(DAC_CHANNEL_1);       // GPIO 25
  dac_output_voltage(DAC_CHANNEL_1, 0);
  analogReadResolution(12);
  
  
  for (int k=0; k<4096; k++)
    ADC_LUT[k] = 0;
    
  // Génération de la rampe de 255 valeur su le DAC, mesure de 500 valeurs ADC moyennées
  // et écriture dans le tableau ADC_LUT toutes les 16 valeurs
  for (int j=0; j<500; j++) {
    if (j % 100 == 0) Serial.print(">");
    for (int i=0;i<256;i++) {
      dac_output_voltage(DAC_CHANNEL_1, (i & 0xff));
      delayMicroseconds(100);
      ADC_LUT[i*16] = 0.9 * ADC_LUT[i*16] + 0.1 * analogRead(ADC_PIN);
    }

  }

  Serial.println();

  // Enrégistrement du tableau sur la carte SD dans le fichier "/LUT.txt"
  deleteFile(SD, "/LUT.txt");
  
  Serial.printf("Appending to file: %s\n", "/LUT.txt");
  File file = SD.open("/LUT.txt", FILE_APPEND);
  
  if(!file) {
    Serial.println("Failed to open file for appending");
    return;
  }

  for (int i=0;i<4096;i++) {
    file.print(i);
    file.print(";");
    file.println(ADC_LUT[i]);
  }
  
  file.close();
}


/**
@brief Lecture du fichier "/table.txt" sur la carte SD et mise dans le tableu "LUT"

Le résultat de la linéarisation de l'ADC de l'ESP32 est stocké sur la carte SD. Cette fonction est appelée lors de chaque lancement du système.
Elle lit ce tableau sur la carte SD et l'installe dans le tableau de linéarisation "ADC_LUT"

*/
void readTabSD() {
  for (int i = 0 ; i < 4096; i++)
    ADC_LUT[i] = 0;
    

  Serial.println();
  String inMessage = "";
  char readChar;
  Serial.printf("Read from file: %s\n", "/table.txt");
  File file = SD.open("/table.txt");
  if(!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  
  // Lecture caractére par caractére jusqu'au caractère "," ou arrivée en fin de ligne
  for (int i = 0; i < 4096; i++) {
    do {
      readChar = file.read();
      if ((readChar != ',') && (readChar != -1)) {
        inMessage = inMessage + readChar;
      }
    }while ((readChar != ',') && (readChar != -1));
    
    // Transformation de la chaîne de caractère en entier et écriture dans le tableau "ADC_LUT"
    ADC_LUT[i] = inMessage.toInt();
    inMessage = "";

  }
  file.close();
}

