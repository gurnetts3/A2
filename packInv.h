/* packInv.h
 *
 * Author: Ben C.
 * Lab instructor: Hanan S.
 * Lecture instructor: Hanan S.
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

    unsigned int date;
    unsigned int numNotes;
    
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

// purpose: read the header line to ensure it is written in the correct format
// parameters: a string of the first line retrieved from the fread of the .log file
// returns: a value of 0 if the string meets the format criteria, 1 otherwise
int checkHeader(char * line);

// purpose: check if the parsed values from the line return 6 values
// parameters: string (token from the fread line)
// returns: a value of 0 if 6 values are returned, 1 otherwise
int checkDayTime(char * line);

// purpose: compares a string to any of the valid strings for the event value
// parameters: string (token from the fread line)
// returns: a value of 0 if the string matches any of the vaild strings, 1 otherwise 
int checkEvent(char * line);

// purpose: check if string is the appropiate length and format
// parameters: string (token from the fread line)
// returns: if the string has the correct format at the start and does not exceed the 
//          limit then 0 is returned, 1 otherwise
int checkSKU(char * line);

// purpose: converts string to a signed int value and checks if it is betweeen -129 and 128
// parameters: string (token from the fread line)
// returns: 0 if it is in the appropiate range, 0 otherwise.
int checkQuantity(char * line);

// purpose: checks if the note token exceeds its allowed length
// parameters: string (token from the fread line)
// returns: 0 if the range is not exceeded, 1 otherwise
int checkNote(char * line);

// purpose: assign the int value of the event type to the EventByte struct
// parameters: string (event token)
// returns: 0, 1, 2, or 3, dependant on if the string is IN, OUT, ADJ, or ALERT 
int assignEventType(char * event);

// purpose: checks the event string for the FFR marker, then assigns the bit value for EventByte
// parameters: string (event token)
// returns: 1 if the "*" character is present, 0 otherwise
int assignFlagForReview(char * event);

// purpose: writes an ElementLL to the LL chain
// parameters: eLL (ElementLL being written into chain)
//             *hLL (pointer to the header element)
// returns: None
// pre: HeaderLL exists and ElementLL was created with values assigned
// post: ElementLL eLL added to the LL chain 
void assignToLL(ElementLL eLL, HeaderLL * hLL);

// purpose: Print out the elements inside the LL
// parameters: hLL (header element of the LL)
// returns: None
// pre: hLL exists and elements are in the chain
// post: print of elements 
void testPrintLL(HeaderLL hLL);

// purpose: free the memory allocation of the elements in the LL
// parameters: hLL (header of the LL chain)
// returns:  None
// pre: hLL exists and memory was allocated
// post: SKU and Note allocation freed, Element Freed and set to NULL
void freeLL(HeaderLL * hLL);

// purpose: read from the created .bin file to ensure it was written properly
// parameters: outread (FILE pointer to the created .bin file)
// returns: none
// pre: .bin file accessed successfully, closed then opened with "rb"
// post: header element is created and printed, and each elementLL created, printed
//       and freed before repeating for the next one
void testReadFromBinary(FILE * outRead);

// purpose: write the values from the hLL to the .bin file
// parameters: out (FILE to be written to)
//             hLL (HeaderLL element that stores the LL chain)
// returns: none
// pre: out is opened with "wb", hLL exists and has LL chain
// post: header values are written to .bin file
void writeHeader(FILE * out, HeaderLL hLL);

// purpose: write the values for the eLL to the .bin file
// parameters: out (FILE to be written to)
//             hLL (HeaderLL start of the LL chain that will be traversed and written)
// returns: none
// pre: out is opened with "wb", hLL exists and has LL chain
// post: ElementLL values are written to .bin file
void writeElements(FILE * out, HeaderLL hLL);

// purpose: convert the time to UNIX seconds
// parameters: 6 int fields correlating to day, month, year, hour, time, and seconds
// returns: an interger value of UNIX seconds
int getUnixTime(int yr, int mon, int da, int hr, int min, int sec);

// purpose: get how many days are in the month
// parameters: y (year)
//             m (month)
// returns: 30 if the month is 4,6,9 or 11
//          29 if the month is 2 and y is a leap year
//          28 if the month is 2 and y is not a leap year
//          31 otherwise
int daysInMonth(int y, int m);

// purpose: check if the year is a leap year
// parameters: year
// returns: 0 if a leap year, 1 otherwise
int isLeapYear(int year);

// purpose: sort through the LL and rearrange to ascending order for timestamp
// parameters: hLL (starting point for LL)
// returns: none
// pre: LL contains elements to sort
// post: LL is rearanged to ascending order by timestamp
void sortRecords(HeaderLL * hLL);

// purpose: check if an elementLL can be collapsed into an existing element in the LL
// parameters: eLL (element being evaluated)
//             hLL (pointer to the start of the LL)
//             eB  (eventByte that will be modified and passed to element in LL)
// return: 0 if a collapse was executed, 1 otherwise
// pre: eLL and hLL exist
// post: eLL info collapsed to existing element if abale
int checkCollapse(ElementLL eLL, HeaderLL * hLL, EventByte eB);

#endif 
