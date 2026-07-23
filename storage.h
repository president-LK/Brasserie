// #include "HardwareSerial.h"
/*
Fonctions pour mise en mémoire des valeurs initiales en EEPROM
*/

seqData readEEPROM(void) {
  seqData lastState;
  EEPROM.begin(EEPROM_SIZE);
  int address = 0;
  EEPROM.get(address, lastState);
  EEPROM.end();
  return lastState;     
}

void writeEEPROM(seqData valeurTraitee) {
  EEPROM.begin(EEPROM_SIZE);
  int address = 0;
  EEPROM.put(address, valeurTraitee);
  EEPROM.commit();   
  EEPROM.end();     
}

/**
@brief Module de lecture d'une séquence prédéfinie sous fichiers SPIFFS

Le module lit mémoire dans un fichier SPIFFS "/data/seqx" les paramètres d'une séquence (x étant le numéro de séquence)

  - Un fichier est lu. Le nom du fichier est /data/seq suivi du numéro de séquence : exemples /data/seq1 ou /data/seq7....
  - Rappel, il ne s'agit pas d'une vrai arborescence, mais d'un fichier dans le root qui simule une arborescence
  - Sont lues les 4 valeurs de température et durée d'un palier qui sont placées dans les tableaux "temp_strings" pour les
    consignes de température et "duree_strings" pour les durées des paliers.
      
@param[in] seq   valeur entière contenant le numéro de la séquence
*/

void readFromFile (uint8_t seq) {
  char cstr[3];
  uint8_t dataCount = 0;
  String  inString;
  String filePath = "/data/seq";
  filePath += itoa(seq,cstr,10); 
  File dataFile = SPIFFS.open(filePath, "r");   //Ouverture fichier pour le lire
  if(!dataFile){
    Serial.println("Failed to open ");
    Serial.print(filePath);
    Serial.println(" file");
    return;
  } 
  else {
    while (dataFile.available()) {
      inString=dataFile.readStringUntil('\n');    //Read file
      if (dataCount <5) 
        temp_strings[dataCount] = inString.toInt();     
      else  
        duree_strings[dataCount-5] = inString.toInt();           
      dataCount++;    
    }
    dataFile.close();  
  }
}

/**
@brief Module de mise en mémoire d'une séquence prédéfinie sous fichiers SPIFFS

Le module met en mémoire dans un fichier SPIFFS "/data/seqx" les paramètres d'une séquence (x étant le numéro de séquence)

  - Un fichier par séquence est créé. Le nom du fichier est /data/seq suivi du numéro de séquence : exemples /data/seq1 ou /data/seq7....
  - Rappel, il ne s'agit pas d'une vrai arborescence, mais d'un fichier dans le root qui simule une arborescence
  - Sont mises en mémoire les 4 valeurs de température et durée d'un palier
      
@param[in] seq   valeur entière contenant le numéro de la séquence
*/

void writeToFile(uint8_t seq) {
  char cstr[3];
  //uint8_t dataCount = 0;
  String filePath = "/data/seq";  
  filePath += itoa(seq,cstr,10);
  File dataFile = SPIFFS.open(filePath, "w+");
  if(!dataFile){
    Serial.println("Failed to open ");
    Serial.print(filePath);
    Serial.println(" file");
    return;
  } 
  else {
    for (uint8_t i = 0; i<5; i++)
      dataFile.println((uint8_t)temp_strings[i]);      
    for (uint8_t i = 0; i<5; i++)
      dataFile.println((uint8_t)duree_strings[i]);
    dataFile.close();
  }
} 


/**
@brief Module de mise en mémoire de la configuration sous fichiers SPIFFS

Le module met en mémoire dans un fichier SPIFFS "/data/config" les paramètres de configuration du system

  Le fichier comprend les valeurs suivantes:
  - "tempBase" (uint_8t) la température de base lors de la mise en route et avant le démarrage manuel du cycle de contrôle
  - "pente" (float) la pente de la ligne de régression pour le capteur PT100
  - "ordOrigine" (float) l'ordonnée à l'origine de la ligne de régression pour le capteur PT100
      
*/

void configToFile() {
  char buffer[10];
  String filePath = "/data/config";  
  File dataFile = SPIFFS.open(filePath, "w+");
  if(!dataFile){
    Serial.println("Failed to open ");
    Serial.print(filePath);
    Serial.println(" file");
    return;
  } 
  else {
    itoa(tempBase, buffer,10);
    Serial.println(buffer);
    dataFile.println(buffer);
    dtostrf(pente, 10, 4, buffer);
    Serial.println(buffer);
    dataFile.println(buffer);
    dtostrf(ordOrigine, 10, 4, buffer);
    Serial.println(buffer);
    dataFile.println(buffer);
    dataFile.close();
  }
} 

/**
@brief Module de lecture de la configuration sous fichiers SPIFFS

Le module lit dans le fichier SPIFFS "/data/config" les paramètres de configuration du system

  Le fichier comprend les valeurs suivantes:
  - "tempBase" (uint_8t) la température de base lors de la mise en route et avant le démarrage manuel du cycle de contrôle
  - "pente" (float) la pente de la ligne de régression pour le capteur PT100
  - "ordOrigine" (float) l'ordonnée à l'origine de la ligne de régression pour le capteur PT100
*/

void configFromFile () {
  String  inString;
  int8_t t1;
  float p1;
  float oo1;
  String filePath = "/data/config";
  File dataFile = SPIFFS.open(filePath, "r");   //Ouverture fichier pour le lire
  if(!dataFile){
    Serial.println("Failed to open ");
    Serial.print(filePath);
    Serial.println(" file");
    return;
  } 
  else {
    while (dataFile.available()) {
      inString=dataFile.readStringUntil('\n');    //Read file
      t1 = inString.toInt();
      tempBase = t1;     
      Serial.println(t1);
      Serial.println(tempBase);
      inString=dataFile.readStringUntil('\n');    //Read file
      p1 = inString.toFloat();     
      Serial.println(p1, 4);
      inString=dataFile.readStringUntil('\n');    //Read file
      oo1 = inString.toFloat();     
      Serial.println(oo1, 4);
    }
    dataFile.close();  
  }
}



void doSave(void) {
  //save settings to EEPROM
  writeEEPROM(valeurInitiale);
  writeToFile(currentSeq);
}
