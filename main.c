/* main.c
 * 
 * Author: <TODO: your name here>
 * Lab instructor: <TODO: Your lab instructor's name here>
 * Lecture instructor: <TODO: Your lecture instructor's name here>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include "sharedInv.h"
#include <getopt.h>

void printUsage(void){
    printf("Usage: -i <filename> [options]\n");
    printf("-i filename: input file(.log for pack, .bin for read)REQUIRED\n");
    printf("-o filename: output file\n");
    printf("-s          sort records by timestamp oldest->newest(.log)\n");
    printf("-c          collapse duplicate records(.log)\n");
    printf("-e type:    filter records by event type(.bin)\n");
    printf("-t N:       only show the top N records(.bin). If you want see all records, don't use this\n");
    printf("-u          print usage and exit\n");
}
    

int main(int argc, char *argv[]){
	int opt;
    char *inputFile = NULL;
    //char *outputFile = NULL;
    char *extension;
    int sort_flag = 0;
    int collapse_flag = 0;
    int event_flag = 0;
    int top_flag = 0;
    int usage_flag = 0;

    while ((opt = getopt(argc, argv, "i:o:sce:t:u")) != -1) {
        switch (opt) {
            case 'i':
                inputFile = optarg;
                break;
            //case 'o':
                //outputFile = optarg;
                //break;
            case 's':
                sort_flag = 1;
                break;
            case 'c':
                collapse_flag = 1;
                break;
            case 'e':
                event_flag = 1;
                break;
            case 't':
                top_flag = 1;
                break;
            case 'u':
                usage_flag = 1;
                break;
            default:
                printUsage();//if unknown option or missing argument, print usage and exit
                exit(EXIT_FAILURE);
        }
    }
    
    //check usage flag
    if (usage_flag == 1){
        printUsage();
        exit(EXIT_SUCCESS);
    }
    //check input file (required)
    if (inputFile == NULL){
        printUsage();
        exit(EXIT_FAILURE);
    }
    //check file extension
    extension = strrchr(inputFile, '.');//finds last occurence of specified char in string, returns pointer to the character
    
    //file extension required
    if (extension == NULL){
        printUsage();
        exit(EXIT_FAILURE);
    }
    //file extension must be .log or .bin
    //.log
    if (strcmp(extension, ".log") == 0){
        
        //error check for -e or -t
        if (event_flag == 1 || top_flag == 1) {//
            fprintf(stderr, "-e and -t can only be used for .bin files\n");
            exit(EXIT_FAILURE);
        }

        printf("-----PACK INVENTORY-----\n");
        packInventory(argc, argv);
    }
    
    //.bin
    else if (strcmp(extension, ".bin") == 0){

        //error check for -s or -c
        if (sort_flag == 1 || collapse_flag == 1) {
            fprintf(stderr, "-s and -c can only be used for .log files\n");
            exit(EXIT_FAILURE);
        }

    printf("-----READ INVENTORY-----\n");
    readInventory(argc, argv);
    }

    else{
        fprintf(stderr, "only .bin and .log files\n");
        exit(EXIT_FAILURE);
    }
	return 0;
}
