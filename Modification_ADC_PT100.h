#include "HardwareSerial.h"
/*
* @brief Fonctions pour la mesure de la température avec capteur PT100
*
* mesure alternative de la température à l'aide d'une PT100\n
* La macro PT100 doit être définie dans l'application "Application_Brasserie.ino"
*/

/*
#define ADC_PIN 36
*/

/**
@brief Mesure de la valeur ADC, linéarisation et conversion en valeur réelle de température
*
* - Linéarisation de la valeur ADC par la table de conversion
* - Conversion de points ADC en valeur float par la formule\n
* Température = points ADC * pente + ordOrigine\n\n
* 
@return valeur de température au format float
*/
int PT_Mesure_Temp_1 (void) {
  int rawReading = analogRead(ADC_PIN); 
  int calibratedReading = (int)ADC_LUT[rawReading]; 
  return calibratedReading;                            // * pente + ordOrigine;
}


