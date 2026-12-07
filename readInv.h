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

//struct for totals of one sku
typedef struct{
    char *sku; //pointer to SKU string inside records array
    long net; //net stock, in+, out-, adj+/-
    long moved; //top items total, in+, out+, adj+/-
} sku_total;

//struct for top of report
typedef struct{
    long total; //total events
    long alerts; //ALERT evemnts
    long flagged; //flagged events
} top_report;

//purpose: convert two bytes to a 16-bit unsigned integer (max 65535)
//parameters: pointer to first byte of the two-byte value to convert
//returns: the value of the 16bit int
unsigned int bytes_to_16int(unsigned char bytes[]);

//purpose: free memory for array of Record structs
//parameters: records(pointer to array of Record structs), count(number of records in the array)
//returns: none
void free_recs(Record *records, unsigned int count);

//purpose: free memory for sku and note fields of a Record struct
//parameters: record(pointer to Record struct)
//returns: none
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
int read_header(FILE *fp, bin_header *header);

//purpose: load records from file into an array of Record structs
//parameters: fp(pointer to file), rec_cnt(number of records to load)
//return: pointer to array of Record structs or NULL if failed
Record *load_recs(FILE *fp, unsigned int rec_cnt);

//purpose: helper for load_recs - read a single record
//parameters: fp(pointer to file), record(pointer to Record struct)
//return: 0 or 1 (pass or fail)
int read_rec(FILE *fp, Record *record);

//purpose: helper for read_rec - read the SKU
//parameters: fp(pointer to file), record(pointer to Record struct), sku_len(length of SKU)
//return: 0 or 1 (pass or fail)
int read_sku(FILE *fp, Record *record, unsigned char sku_len);

//purpose: helper for read_rec - read the note
//parameters: fp(pointer to file), record(pointer to Record struct), run_len(length of note)
//return: 0 or 1 (pass or fail)
int read_note(FILE *fp, Record *record, int run_len);

//purpose: read and display inventory records from bin file
//parameters: argc(number of command line arguments)
//            argv(array of command line arguments)
//returns: none
void readInventory(int argc, char *argv[]);

//purpose: find a sku in the totals array
//parameters: totals(array of sku_total structs), sku_count(how many are in it), sku(the sku to look for)
//returns: index of the sku or -1 
int find_sku(sku_total *totals, int sku_count, char *sku);

//purpose: sum records and build array of totals for each sku
//parameters: records(pointer to array of Record structs), cnt(number of records), event_type(event type to filter by), count_report(pointer to top_report struct), num_skus(pointer to integer for number of SKUs)
//returns: pointer to array of sku_total structs or NULL if failed
sku_total *sum_recs(Record *records, unsigned int cnt, int event_type, top_report *count_report, int *num_skus);

//purpose: compare function for qsort, orders two sku_total structs alphabetically by sku
//parameters: a, b(pointers to the two sku_total structs being compared)
//returns: negative if a comes first, 0 if the skus are the same, positive if b comes first
int compare_sku(const void *a, const void *b);

//purpose: compare function for qsort, orders two sku_total structs by moved total, biggest first (ties alphabetical)
//parameters: a, b(pointers to the two sku_total structs being compared)
//returns: negative if a comes first, positive if b comes first
int compare_moved(const void *a, const void *b);

//purpose: sort the totals alphabetically by sku (uses qsort)
//parameters: totals(array of sku_total structs), sku_count(how many are in it)
//returns: none
void sort_by_sku(sku_total *totals, int sku_count);

//purpose: sort the totals from the most moved to the least moved (uses qsort)
//parameters: totals(array of sku_total structs), sku_count(how many are in it)
//returns: none
void sort_by_moved(sku_total *totals, int sku_count);

//purpose: print the report (counts, net stock, top items)
//parameters: out(where to print), counts(report counts), totals(array of sku_total structs),
//            sku_count(how many are in it), top_n(-t value, 0 for all)
//returns: none
void print_report(FILE *out, top_report *counts, sku_total *totals, int sku_count, int top_n);

#endif 
