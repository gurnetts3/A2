/* readInv.h
 *
 * Author: Samuel Gurnett
 * Lab instructor: Hanan Saleh
 * Lecture instructor: Hanan Saleh
 */

#ifndef readInv_h
#define readInv_h

#include "sharedInv.h"

#define HEADER_SIZE 8 //header file is 8 bytes

//struct for binary header
typedef struct{
    char file_type[5]; //4 bytes for file type + null terminator
    unsigned char ver; //1 byte for version
    unsigned int rec_cnt; //4 bytes for record count although only 2 bytes are used
    unsigned char ver_flag; //1 byte for version flag   
} bin_header;

//purpose: convert two bytes to a 16-bit unsigned integer (max 65535)
//parameters: pointer to first byte of the two-byte value to convert
//returns: the value of the 16bit int
unsigned int bytes_to_16int(unsigned char bytes[]);

//purpose: read and parse binary header from file
//parameters: fp(pointer to file that header is read from)
//            header(pointer to the bin_header struct)
//returns: 0 or 1 (pass or fail)
int readHeader(FILE *fp, bin_header *header);

#endif 
