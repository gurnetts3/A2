/* readInv.c
 *
 * Author: Samuel Gurnett
 * Lab instructor: Hanan Saleh
 * Lecture instructor: Hanan Saleh
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "readInv.h"
#include "sharedInv.h"

//convert two bytes to a 16-bit unsigned integer (max 65535)
unsigned int bytes_to_16int(unsigned char bytes[]){//gets passed pointer to beginning of bytes
    unsigned int value;

    value = (bytes[0] << 8) | bytes[1]; //take first byte and shift it left 8 bits, ex. 
    return value;
}

int readHeader(FILE *fp, bin_header *header){
    unsigned char temp_header_chars[HEADER_SIZE]; //unsigned char array(0-255) and doesnt end at \0
    size_t bytesRead = fread(temp_header_chars, 1, sizeof(temp_header_chars), fp); //read header into temp array(size_t is return for fread: number of bytes read)

    //check if file is long enough to have a header
    if (bytesRead != HEADER_SIZE){
        fprintf(stderr, "File is too short to have a header.\n"); //header is supposed be 8 bytes
        return 1;
    }

    //check file type(0-3)
    if (memcmp(temp_header_chars, "INVP", 4) != 0){ //compare first 4 bytes of header to "INVP", returns 0 if same
        fprintf(stderr, "File is not a packed inventory file.\n");
        return 1;
    }
    memcpy(header->file_type, temp_header_chars, 4); //copy file type into header structure
    header->file_type[4] = '\0'; //null terminate the file type string

    //check version(4)
    if (temp_header_chars[4] != VERSION){ //check the version byte
        fprintf(stderr, "File is not the right version.\n");
        return 1;
    }
    header->ver = temp_header_chars[4]; //copy the version into the header structure

    //convert 2 bytes to a 16bit unsigned int (5-6)
    header->rec_cnt = bytes_to_16int(temp_header_chars + 5);
    
    //check version flag (7)
    if (temp_header_chars[7] != 0){ //check version flag byte, should be 0
        fprintf(stderr, "File has wrong version flag.\n");
        return 1;
    }
    header->ver_flag = temp_header_chars[7]; //copy version flag into header structure

    

    return 0;
}