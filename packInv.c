/* packInv.c
 *
 * Author: <TODO: your name here>
 * Lab instructor: <TODO: Your lab instructor's name here>
 * Lecture instructor: <TODO: Your lecture instructor's name here>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <getopt.h>

#include "sharedInv.h"
#include "packInv.h"




void packInventory(int argc, char *argv[])
{
    // Open File
    FILE *src;
    src = fopen(argv[1], "r");
    if (src == NULL)
    {
        fprintf(stderr,"Unable to open %s.", argv[1]);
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

        struct tm dt = {0};
        sscanf(token,"%d/%d/%d %d:%d:%d\n", &dt.tm_mday, &dt.tm_mon, &dt.tm_year, &dt.tm_hour, &dt.tm_min, &dt.tm_sec);

        dt.tm_mon -=1;
        dt.tm_year-=1900;
        dt.tm_isdst = -1;

        time_t unixTime = mktime(&dt);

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
        eB.runLM = 0; // MUST CHANGE WHEN IMPLIMENTING -c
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
        printf("%d/%d/%d %d:%d:%d|%s|%s|%hhd|%s\n", 
            dt.tm_mday, dt.tm_mon+1, dt.tm_year+1900, dt.tm_hour, dt.tm_min, dt.tm_sec, 
            event, item, quantity, note);
        // printf("%jd\n", (intmax_t)unixTime); - UNIX TIME PRINT FOR TESTING

        // Add to LL chain
        Record record = {unixTime, eventByte, quantity, item, note};
        ElementLL eLL = {record, iLen, nLen, NULL};

        assignToLL(eLL, &hLL);

    }

    // headerLL test
    printf("Header Element:\n");
    printf("FileType: %s Version: %hhu Record Count: %hu Version Flag: %hhu\n", 
            hLL.header.fileType, hLL.header.version, hLL.header.recordCount, hLL.header.versionFlag);

    testPrintLL(hLL);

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
        printf("element: %2d timestamp: %u even: %u quantity: %2d S#: %d SKU: %s N#: %2d note: %s\n",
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