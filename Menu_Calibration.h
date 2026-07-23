/**
* @file /home/roger/Nextcloud/Documents/Linux_kunheim/Cours/Sessions_2022_2023/Controleur_brasseur/Logiciel_Application/Application_Brasserie_18_2/Menu_Calibration.h
*
*
* @brief Menu de sélection des modules de calibrage
*
* - RT clock DS3231\n
* - LTU pour correction de la linéarité de l'ADC\n
* - PT100 pente et ordonnée à l'origine\n\n
*.
*/

#define totalModule 4               ///< Nombre de modules pour calibration

char *cal_menu_strings[totalModule] = { (char *)"RTC - DS3231", (char *)"Table LUT", (char *)"PT100 regression", (char*)"Fin - Sortie" };

void draw_cal_menu(void) {
  uint8_t i;
  for (i = 0; i < totalModule; i++) {
    u8g2.drawStr(10, i * 10, cal_menu_strings[i]);
  }
}

/**
@brief Menu permettant la sélection de plusieurs modules d'aide à la configuration du système

La sélection se fait en appuyant sur le bouton poussoir "Settings" pour plus de 20 secondes lors de la mise en route. 
Les modules sont affichés et la sélection se fait avec l'encodeur et le bouton poussoir encodeur

Actuellement disponible:
 - Réglage de l'horloge RTC
 - Génération et stockage sur la SD du tableau LUT pour la linéarisation de l'ADC
 - Calcul des paramètres pour la fonction de régression Volt ADC vs Température pour la sonde PT100
.
*/
void Menu_Calibration() {
  int cursPos = 0;
  encResult = 0;
  
  do {
    u8g2.firstPage();
    do {
      draw_cal_menu();
      u8g2.drawStr(2, encResult * 10, ">");
    } while (u8g2.nextPage());
    
    if (encResult <= 0)
      encResult = 0;
    if (encResult >= totalModule)
      encResult = totalModule - 1;  
  } while (digitalRead(ENC_BTN));
  
  delay(200);
  do {
  } while (!digitalRead(ENC_BTN));
  delay(200);
  
  switch (encResult) {
    case 0:
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "RTC Setting");
      } while (u8g2.nextPage());
      
      //SetRTClockDS3231();
      
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "End RTCClock setting");
      } while (u8g2.nextPage());
       
      break;
    case 1:
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "Create LUT Table");
      } while (u8g2.nextPage());

      geneLUT();
      
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "Create LUT Table");
        u8g2.drawStr(8, 35, "LUT Table generated");
        u8g2.drawStr(8, 47, "  LUT Table saved");
      } while (u8g2.nextPage());
      break;
    case  2:
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "PT100 Regression");
      } while (u8g2.nextPage());
      
      calTemp();
      
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "PT100 Regression");
        u8g2.drawStr(8, 35, "Values evaluated");
        u8g2.drawStr(8, 47, "End");
      } while (u8g2.nextPage());
      break;
    case  3:
      u8g2.firstPage();
      do {
        u8g2.drawStr(10, 10, "Sortie");
      } while (u8g2.nextPage());
      
      calMode = false;
      
      u8g2.firstPage();
      break;
  }
  
  do {
    delay(500);
  } while (true);
}
