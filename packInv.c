/* packInv.c
 *
 * Author: Ben C.
 * Lab instructor: Hanan S.
 * Lecture instructor: Hana S.

 acknowledgement: sprintf was researched from the following site:
 https://www.tutorialspoint.com/c_standard_library/c_function_sprintf.htm
 */

#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "sharedInv.h"
#include "packInv.h"





void packInventory(int argc, char *argv[])
{
    // Open File
    FILE *src, *out, *outRead;
    int opt;
    char *inputFile = NULL;
    char *outputFile = NULL;
    int sort_flag = 1, collapse_flag = 1;

    optind = 1; 

    while ((opt = getopt(argc, argv, "i:o:s:c:")) != -1) 
    {
        switch (opt) 
        {
            case 'i':
                inputFile = optarg;
                break;
            case 'o':
                outputFile = optarg;
                break;
            case 's':
                if(strcmp(optarg, "0") == 0)
                {
                    sort_flag = 0;
                }
                break;
            case 'c':
                if(strcmp(optarg, "0") == 0)
                {
                    printf("COLLAPSE FLAG SET\n");
                    collapse_flag = 0;
                }
                break;
            case '?':
                break;
            default:
                printf("Failure to capture commandline flag\n");
                exit(EXIT_FAILURE);
        }
    }

    //check input file (required)
    if (inputFile == NULL) 
    {
        printf("Input NULL\n");
        exit(EXIT_FAILURE);
    }            

    src = fopen(inputFile, "r");
    if (src == NULL)
    {
        fprintf(stderr,"Unable to open %s.", inputFile);
        exit(1);
    }

    // Read header
    char line[400]; // Counted max is 350, but overhead to test for now.
    if(fgets(line, sizeof(line), src) != NULL)
    {   
        int check = (checkHeader(line));

        if (check == 0)
        {
            printf("%s",line);
        }
        else
        {
            printf("Header missing or incorrect format.");
            exit(1);
        }
    }

    // Create Header and HeaderLL
    Header header = {INVP,VERSION, 0,0};
    HeaderLL hLL = {header, NULL};

    // Iterate through lines in log
    while(fgets(line, sizeof(line), src) != NULL)
    {
        int check;

        // DATETIME
        char * token = strtok(line, "|\n");
        check = checkDayTime(token);
        
        if (check == 1)
        {
            continue;
        }

        int yr, mon, da, hr, min, sec;

        //struct tm dt = {0};
        sscanf(token,"%d/%d/%d %d:%d:%d\n", &da, &mon, &yr, &hr, &min, &sec);

        //dt.tm_mon -=1;
        //dt.tm_year-=1900;
        //dt.tm_isdst = -1;

        //time_t unixTime = mktime(&dt);
        int unixTime = 0;
        int date = 0;
        unixTime = getUnixTime(yr,mon,da,hr,min,sec);
        date = getUnixTime(yr, mon, da, 0,0,0);

        // EVENT
        token = strtok(NULL, "|\n");
        check = checkEvent(token);

        if (check == 1)
        {
            continue;
        }

        int eLen = strlen(token);
        char event[eLen];
        strcpy(event, token);

        EventByte eB = {0};
        eB.eventType = assignEventType(event);
        eB.flagFR = assignFlagForReview(event);
        eB.runLM = 0;
        eB.reserved = 0x0;

        unsigned char eventByte = (eB.eventType << 0) | (eB.flagFR) << 2 |
                                     (eB.runLM) << 3 | (eB.reserved) << 4;

        // ITEM
        token = strtok(NULL, "|\n");
        check = checkSKU(token);

        if (check == 1)
        {
            continue;
        }

        int iLen = strlen(token);
        char item[iLen];
        strcpy(item, token);

        // QUANTITY
        token = strtok(NULL, "|\n");
        check = checkQuantity(token);

        if (check == 1)
        {
            continue;
        }

        char quantity;
        sscanf(token, "%hhd", &quantity);

        //NOTE
        token = strtok(NULL, "|\n");
        check = checkNote(token);

        if (check == 1)
        {
            continue;
        }

        int nLen = strlen(token);
        char note[nLen];
        strcpy(note, token);

        // Increment count of records
        hLL.header.recordCount += 1;

        // Test print
        printf("%.2d/%.2d/%.2d %.2d:%.2d:%.2d|%6s|%s|%3hhd|%s\n", 
            da, mon, yr, hr, min, sec, 
            event, item, quantity, note);
        // printf("%jd\n", (intmax_t)unixTime); - UNIX TIME PRINT FOR TESTING

        // Add to LL chain
        Record record = {unixTime, eventByte, quantity, item, note};
        ElementLL eLL = {record, iLen, nLen, date, 1, NULL};

        if (collapse_flag == 0)
        {
            printf("CheckCollapse\n");
            check = checkCollapse(eLL, &hLL, eB);

            if (check == 1)
            {
                assignToLL(eLL, &hLL);
            }
        }
        else
        {
            assignToLL(eLL, &hLL);
        }
        

    }

    // sort
    if (sort_flag == 0)
    {
        sortRecords(&hLL);
    }

    // Demo Testing
    printf("Header Element:\n");
    printf("FileType: %s Version: %hhu Record Count: %hu Version Flag: %hhu\n", 
            hLL.header.fileType, hLL.header.version, hLL.header.recordCount, hLL.header.versionFlag);

    testPrintLL(hLL);

    // Write Binary
    out = fopen(outputFile, "wb");
    if (out == NULL)
    {
        fprintf(stderr,"Unable to open %s.", outputFile);
        exit(1);
    }

    writeHeader(out, hLL);

    writeElements(out,hLL);



    fclose(out);

    outRead = fopen(outputFile, "rb");
    if (outRead == NULL)
    {
        fprintf(stderr,"Unable to open %s.", outputFile);
        exit(1);
    }

    testReadFromBinary(outRead);


    freeLL(&hLL);

    fclose(src);

}

int checkHeader(char * line)
{
    char test[] = "<datetime>|<event>|<item>|<quantity>|<note>\n";
    if (strcmp(line, test) == 0)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int checkDayTime(char * line)
{
    int mday, mon, year, hour, min, sec;
    if(sscanf(line,"%d/%d/%d %d:%d:%d\n", &mday, &mon, &year, &hour, &min, &sec) == 6)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int checkEvent(char * line)
{
    if(strcmp(line,"IN") == 0 || strcmp(line,"OUT") == 0 || strcmp(line,"ADJ") == 0 || strcmp(line,"ALERT") == 0 ||
       strcmp(line,"IN*") == 0 || strcmp(line,"OUT*") == 0 || strcmp(line,"ADJ*") == 0 || strcmp(line,"ALERT*") == 0)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int checkSKU(char * line)
{
    if (strlen(line) <= MAX_SKU_LEN && strstr(line, "SKU") != NULL)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int checkQuantity(char * line)
{
    signed int test;
    sscanf(line, "%d", &test);

    if (test >= MIN_QUANTITY && test <= MAX_QUANTITY)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

int checkNote(char * line)
{
    if (strstr(line, "-") != NULL || strlen(line) > 0 )
    {
        if (strlen(line) <= MAX_NOTE_LEN)
        {
            return 0;
        }
        else
        {
            return 1;
        }
    }
    else
    {
        return 1;
    }
}

int assignEventType(char * event)
{
    if (strstr(event,"IN"))
    {
        return IN;
    }
    else if (strstr(event,"OUT"))
    {
        return OUT;
    }
    else if (strstr(event,"ADJ"))
    {
        return ADJ;
    }
    else
    {
        return ALERT;
    }
}

int assignFlagForReview(char * event)
{
    if (strstr(event, "*"))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

void assignToLL(ElementLL eLL, HeaderLL * hLL)
{
    ElementLL * newELL = malloc(sizeof(ElementLL));
    if(newELL == NULL)
    {
        fprintf(stderr,"Failed to allocate memory for ElementLL");
        exit(1);
    }

    * newELL = eLL;

    newELL->record.sku = malloc(sizeof(char) * (newELL->SKULen + 1));
    strcpy(newELL->record.sku, eLL.record.sku);

    newELL->record.note = malloc(sizeof(char) * (newELL->NoteLen + 1));
    strcpy(newELL->record.note, eLL.record.note);

    if (hLL->nextElement == NULL)
    {
        hLL->nextElement = newELL;
    }
    else
    {
        ElementLL * next = hLL->nextElement;

    while (next->nextElement != NULL)
    {
        next = next->nextElement;
    }

    next->nextElement = newELL;
    }
    
}

void testPrintLL(HeaderLL hLL)
{
    ElementLL * next = hLL.nextElement;
    int c = 0;

    printf("Elements:\n");

    while(next != NULL)
    {
        Record r = next->record;
        c++;
        printf("element: %2d timestamp: %u event: %u quantity: %2d S#: %d SKU: %s N#: %2d note: %s\n",
             c, r.timestamp, r.event, r.quantity, next->SKULen,r.sku, next->NoteLen, r.note);
        next = next->nextElement;
    }
}

void freeLL(HeaderLL * hLL)
{
    ElementLL * current = hLL->nextElement;

    while (current != NULL)
    {
        ElementLL * temp = current->nextElement;
        free(current->record.sku);
        free(current->record.note);
        free(current);
        current = temp;
    }

    hLL->nextElement = NULL;
}

void testReadFromBinary(FILE * outRead)
{
    fseek(outRead, 0, SEEK_END);
    long fileSize = ftell(outRead);
    rewind(outRead);

    char testByte;
    size_t canRead = fread(&testByte, 1, 1, outRead);
    rewind(outRead);

    printf("DEBUG -> File size: %ld bytes | Can read: %zu (ferror: %d)\n", 
       fileSize, canRead, ferror(outRead));

    Header rH = {0};
    fread(&rH.fileType, sizeof(char), 4, outRead);
    fread(&rH.version, sizeof(unsigned char), 1, outRead);
    fread(&rH.recordCount, sizeof(unsigned short int), 1, outRead);
    fread(&rH.versionFlag, sizeof(char), 1, outRead);

    rH.recordCount = (rH.recordCount >> 8) | (rH.recordCount << 8);

    printf("Test Read From Binary:\n");
    printf("FileType: %s Version: %hhu Record Count: %hu Version Flag: %hhu\n", 
            rH.fileType, rH.version, rH.recordCount, rH.versionFlag);

    
    printf("Elements:\n");
    for (int x = 0; x < rH.recordCount; x++)
    {
        ElementLL * element = malloc(sizeof(ElementLL));
        if(element == NULL)
        {
            fprintf(stderr,"Failed to allocate memory for ElementLL");
            exit(1);
        }
        
        fread(&element->record.timestamp, sizeof(unsigned int),1,outRead);
        fread(&element->record.event, sizeof(unsigned char),1,outRead);
        fread(&element->record.quantity, sizeof(char),1,outRead);

        fread(&element->SKULen, sizeof(char),1,outRead);
        element->record.sku = malloc(sizeof(char) * (element->SKULen + 1)); 
        fread(element->record.sku, sizeof(char),element->SKULen,outRead);
        element->record.sku[(unsigned char)element->SKULen] = '\0';


        fread(&element->NoteLen, sizeof(char),1,outRead);
        element->record.note = malloc(sizeof(char) * (element->NoteLen + 1));
        fread(element->record.note, sizeof(char),element->NoteLen,outRead);
        element->record.note[(unsigned char)element->NoteLen] = '\0';

        int c = x + 1;
        printf("element: %2d timestamp: %u event: %u quantity: %2d S#: %d SKU: %s N#: %2d note: %s\n",
                c, element->record.timestamp, element->record.event, element->record.quantity, 
                element->SKULen,element->record.sku, element->NoteLen, element->record.note);

        free(element->record.sku);
        free(element->record.note);
        free(element);

        element = NULL;
    }

}

void writeHeader(FILE * out, HeaderLL hLL)
{
    unsigned short int bitSwapRecordCount = (hLL.header.recordCount >> 8) | (hLL.header.recordCount << 8);

    fwrite(&hLL.header.fileType, sizeof(char),4,out);
    fwrite(&hLL.header.version, sizeof(unsigned char),1,out);  
    fwrite(&bitSwapRecordCount, sizeof(unsigned short int),1,out);
    fwrite(&hLL.header.versionFlag, sizeof(char),1,out);
}

void writeElements(FILE * out, HeaderLL hLL)
{
    ElementLL * element = hLL.nextElement;
    if(element == NULL)
    {
        fprintf(stderr, "failed to assign element from header");
        exit(1);
    } 

    /*
    fwrite(&element->record.timestamp, sizeof(unsigned int),1,out);
    fwrite(&element->record.event, sizeof(unsigned char),1,out);
    fwrite(&element->record.quantity, sizeof(char),1,out);
    fwrite(&element->SKULen, sizeof(char),1,out);
    fwrite(&element->record.sku, sizeof(char),element->SKULen,out);
    fwrite(&element->NoteLen, sizeof(char),1,out);
    fwrite(&element->record.note, sizeof(char),element->NoteLen,out);
    */

    while(element != NULL)
    {
        fwrite(&element->record.timestamp, sizeof(unsigned int),1,out);
        fwrite(&element->record.event, sizeof(unsigned char),1,out);
        fwrite(&element->record.quantity, sizeof(char),1,out);
        fwrite(&element->SKULen, sizeof(char),1,out);
        fwrite(element->record.sku, sizeof(char),element->SKULen,out);
        fwrite(&element->NoteLen, sizeof(char),1,out);
        fwrite(element->record.note, sizeof(char),element->NoteLen,out);

        element = element->nextElement;
    }  
}

int isLeapYear(int year){
  if (year % 400 == 0)
    return 1;
  else if ((year % 4 == 0) && (year % 100 != 0))
    return 1;
  
  return 0;
}

int daysInMonth(int y, int m){
  if ((m == 4)||(m == 6)||(m == 9)||(m == 11))
    return 30;
  else if ((m == 2) && isLeapYear(y))
    return 29;
  else if ((m == 2) && (!isLeapYear(y)))
    return 28;
  else
    return 31;
}

int getUnixTime(int yr, int mon, int da, int hr, int min, int sec){

  int totalDays=0, seconds=0;

  //Calculate no. of seconds since 1970-01-01 00:00:00                                                              
  for (int y = 1970; y < yr; y++){
    if (isLeapYear(y))
      seconds += 86400*366;
    else
      seconds += 86400*365;
  }

  totalDays = da-1;
  
  for (int m=1 ; m < mon ; m++)
    totalDays += daysInMonth(yr, m);

  seconds += totalDays*86400 + hr*3600 + min*60 + sec;

  return seconds;
}

void sortRecords(HeaderLL * hLL)
{
    ElementLL *current = NULL, *next = NULL, *previous = NULL;

    current = hLL->nextElement;

    int repeat = 0;

    // traverse the LL until no swaps are made
    while (repeat == 0)
    {
        repeat = 1;

        previous = NULL;
        current = hLL->nextElement;

        // begin the traversal through the LL
        while (current != NULL && current->nextElement !=NULL)
        {
            next = current->nextElement;

            // check if current is greater than next
            if(current->record.timestamp > next->record.timestamp)
            {
                // check if the previous is the header or element
                // then assign its next to next
                if (previous == NULL)
                {
                    hLL->nextElement = next;
                }
                else
                {
                    previous->nextElement = next;
                }

                // currents nextElement is next, and next's nextElement is current
                current->nextElement = next->nextElement;
                next->nextElement = current;

                // repoint previous to behind current
                previous = next;

                // indicate that a swap was made
                repeat = 0;
            }
            // if not greater, then move the previous and current
            else
            {
                previous = current;
                current = current->nextElement;
            }
        }
    }


}

int checkCollapse(ElementLL eLL, HeaderLL * hLL, EventByte eB)
{
    ElementLL *check = hLL->nextElement, *prev = NULL;
    printf("In Function\n");

    // traverse LL
    while (check != NULL)
    {
        // update check if date matches
        if (check->date == eLL.date && (check->record.event & 0x03) == eB.eventType 
            && eB.flagFR == ((check->record.event >> 2) & 0x01)
            && check->record.quantity == eLL.record.quantity
            && strcmp(check->record.sku, eLL.record.sku)==0
            && strstr(check->record.note, eLL.record.note) != NULL)
        {
            printf("Condition Met\n");
            // change the event marker
            eB.runLM = 1;
            unsigned char newEventByte = (eB.eventType << 0) | (eB.flagFR) << 2 |
                                     (eB.runLM) << 3 | (eB.reserved) << 4;


            // update noteLen and note
            eLL.numNotes = check->numNotes + 1;
            char num[20];
            sprintf(num, "%d", eLL.numNotes);
            
            char newLen = strlen(num) + eLL.NoteLen;

            char newNote[newLen];
            strcpy(newNote, num);
            printf("newNote cpy: %s\n", newNote);
            strcat(newNote, eLL.record.note);
            printf("newNote cat: %s\n", newNote);

            printf("Adjustments complete\n");

            // create new element to be copied over
            Record newRecord = {eLL.record.timestamp, newEventByte, eLL.record.quantity, 
                                eLL.record.sku, newNote};
            ElementLL aLL = {newRecord, eLL.SKULen, newLen, eLL.date, eLL.numNotes, NULL};

            // repeat logic for adding to LL
            ElementLL * newELL = malloc(sizeof(ElementLL));
            if(newELL == NULL)
            {
                fprintf(stderr,"Failed to allocate memory for ElementLL");
                exit(1);
            }

            * newELL = aLL;

            newELL->record.sku = malloc(sizeof(char) * (newELL->SKULen + 1));
            strcpy(newELL->record.sku, aLL.record.sku);

            newELL->record.note = malloc(sizeof(char) * (newELL->NoteLen + 1));
            strcpy(newELL->record.note, aLL.record.note);

            printf("newLL made\n");

            // place new pointer element in checks position
             if (prev == NULL)
                {
                    hLL->nextElement = newELL;
                    printf("header next set to newELL\n");
                }
                else
                {
                    prev->nextElement = newELL;
                    printf("prev next set newELL\n");
                }
            newELL->nextElement = check->nextElement;

            printf("newLL assigned\n");

            // free the previous element
            free(check->record.sku);
            free(check->record.note);
            free(check);

            // deincrement the record count
            hLL->header.recordCount -= 1;

            return 0;
        }
        else
        {
            prev = check;
            check = check->nextElement;
        }
    }

    return 1;
}