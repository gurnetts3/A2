/* readInv.c
 *
 * Author: Samuel Gurnett
 * Lab instructor: Hanan Saleh
 * Lecture instructor: Hanan Saleh
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "readInv.h"
#include "sharedInv.h"
#include <getopt.h>

//helper for record count to convert it to an int
unsigned int bytes_to_16int(unsigned char bytes[]){ //gets passed pointer to beginning of bytes
    unsigned int value;

    value = (bytes[0] << 8) | bytes[1]; //take first byte and shift it left 8 bits, ex. 
    return value;
}

//helper to parse command line options
int parse_read_opts(int argc, char *argv[], read_opt *options){
    int opt;
    int number;

    //if user doesnt provide options, use default values
    options->inputFile = NULL;
    options->outputFile = NULL;
    options->event = -1; //-1 for every event
    options->topN = 0; //0 for all records
    
    optind = 1; //reset getopt index
    while ((opt = getopt(argc, argv, "i:o:e:t:")) != -1){ //-1 signals end of options
        switch (opt){
            case 'i':
                options->inputFile = optarg; 
                break;

            case 'o':
                options->outputFile = optarg;
                break;

            case 'e':
                if (strcmp(optarg, "IN") == 0) options->event = 0;
                else if (strcmp(optarg, "OUT") == 0) options->event = 1;
                else if (strcmp(optarg, "ADJ") == 0) options->event = 2;
                else if (strcmp(optarg, "ALERT") == 0) options->event = 3;
                else {
                    fprintf(stderr, "Invalid event type.\n");
                    return 1;
                }
                break;

            case 't':
                number = atoi(optarg);
                if (number < 1){
                    fprintf(stderr, "Invalid, -t needs at least 1.\n"); //assuming user wont put -t "0"
                    return 1;
                }
                if (number > 65535){
                    fprintf(stderr, "Invalid, -t has a maximum of 65535.\n");
                    return 1;
                }
                options->topN = number;
                break;
            
            default:
                fprintf(stderr, "-u for usage\n");
                return 1;
        }
    }

    if (options->inputFile == NULL){
        fprintf(stderr, "Mising input file.\n");
        return 1;
    }
    return 0;
}

//helper to check andread header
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

    //record count(5-6) convert two bytes to a 16-bit unsigned integer
    header->rec_cnt = bytes_to_16int(temp_header_chars + 5);
    
    //check version flag (7)
    if (temp_header_chars[7] != 0){ //check version flag byte, should be 0
        fprintf(stderr, "File has wrong version flag.\n");
        return 1;
    }
    header->ver_flag = temp_header_chars[7]; //copy version flag into header structure

    
    return 0;
}



void readInventory(int argc, char *argv[]){
    FILE *fp;
    bin_header header;;
    read_opt options;
    Record *records;

    //call helper to read and check options from command line
    if (parse_read_opts(argc, argv, &options) != 0){
        exit(EXIT_FAILURE);
    }
    
    //open the input file for reading in binary mode
    fp = fopen(options.inputFile, "rb");
    if (fp == NULL){
        fprintf(stderr, "Failed to open input file.\n");
        exit(EXIT_FAILURE);
    }

    //call helper to check and read the header from the file
    if (readHeader(fp, &header) != 0){
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    
    //call helper to load records. (position is past the header at this point[8bytes])
    //records = load_recs(fp, header.rec_cnt);
    fclose(fp);
    if (records == NULL){
        exit(EXIT_FAILURE);
    }

    //temporary test(DELETE)
    //test_recs(records, header.rec_cnt);

    //call helper to free mem
    //free_recs(records, header.rec_cnt);

}
