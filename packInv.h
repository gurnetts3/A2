/* packInv.h
 *
 * Author: <TODO: your name here>
 * Lab instructor: <TODO: Your lab instructor's name here>
 * Lecture instructor: <TODO: Your lecture instructor's name here>
 */
#ifndef packInv_h
#define packInv_h

#include "sharedInv.h"

typedef struct
{
    char fileType[5];
    unsigned char version;
    unsigned short int recordCount;
    unsigned char versionFlag;
}Header;

typedef struct{
    Record record;
    struct ElementLL * nextElement;
} ElementLL;

typedef struct{
    Header header;
    ElementLL * nextElement;
} HeaderLL;

int checkHeader(char * line);

int checkDayTime(char * line);

int checkEvent(char * line);

int checkSKU(char * line);

int checkQuantity(char * line);

int checkNote(char * line);

#endif 
