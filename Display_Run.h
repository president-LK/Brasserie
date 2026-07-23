#include "HardwareSerial.h"
/*
Fonctions afficheur pour la partie éxécution de la séquence
*/


char const *menu_strings_run_0 = "Seq.        Palier";
char const *menu_strings_run_1 = "Cons  Actuel   Reste";
char const *menu_strings_run_2 = "   C       C";
char const *menu_strings_run_3 = "   m    :  m    :  m";

char buf[10];

/**
@brief sous fonction d'affichage des constantes texte du menu durant le cycle
*/
void draw_menu_run(void) {
  u8g2.drawStr(0, 0, menu_strings_run_0);     //affiche ligne 0 du menu
  u8g2.drawStr (2, 10, menu_strings_run_1);   //affiche ligne 1 du menu
  u8g2.drawStr (2, 20, menu_strings_run_2);   //affiche ligne 2 du menu
  u8g2.drawStr (2, 30, menu_strings_run_3);   //affiche ligne 3 du menu
}

/**
@brief sous fonction d'affichage des valeurs actuelle
  - le numéro de la séquence
  - le numéro du palier actuel
  - la consigne appliquée
  - la durée du palier
  - la température mesurée
  - la durée du palier actuel
  - la durée écoulée (en minutes)
  - la durée restante (en minutes et secondes)
  - Affiche une information "Attente temperature" si la température pour démarer un palier n'est pas atteinte
*/
void draw_cons_data_run(void) {
// Affiche le numéro de Séquence
  itoa(currentSeq, cstr, 10);
  u8g2.drawStr(30, 0, cstr);

// Affiche le numéro du palier  
  itoa(valeurInitiale.statenum, cstr, 10);
  u8g2.drawStr(114, 0, cstr);

// Affiche la Consigne température
  itoa(temp_strings[valeurInitiale.statenum-1], cstr, 10);
  u8g2.drawStr(6, 20, cstr);

// Affiche la consigne durée
  itoa(duree_strings[valeurInitiale.statenum-1], cstr, 10);
  if (duree_strings[valeurInitiale.statenum-1] >= 100)
   u8g2.drawStr(0, 30, cstr);
  else
    if(duree_strings[valeurInitiale.statenum-1] >= 10)
      u8g2.drawStr(6, 30, cstr);
    else    
      u8g2.drawStr(12, 30, cstr);

// Affiche la température mesurée
  dtostrf(temp_mesuree, 6, 1, buf);
  u8g2.drawStr(31, 20, buf);
   

// Affiche la durée actuelle minutes (écoulée)
  itoa(valeurInitiale.stateTime, cstr, 10);
  if (valeurInitiale.stateTime >= 100)
   u8g2.drawStr(40, 30, cstr);
  else
    if(valeurInitiale.stateTime >= 10)
      u8g2.drawStr(40, 30, cstr);
    else    
      u8g2.drawStr(46, 30, cstr);

// Affiche la durée actuelle secondes (écoulée)
  itoa((moduloMs), cstr, 10);
  if ((moduloMs) >= 100)
   u8g2.drawStr(56, 30, cstr);
  else
    if((moduloMs) >= 10)
      u8g2.drawStr(56, 30, cstr);
    else {    
      u8g2.drawStr(62, 30, cstr);
      u8g2.drawStr (56, 30, "0");
    }
        
// Affiche la durée restante minute
  if (moduloMs == 0)
    itoa((duree_strings[valeurInitiale.statenum-1] - valeurInitiale.stateTime - 1) + 1, cstr, 10);
  else
    itoa(duree_strings[valeurInitiale.statenum-1] - valeurInitiale.stateTime - 1, cstr, 10);
   
  if (duree_strings[valeurInitiale.statenum-1] - valeurInitiale.stateTime - 1 >= 100)
     u8g2.drawStr(80, 30, cstr);
    else
      if(duree_strings[valeurInitiale.statenum-1] - valeurInitiale.stateTime - 1 >= 10)
        u8g2.drawStr(88, 30, cstr);
      else    
      u8g2.drawStr(94, 30, cstr);      

// Affiche la durée restante secondes
  itoa(60 - (moduloMs) , cstr, 10);
   
  if (moduloMs == 0) {
  u8g2.drawStr (104, 30, "00");
  }
  else {
    if (60 - (moduloMs) >= 100)
       u8g2.drawStr(96, 30, cstr);
      else
        if (60 - (moduloMs) >= 10)
          u8g2.drawStr(104, 30, cstr);
        else {    
          u8g2.drawStr(110, 30, cstr); 
          u8g2.drawStr (104, 30, "0");
        }     
  }
  
// Afficher attente de début de cycle
  if (activerTemporisation) {
    u8g2.drawStr(0, 50, "Attente temperature");
  }
};

/**
@brief Fonction d'affichage en mode cycle,  elle combine l'affichage du menu et des valeurs courantes

Cette fonction appelle deux sous fonctions
  - draw_menu_run() qui affiche les textes fixes du menu
  - draw_cons_data_run() qui affiche les valeurs actuelles (température mesurée, consigne actuelle, durée écoulée, durée restante...)
*/ 
void display_run(void) {
  u8g2.firstPage();
  do {
    draw_menu_run();
    draw_cons_data_run();  
  } while (u8g2.nextPage());
}        

/**
@brief Fonction d'affichage en mode basic, lors de la mise en route avant le démarrage du cycle
*/
void display_basic(void) {
  u8g2.firstPage();
  do {
    u8g2.drawStr(18, 0, "Preparation du");     //affiche ligne 0 du menu
    u8g2.drawStr(30, 10, "brassin");
    u8g2.drawStr(3, 20, "Appuyer <Start> pour");     //affiche ligne 0 du menu
    u8g2.drawStr(12, 30, "commencer le cycle");
    u8g2.drawStr(0, 45, "Consigne     Mesure");
    if (editMode) {
      u8g2.drawBox(16, 55, 14, 14);
      u8g2.setDrawColor(0);
    }
    itoa(tempBase, cstr, 10);
    u8g2.drawStr(18, 55, cstr);
    u8g2.setDrawColor(1);
    dtostrf(temp_mesuree, 6, 1, buf);
    u8g2.drawStr(72, 55, buf);  
  } while (u8g2.nextPage());
}   

/**
@brief Fonction qui affiche un message d'erreur si la sonde de température DS12B20 n'est pas branchée
*/
void display_run_error(void) {
  Serial.println("No Sensor Basic ?????");
  u8g2.firstPage();
  do {
    u8g2.drawStr(0, 50, "Sonde non presente");      
  
  } while (u8g2.nextPage());
}        