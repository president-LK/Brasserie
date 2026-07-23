#include "HardwareSerial.h"
//#include "esp32-hal-gpio.h"
//#include "esp32-hal.h"

/**
@brief Module de sélection et d'édition de séquence

Le module permet la sélection ou la création d'une séquence et d'en éditer les valeurs de température de consigne et de durée des plateaux.

  - Première étape 1, "selection" a la valeur 100
    - "encResult" recoit la valeur de la dernière sequence utilisée qui était mise en mémoire dans l'EEPROM
    - toute action sur l'encodeur modifie cette valeur "encodResult"
    - si la valeur se situe entre 1 et la valeur "totalSeq" les valeurs des consignes et de durées de plateau sont lues dans la mémoire SPIFFS
    - si la valeur est supérieure à "totalSeq" les valeurs de consigne et de durées sont mise à "0"
    - les valeurs sont affichées par la fonction "display_settings()"
    - ceci tourne en boucle jusqu'à l'appui sur le bouton de l'encodeur qui met "selection" et "encResult" à "0" pour passer à l'étape 2
    
  - Deuxième étape 2, sélection d'un palier en vue d'édition, termine les settings si le bouton "Start" est activé
    - "selection" est mis en position 0 (palier 1, consigne)
    - toute action sur l'encodeur fait passer la sélection sur la valeur suivante (palier 2, consigne .... pour terminer à palier4, durée)
    - si le bouton de l'encodeur est activé, la "selection" actuelle peut être éditée étape 3
    - si durant cette période le bouton "Start" est activé, la fonction settings se termine et le cycle commence
  
  - Troisième étape 3 édition de la valeur consigne ou durée selectionnée
    - "selection" est mis en position actuelle de la valeur
    - toute action sur l'encodeur incrémente ou décrément la valeur entre les valeurs limites permises
    - si le bouton de l'encodeur est activé, la valeur actuelle est validée
    - les valeurs sont mise en mémoire dans SPIFFS, et les paramètre de fonctionnement dans l'EEPROM
*/

void functionSetting() {
    
  // Étape 1 sélection de la séquence
  if (selection == 100) {
    encResult = currentSeq;
    do {
      if (encResult < 1)
        encResult = 1;
      else if (encResult > totalSeq + 1)
        encResult = totalSeq + 1;
      currentSeq = encResult;

      if (oldSeq != currentSeq) {
        if (currentSeq == totalSeq + 1) {
          for (uint8_t i = 0; i < CONS_VAL; i++) {
            temp_strings[i] = 0;
            duree_strings[i] = 0;
          }
        } else
          readFromFile(currentSeq);
        oldSeq = currentSeq;
      }
      valeurInitiale.lastseq = currentSeq;
      if (currentSeq > totalSeq) {
        valeurInitiale.totalSeq = currentSeq;
      }
      display_settings();
      //Serial.print("A");
      //Serial.println(digitalRead(STARTBUTTON));
        
    } while (digitalRead(ENC_BTN));
    selection = 0;
    encResult = 0;
    delay(200);
    do {
    } while (!digitalRead(ENC_BTN));
    delay(200);
  } else {
    
  // Étape 2, sélection des valeurs consigne et durée pour l'édition et fin des settings
    do {
      selection = encResult;
      if (selection <= 0) {
        selection = 0;
        encResult = 0;
      } else if (selection > 10) {
        selection = 10;
        encResult = 10;
      }
      display_settings();
      //Serial.print("B");
      //Serial.println(digitalRead(STARTBUTTON));
      
      if (!digitalRead(STARTBUTTON)) {
        valeurInitiale.state = true;
        valeurInitiale.statenum = 1;
        delay(250);
        while (!digitalRead(STARTBUTTON)) {
        };
        delay(250);
        return;  
      }
        
    } while (digitalRead(ENC_BTN));
    delay(200);
    do {
    } while (!digitalRead(ENC_BTN));
    delay(200);

    // Étape 3 édition de la valeur consigne ou durée selectionnée
    if (selection >= 10) {
      selection = 0;
      encResult = 0;
    } else {
      if (selection < 5)
        encResult = temp_strings[selection];
      else
        encResult = duree_strings[selection - 5];

      setTD = true;
      do {
        if (encResult < 0)
          encResult = 0;
        else if (encResult > 99)
          encResult = 99;

        if (selection < 5)
          temp_strings[selection] = encResult;
        else
          duree_strings[selection - 5] = encResult;

        display_settings();
        //Serial.print("C");
        //Serial.println(digitalRead(STARTBUTTON));
          
      } while (digitalRead(ENC_BTN));
    }  //selection = 0;
    encResult = selection;
    delay(200);
    do {
    } while (!digitalRead(ENC_BTN));
    delay(200);
    valeurInitiale.statenum = 1;  
    valeurInitiale.stateTime = 0;    
    doSave();
    setTD = false;
  }
}

/**
@brief Cette fonction permet de lire l'encodeur et d'assurer le réglage de la valeur de "tempBase" jusqu'à l'appui de bouton de l'encodeur
*/

void basicEncoder() {
  tempBase = encResult;
  if (tempBase < 1)
    tempBase = 1;
  else if (tempBase > 99)
    tempBase = 99;
  if ((!digitalRead(ENC_BTN)) && (editMode)) {
    editMode = false;
  }
  do {
    delay(20);
  } while (!digitalRead(ENC_BTN));
}

/**
@brief Module permettant dès la mise en route d'assurer un préchauffage de l'eau avant l'ajout du mou à une température définie

Le module lit dans le fichier de configuration "/data/config" stocké en mémoire SPIFFS la valeur de la température à tenir.

  - La valeur de la température à tenir est stockée dans la variable "tempBase" et est transférée en consigne à la fonction PID    
  - En appuyant sur le bouton de l'encodeur, cette valeur peut être changée à tout moment à l'aide de l'encodeur en appelant la fonction basicEncoder()
    En réappuyant sur le bouton de l'encodeur cette nouvelle valeur est transmise en consigne au PID
  - La consigne et la température mesurée sont affichés et permettent à l'utilisateur de commencer le cycle quand il veut
  - En appuyant sur le bouton "Start", cette fonction se termine, la dernière valeur de "tempBase" utilisée est mise en mémoire SPIFFS et le 
    cycle normal peut être envoyé
*/

void functionBasic() {
  Serial.println();
  Serial.println("Basic mode");
  Serial.println();
  boolean inBasic = true;
  unsigned long mesInterval = 1000;
  unsigned long SDDelay = 30000;
  unsigned long lastMes = millis();
  unsigned long SDTime = millis();
  unsigned long reltime = 0;
  encResult = tempBase;
  
  #ifndef PT100
    searchDS18B20();
  #endif
  
  while (inBasic) {
    // Mesure
    if (millis() >= (lastMes + mesInterval)) {
      #ifdef PT100
        //Serial.println("PT100");
        temp_mesuree = PT_Mesure_Temp()* pente + ordOrigine;
      #else
        //Serial.println("DS18B20");
        //temp_mesuree = 45.0;
        //DS_Mesure_Temp();
        if (digitalRead(ENC_BTN) || (!editMode)) {
          temp_mesuree = DS_Mesure_Temp();
        }
        
      #endif
      //Serial.println(temp_mesuree);
      lastMes = millis();
    }
    
    if ((!digitalRead(ENC_BTN)) && (!editMode)) {
      editMode = true;
     do {
        delay(20);
      } while (!digitalRead(ENC_BTN));
    }
    
    if (editMode) {
      basicEncoder();  
    }
    
    display_basic();
    
      
    if (!editMode) {
   // Passage de la valeur de la température en entrée au régulateur PID
      Input = temp_mesuree;
      Setpoint = tempBase;
      basicPID();
    }
    //Serial.println();
    //Serial.print("TempMesuree");
    //Serial.println(temp_mesuree);
    //Serial.println();
   // Enrégistrement de la valeur sur la carte SD
    if ((millis() - SDTime) >= SDDelay) {
  
      //Concatenate all info separated by semicolon
      /*dataMessage = String(reltime + (millis() - SDTime)/1000) + ";" + String(Setpoint) + ";"
      + String(temp_mesuree) + ";" + String(Output) + "\r\n";
      */
      
      dataMessage = String(reltime + (millis() - SDTime)/1000) + ";" + String(Setpoint) + ";"
      + String(temp_mesuree) + ";" + String(Output) + ";" + String(myPID.GetKp()) + ";"
      + String(myPID.GetKi()) + ";" + String(Setpoint - Input) + "\r\n";
            
      
      
      dataMessage.replace('.' , ',');
      Serial.print("Saving data: ");
      Serial.print(dataMessage);

      //Append the data to file
      appendFile(SD, "/data.txt", dataMessage.c_str());
      reltime = reltime + (millis() - SDTime)/1000;
      SDTime = millis();
      
    }
  
   
    if (!digitalRead(STARTBUTTON)){
      inBasic = false;
      do {
        delay(250);
      }while (!digitalRead(STARTBUTTON));
      delay(250);
      configToFile();
      Serial.println("result");
      configFromFile();
    }  
  }  
}



