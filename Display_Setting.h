
char *menu_strings[MENU_ITEMS] = { (char *)"Set sequence", (char *)"   P1  P2  P3  P4  P5", (char *)"Tc", (char *)"Dm" };

/**
@brief Fonction afficheur du menu des valeurs des paliers d'une séquence

La fonction se compose de 2 parties
 - affichage des constantes (Textes du menu)
 - affichage du bouton pour la mise en mémoire SPIFFS et EEPROM

*/

void draw_menu(void) {
//  u8g2_prepare();
  uint8_t i;
  for (i = 0; i < MENU_ITEMS; i++) {
    u8g2.drawStr(0, i * 10, menu_strings[i]);
  }
  u8g2.drawButtonUTF8(90, 48, U8G2_BTN_SHADOW1 | U8G2_BTN_HCENTER | U8G2_BTN_BW1, 66, 2, 2, "Enregistrer");
}

/**
@brief Fonction afficheur pour les valeurs des palier (consignes et durées)

 - l'affichage est différent suivant le mode édition ou non
 - en mode édition, la valeur sélectionnée pour l'édition est présentée dans un cadre
 - s'il ya édition, la valeur est présentée en mode inverse
 - s'il y a modification, le bouton enrégistrer est présenté en mode inversé

*/

void draw_cons_data(void) {
  uint8_t i;

  if (currentSeq < 10)
    u8g2.drawStr(84, 0, cstr);
  else
    u8g2.drawStr(78, 0, cstr);
  u8g2.setDrawColor(1);
  //Affichage Températures
  for (i = 0; i < CONS_VAL; i++) {
    if (i == selection && selection < 5) {
      if (!setTD) {
        u8g2.drawBox(i * 24 + 17, 2 * 10, 13, 10);
        u8g2.setDrawColor(0);
      } else
        u8g2.drawFrame(i * 24 + 16, 2 * 10 - 1, 15, 12);
    }
    itoa(temp_strings[i], cstr, 10);
    if (temp_strings[i] < 10)
      u8g2.drawStr(i * 24 + 24, 2 * 10, cstr);
    else
      u8g2.drawStr(i * 24 + 18, 2 * 10, cstr);
    u8g2.setDrawColor(1);
    //Affichage durées
    if (i == selection - 5 && selection > 4) {
      if (!setTD) {
        u8g2.drawBox(i * 24 + 17, 3 * 10, 13, 10);
        u8g2.setDrawColor(0);
      } else
        u8g2.drawFrame(i * 24 + 16, 3 * 10 - 1, 15, 12);
    }
    itoa(duree_strings[i], cstr, 10);
    if (duree_strings[i] < 10)
      u8g2.drawStr(i * 24 + 24, 3 * 10, cstr);
    else
      u8g2.drawStr(i * 24 + 18, 3 * 10, cstr);
    u8g2.setDrawColor(1);
  }
  if (selection == 10)
    u8g2.drawButtonUTF8(90, 48, U8G2_BTN_SHADOW1 | U8G2_BTN_HCENTER | U8G2_BTN_BW1 | U8G2_BTN_INV, 66, 2, 2, "Enregistrer");
}

/**
@brief Fonction afficheur la séquence sélectionnée pour le setting

*/

void dispSeq(void) {
  itoa(currentSeq, cstr, 10);
  if (selection == 100) {
    u8g2.drawFrame(76, 0, 15, 10);
  }
  if (currentSeq < 10)
    u8g2.drawStr(84, 0, cstr);
  else
    u8g2.drawStr(78, 0, cstr);
}

/**
@brief Fonction afficheur pour la partie sélection de la séquence et ajustement des valeurs des palier (consignes et durées)

La fonction se compose de 3 modules
 - affichage du menu "draw_menu()"
 - affichage des valeurs des paliers de la séquence sélectionnée "draw_cons_data()"
 - affichage de la séquence "dispSeq()"

*/

void display_settings(void) {
  u8g2.firstPage();
  do {
    draw_menu();
    draw_cons_data();
    dispSeq();
  } while (u8g2.nextPage());
}  

/**
@brief Fonction appelée lors des interruption de l'encodeur

Les deux pins de l'encodeur génèrent une interruption.
le compteur est incrémenté ou décrémenté si un cycle de lecture est complet et validé (4commutations soit un tour)
*/

void read_encoder() {
  if (trigger) {
    static uint8_t old_AB = 3;                                                                  //< Lookup table index
    static int8_t encval = 0;                                                                   //< Encoder value
    static const int8_t enc_states[] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0 };  //< Lookup table

    old_AB <<= 2;  // Remember previous state

    if (digitalRead(ENC_A)) old_AB |= 0x02;  // Add current state of pin A
    if (digitalRead(ENC_B)) old_AB |= 0x01;  // Add current state of pin B

    encval += enc_states[(old_AB & 0x0f)];

    // Update counter if encoder has rotated a full indent, that is at least 4 steps
    if (encval > 3) {  // Four steps forward
      encResult++;
      encval = 0;
    } else if (encval < -3) {  // Four steps backwards
      encResult--;
      encval = 0;
    }
  }
}
  