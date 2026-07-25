#include "HardwareSerial.h"
#include <cstdint>
#include <PID_v1.h>
#define RelayPin 2


// Variables
// Paramètres de contrôle du PID
double Kp = 300.0,                          ///< paramètre proportionnel mode agressif
       Ki = 0.5,                         ///< paramètre intégral mode agressif
       Kd = 0.0;                          ///< paramètre différentiel mode agressif

double Kp1 = 600.0,                         ///< paramètre proportionnel mode modéré
       Ki1 = 0.5,                        ///< paramètre intégral mode modéré
       Kd1 = 0.0;                           ///< paramètre différentiel mode modéré

double gapVal = 2.0;                      ///< Différence entre température et consigne pour le passage d'un mode à l'autre

double pidVal = 4.0;                      ///< Différence entre température et consigne pour le démarrage effectif du contrôle pid

// Variables d'entrée pour le PID
double Setpoint,                          ///< Consigne                                  
       Input,                             ///< Valeur de la température mesurée
       Output;                            ///< Valeur de sortie du PID
       
int pidDirection = DIRECT;                   ///< Direction "DIRECT" ou "REVERSE" définit le sens de variation de la sortie en fonction de la variation de l'erreur        

// Intervalle d'évaluation du PID
int WindowSize = 5000;                    ///< Fréquence de Répétition de l'évaluation PID
unsigned long windowStartTime;            ///< début d'intervale de contrôle du relais

unsigned long resultTime;
bool changeEtat = false;

// Création d'une instance myPID de la classe PID et définition des paramètres de départ
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, P_ON_M, pidDirection);

// Fonctions

/** 
@brief analyse le String contenant les paramètres de contrôle du PID

Le String à analyser contient les différents paramètres de contrôle du PID:\n
 - <b>Kp, Ki, Kd</b> pour le mode agressif\n
 - <b>Kp1, Ki1, Kd1</b> pour le mode modéré\n
 - La valeur absolue <b>gapVal</b> de passage du mode agressif au mode modéré et inversement\n
. 
Les paramètres sont séparés par des ";"\n
Les valeurs sont mises dans les variables correspondantes
   
@param[in] dataMessage   String contenant les paramètres

*/

void parseParam(String dataMessage) {
  uint8_t fromPos, toPos;
  String helpString;
  
  fromPos = 0;
  toPos = dataMessage.indexOf(';');
  helpString = dataMessage.substring(fromPos, toPos);
  Kp = helpString.toDouble();
  
  fromPos = toPos + 1;
  toPos = dataMessage.indexOf(';', fromPos);
  helpString = dataMessage.substring(fromPos, toPos);
  Ki = helpString.toDouble();
  
  fromPos = toPos + 1;
  toPos = dataMessage.indexOf(';', fromPos);
  helpString = dataMessage.substring(fromPos, toPos);
  Kd = helpString.toDouble();
  
  fromPos = toPos + 1;
  toPos = dataMessage.indexOf(';', fromPos);
  helpString = dataMessage.substring(fromPos, toPos);
  Kp1 = helpString.toDouble();
  
  fromPos = toPos + 1;
  toPos = dataMessage.indexOf(';', fromPos);
  helpString = dataMessage.substring(fromPos, toPos);
  Ki1 = helpString.toDouble();
  
  fromPos = toPos + 1;
  toPos = dataMessage.indexOf(';', fromPos);
  helpString = dataMessage.substring(fromPos, toPos);
  Kd1 = helpString.toDouble();
  
  fromPos = toPos + 1;
  helpString = dataMessage.substring(fromPos, dataMessage.length());
  gapVal = helpString.toDouble();
  
  fromPos = toPos + 1;
  helpString = dataMessage.substring(fromPos, dataMessage.length());
  pidVal = helpString.toDouble();
}

/** 
@brief Fonction qui contrôle la MLU (rapport marche/arrêt) du relai en fonction de la sortie du PID
*/
void controlRelay() {

  if (millis() - windowStartTime >= WindowSize) {
    windowStartTime = millis();
    //changeEtat = false;
  }
    
  if (Output <= millis() - windowStartTime) {
    digitalWrite(RelayPin, HIGH);
    /*if (changeEtat == false) {
      resultTime = millis();
      Serial.print("Output = ");
      Serial.println(Output);
      Serial.print("Durée = ");
      Serial.println(resultTime - windowStartTime);
      changeEtat = true;
    }*/
  }
  else {
    digitalWrite(RelayPin, LOW);
  }
}

/** 
@brief Fonction de contrôle par PID de la température pendant la période d'attente de démarage de cycle

Cette fonction est appelée dès la mise en route du système. Elle permet de contrôler la température par l'application d'une consigne définies
afin de préchauffer l'eau pour l'ajout du mou\n
 - la température mesurée est comparée à la consigne, les paramètres du PID sont ajustés en fonction de l'amplitude de la différence "gapVal"
 - le PID est activé
 - le relai statique est contrôlé en conséquence par la fonction "controlRelay"
*/
void basicPID() {
  //lecture de la température mesurée
  if((Setpoint - Input) < gapVal){
    myPID.SetTunings(Kp1, Ki1, Kd1, P_ON_M);
  }  
  else{
    myPID.SetTunings(Kp, Ki, Kd, P_ON_M);
  }
  myPID.Compute();
  if((Setpoint - Input) > pidVal)
    Output = 5000.0;
  controlRelay();
}
