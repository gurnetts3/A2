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

//struct for read options
typedef struct{
    char *inputFile;  //-i, pointer to input file name
    char *outputFile; //-o, pointer to output file name or NULL
    int event;        //-e, in/out/adj/alert or -1 for every event
    int topN;         //-t, 0 for all records
} read_opt;

//purpose: convert two bytes to a 16-bit unsigned integer (max 65535)
//parameters: pointer to first byte of the two-byte value to convert
//returns: the value of the 16bit int
unsigned int bytes_to_16int(unsigned char bytes[]);

void free_recs(Record *records, unsigned int count);

void free_rec_sku_note(Record *record);

//purpose: parse command line options for reading inventory records
//parameters: argc(number of command line arguments)
//            argv(array of command line arguments)
//            options(pointer to read_opt struct)
//returns: 0 or 1 (pass or fail)
int parse_read_opts(int argc, char *argv[], read_opt *options);

//purpose: read and parse binary header from file
//parameters: fp(pointer to file that header is read from)
//            header(pointer to the bin_header struct)
//returns: 0 or 1 (pass or fail)
int readHeader(FILE *fp, bin_header *header);

Record *load_recs(FILE *fp, unsigned int rec_cnt);

int read_rec(FILE *fp, Record *record);

int read_sku(FILE *fp, Record *record, unsigned char sku_len);

int read_note(FILE *fp, Record *record, int run_len);

//purpose: read and display inventory records from bin file
//parameters: argc(number of command line arguments)
//            argv(array of command line arguments)
//returns: none
void readInventory(int argc, char *argv[]);


#endif 
