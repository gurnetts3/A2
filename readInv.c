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
#include <getopt.h>
#include "readInv.h"
#include "sharedInv.h"
#include <getopt.h>

//helper for record count to convert it to an int big endain
unsigned int bytes_to_16int(unsigned char bytes[]){ //gets passed pointer to beginning of bytes
    unsigned int value;

    value = (bytes[0] << 8) | bytes[1]; //take first byte and shift it left 8 bits
    return value;
}

//helper to free memory for records
void free_recs(Record *records, unsigned int count){
    unsigned int i;
    for (i = 0; i < count; i++){
        free_rec_sku_note(&records[i]); //free sku and note for each record
    }
    free(records); //free the array itself
}

//helper to free memory for record fields
void free_rec_sku_note(Record *record){
    free(record->sku); //free(NULL) is safe
    free(record->note);
    record->sku = NULL; //set to NULL after freeing(so cant free mem twice)
    record->note = NULL;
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
    while ((opt = getopt(argc, argv, "i:o:e:t:")) != -1){ //-1 for end of options
        switch (opt){
            case 'i':
                options->inputFile = optarg; 
                break;

            case 'o'://would print invalid option if user puts -o without a filename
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
    //only a check if readInv is called directly w/o input file(DELETE)
    if (options->inputFile == NULL){
        fprintf(stderr, "Mising input file.\n");
        return 1;
    }
    return 0;
}

//helper to check and read header
int read_header(FILE *fp, bin_header *header){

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

    //record count(5-6) convert two bytes to a 16-bit unsigned integer(big endian)
    header->rec_cnt = bytes_to_16int(temp_header_chars + 5);
    
    //check version flag (7)
    if (temp_header_chars[7] != 0){ //check version flag byte, should be 0
        fprintf(stderr, "File has wrong version flag.\n");
        return 1;
    }
    header->ver_flag = temp_header_chars[7]; //copy version flag into header structure

    
    return 0;
}

//helper to load records into array
Record *load_recs(FILE *fp, unsigned int rec_cnt){
    Record *records;
    unsigned int capacity = INIT_SIZE;
    unsigned int loaded = 0;

    //start with initial capacity
    records = malloc(capacity * sizeof(Record));
    if (records == NULL){
        fprintf(stderr, "Couldn't allocate memory for records.\n");
        return NULL;
    }

    //load records from file
    while (loaded < rec_cnt){ //based on the rec_cnt from header

        //if array full, double capacity
        if (loaded == capacity){
            capacity = capacity * 2;

            records = realloc(records, capacity * sizeof(Record));
            
            //check if realloc failed
            if (records == NULL){//realloc failed and original mem is lost
                fprintf(stderr, "Couldn't allocate memory for records.\n");
                exit(EXIT_FAILURE); //original mem is lost so program exits
            }
        }

        //read record into array
        if (read_rec(fp, &records[loaded]) != 0){
            fprintf(stderr, "Couldn't read record.\n");
            free_recs(records, loaded); //only free records that loaded
            return NULL;
        }

        loaded++;
    }
    
    return records;
}

//helper to read a single record from file
int read_rec(FILE *fp, Record *record){
    unsigned char fixed_bytes[7]; //timestamp(4) + event(1) + quantity(1) + sku(1)
    int run_len;

    record->sku = NULL; //free(NULL) is safe
    record->note = NULL;
    record->timestamp = 0;

    //read 7 fixed bytes
    fread(fixed_bytes, 1, 7, fp);
    record->event = fixed_bytes[4]; //event 
    record->quantity = (char)fixed_bytes[5]; //quantity


    //check event byte first to make sure reserved bits arent set
    if ((record->event & 0xF0) != 0){ //check: xxxx xxxx & 1111 0000 = xxxx 0000-> x should be 0
        fprintf(stderr, "Reserved bits are set in event byte.\n");
        return 1;
    }

    //check run length 
    run_len = ((record->event >> 3) & 1); //check: xxxx 1xxx >> 3 = 0000 0001 & 0000 0001 = 1 or 0

    //check SKU
    //helper for reading SKU and note from file, returns 0 or 1
    if (read_sku(fp, record, fixed_bytes[6]) != 0){ //pass the sku length byte to read_sku
        return 1;
    }

    //check note
    //helper for reading note from file, returns 0 or 1
    if (read_note(fp, record, run_len) != 0){ //pass the note length byte to read_note
        return 1;
    }

    return 0;
}

//helper function to read sku
int read_sku(FILE *fp, Record *record, unsigned char sku_len){
    //check sku length is in range(0-64)->assume skulen is >=1
    if (sku_len > MAX_SKU_LEN){
        fprintf(stderr, "SKU length too big and cant be 0.\n");
        return 1;
    }
    record->sku = malloc(sku_len + 1); //+1 for \0. ex: skulen =7, sku:sku2003, have to malloc for sku2003\0
    if (record->sku == NULL){
        fprintf(stderr, "Couldn't allocate memory for SKU.\n");
        return 1;
    }

    fread(record->sku, 1, sku_len, fp); //read sku_len bytes into record->sku

    record->sku[sku_len] = '\0'; //null terminate the string

    return 0;
}

//helper function to read note
int read_note(FILE *fp, Record *record, int run_len){
    unsigned char note_len_byte;
    unsigned int note_len;

    //read the note length byte
    fread(&note_len_byte, 1, 1, fp); //read 1 byte into note_len_byte
    note_len = note_len_byte; //convert to int

    //check if run length is set which is first byte
    if (run_len == 1){
    //if run length is set, note length must be 2-254 (first byte is run length)
      if (note_len < 2 || note_len > MAX_NOTE_LEN + 1){//note length can be 255(note max is 254 + 1 for run length byte)
          fprintf(stderr, "Note length must be between 2-254 characters when run length is set.\n");
          free_rec_sku_note(record); //free sku and note if allocated
          return 1;
      }
    }
    //if run length is not set, note length can be 1-254(has to have at least a hyphen)
    else{
        if (note_len < 1 || note_len > MAX_NOTE_LEN){
            fprintf(stderr, "Note length must be between 1-254 characters.\n");
            free_rec_sku_note(record); //free sku and note if allocated
            return 1;
        }
    }

    record->note = malloc(note_len + 1); //+1 for \0
    if (record->note == NULL){
        fprintf(stderr, "Couldn't allocate memory for note.\n");
        free_rec_sku_note(record); //free sku and note if allocated
        return 1;
    }

    fread(record->note, 1, note_len, fp); //read note_len bytes into record->note

    record->note[note_len] = '\0'; //null terminate the string

    return 0;
}

//helper to find a sku in the totals array
//returns the index of the sku or -1
int find_sku(sku_total *totals, int sku_count, char *sku){
    int i;
    for (i = 0; i < sku_count; i++){
        if (strcmp(totals[i].sku, sku) == 0){ //strcmp returns 0 if the strings are the same
            return i;
        }
    }
    return -1;
}

//helper to sum records and build array of totals for each sku
sku_total *sum_recs(Record *records, unsigned int cnt, int event_type, top_report *count_report, int *num_skus){
    sku_total *totals;
    int capacity = INIT_SIZE;
    int found;
    int type;
    long run;
    long qty;
    unsigned int i;

    count_report->total = 0;
    count_report->alerts = 0;
    count_report->flagged = 0;
    *num_skus = 0;

    //initialize totals array
    totals = malloc(capacity * sizeof(sku_total));
    if (totals == NULL){
        fprintf(stderr, "Couldn't allocate memory for totals.\n");
        return NULL;
    }

    for (i = 0; i < cnt; i++){
        //process each record
        type = records[i].event & 3; //bits 0-1 of event byte

        //-e:skip every record that isnt of chosen type
        if (event_type != -1 && type != event_type){
            continue;
        }

        //collapsed record(bit3), count is first byte of note
        run = 1;
        if(((records[i].event >> 3) & 1) == 1){ //check if bit3 is set
            run = (unsigned char)records[i].note[0]; //count is first byte of note
        }

        //qty of one event * num of events
        qty = (signed char)records[i].quantity * run;

        count_report->total += run;
        if (type == ALERT){
            count_report->alerts += run;
        }
        if (((records[i].event >> 2) & 1) == 1){//check flagged bit(bit2)
            count_report->flagged += run;
        }
        
        //helper to find this sku in the totals or add it if its new
        found = find_sku(totals, *num_skus, records[i].sku);
        if (found == -1){
            //sku not found, add it
            if (*num_skus == capacity){ //array full
                capacity *= 2; //resize the array
                totals = realloc(totals, capacity * sizeof(sku_total));
                if (totals == NULL){
                    fprintf(stderr, "Couldn't allocate memory for totals.\n");
                    exit(EXIT_FAILURE);
                }
            }
            found = *num_skus;
            totals[found].sku = records[i].sku; //points at the sku in records array
            totals[found].net = 0;
            totals[found].moved = 0;
            *num_skus += 1;
        }

    

        //net stock: in+, out-, ad+/-    top items: in+, out+, adj+/-
        //Note: alert has no quantity
        if (type == IN || type == ADJ){ //adj(+(-qty)) is still subtracting
            totals[found].net += qty;
            totals[found].moved += qty;
        }
        else if (type == OUT){
            totals[found].net -= qty;
            totals[found].moved += qty; //+ for moved
        }
    }
    return totals;

}

//helper for qsort: compares two sku_total structs by sku (alphabetical)
//qsort hands us pointers to two array elements as void pointers, so we cast them to sku_total pointers
int compare_sku(const void *a, const void *b){
    const sku_total *first = a;
    const sku_total *second = b;

    return strcmp(first->sku, second->sku); //negative if first comes first, 0 if equal, positive if second comes first
}

//helper for qsort: compares two sku_total structs by moved total, biggest first
//if two skus have the same total, alphabetical order decides
int compare_moved(const void *a, const void *b){
    const sku_total *first = a;
    const sku_total *second = b;

    if (first->moved > second->moved){
        return -1; //first has moved more, so it goes first
    }
    if (first->moved < second->moved){
        return 1;
    }
    return strcmp(first->sku, second->sku); //same total: alphabetical
}

//helper to sort the totals alphabetically by sku
void sort_by_sku(sku_total *totals, int sku_count){
    qsort(totals, sku_count, sizeof(sku_total), compare_sku);
}

//helper to sort the totals from the most moved to the least
void sort_by_moved(sku_total *totals, int sku_count){
    qsort(totals, sku_count, sizeof(sku_total), compare_moved);
}

//helper to print the report
void print_report(FILE *out, top_report *counts, sku_total *totals, int sku_count, int top_n){
    int i;
    int limit;

    fprintf(out, "Total events: %ld\n", counts->total);
    fprintf(out, "Alerts: %ld\n", counts->alerts);
    fprintf(out, "Flagged: %ld\n", counts->flagged);

    fprintf(out, "Net stock:\n");
    sort_by_sku(totals, sku_count);
    for (i = 0; i < sku_count; i++){
        fprintf(out, "%s %ld\n", totals[i].sku, totals[i].net);
    }

    fprintf(out, "Top items:\n");
    sort_by_moved(totals, sku_count);
    limit = sku_count; //-t 0 (not given) shows every sku
    if (top_n > 0 && top_n < sku_count){
        limit = top_n;
    }
    for (i = 0; i < limit; i++){
        fprintf(out, "%s %ld\n", totals[i].sku, totals[i].moved);
    }
}

void readInventory(int argc, char *argv[]){
    FILE *fp;
    FILE *out;
    char *out_name;
    bin_header header;;
    read_opt options;
    Record *records;
    sku_total *totals;
    top_report counts;
    int sku_count;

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
    if (read_header(fp, &header) != 0){
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    
    //call helper to load records. (position is past the header at this point[8bytes])
    records = load_recs(fp, header.rec_cnt);
    fclose(fp);
    if (records == NULL){
        exit(EXIT_FAILURE);
    }

    //call helper to add everything in one pass(-e flag)
    totals = sum_recs(records, header.rec_cnt, options.event, &counts, &sku_count);

    //report defaults to report.log
    out_name = options.outputFile;
    if (out_name == NULL){
        out_name = "report.log";
    }
    out = fopen(out_name, "w");
    if (out == NULL){
        fprintf(stderr, "Failed to open output file.\n");
        free(totals);
        free_recs(records, header.rec_cnt);
        exit(EXIT_FAILURE);
    }

    print_report(out, &counts, totals, sku_count, options.topN);
    fclose(out);

    //call helper to free mem
    free(totals);
    free_recs(records, header.rec_cnt);
}