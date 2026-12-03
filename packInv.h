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

typedef struct ElementLL{
    Record record;
    char SKULen;
    char NoteLen;
    struct ElementLL * nextElement;
} ElementLL;

typedef struct{
    Header header;
    ElementLL * nextElement;
} HeaderLL;

typedef struct{
    unsigned int eventType:2;
    unsigned int flagFR:1;
    unsigned int runLM:1;
    unsigned int reserved:4;
}EventByte;

int checkHeader(char * line);

int checkDayTime(char * line);

int checkEvent(char * line);

int checkSKU(char * line);

int checkQuantity(char * line);

int checkNote(char * line);

int assignEventType(char * event);

int assignFlagForReview(char * event);

void assignToLL(ElementLL eLL, HeaderLL * hLL);

void testPrintLL(HeaderLL hLL);

void freeLL(HeaderLL * hLL);

void testReadFromBinary(FILE * outRead);

void writeHeader(FILE * out, HeaderLL hLL);

void writeElements(FILE * out, HeaderLL hLL);

int getUnixTime(int yr, int mon, int da, int hr, int min, int sec);

int daysInMonth(int y, int m);

int isLeapYear(int year);

#endif 
