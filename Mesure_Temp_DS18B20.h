/*
Fonctions pour la mesure de la températureavec capteur DS18B20
*/

byte  present = 0;
byte  data[12];
byte  addr[8];
float celsius;

void searchDS18B20() {
  // Mesure de la température actuelle sonde DS18B20
  // Reset de la connexion I2C et de la fonction de recherche de sonde
  ds.reset();
  ds.reset_search();
 
  // Boucle d'erreur si aucune sonde n'est trouvée
  while (!ds.search(addr)) {
    display_run_error();
    ds.reset_search();
    delay(250);
  }
}

float DS_Mesure_Temp(void) {
  ds.reset();
  ds.select(addr);
// start conversion, with parasite power on at the end  
  ds.write(0x44, 1);        

// may be 750ms is enough, maybe not
// we might do a ds.depower() here, but the reset will take care of it.
  delay(1000);

  present = ds.reset();
  ds.select(addr);
// Read Scratchpad  
  ds.write(0xBE);         

  for ( uint8_t i = 0; i < 9; i++)
    data[i] = ds.read();
  
// Convert the data to actual temperature
// because the result is a 16 bit signed integer, it should
// be stored to an "int16_t" type, which is always 16 bits
// even when compiled on a 32 bit processor.

  int16_t raw = (data[1] << 8) | data[0];
  celsius = (float)raw / 16.0;
  return celsius = int(celsius*10) / 10.0;    
}