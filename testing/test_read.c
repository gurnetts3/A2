#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "readInv.h"


void test_parse_read(void){
    int result;
    read_opt opts;

    //check valid options

    //check bare minimum(-i), all other options assigned defaults
    char *argv[] = {"main", "-i", "a.bin", NULL}; 
    result = parse_read_opts(3, argv, &opts);
    if (result == 0 && strcmp(opts.inputFile, "a.bin") == 0 && opts.outputFile == NULL && opts.event == -1 && opts.topN == 0){
        printf("1. Test passed: parse() -i\n");
    } 
    else{
        printf("1. Test failed: parse() -i option\n");
    }

    //check all options
    char *argv2[] = {"main", "-i", "a.bin", "-o", "out.txt", "-e", "OUT", "-t", "5", NULL}; 
    result = parse_read_opts(9, argv2, &opts);
    if (result == 0 && strcmp(opts.inputFile, "a.bin") == 0 && strcmp(opts.outputFile, "out.txt") == 0 && opts.event == 1 && opts.topN == 5){
        printf("2. Test passed: parse() all options\n");
    }
    else{
        printf("2. Test failed: parse() all options\n");
    }

    //IN ADJ ALERT
    char *argv3[] = {"main", "-i", "a.bin", "-e", "IN", NULL};
    result = parse_read_opts(5, argv3, &opts);
    if (result == 0 && opts.event == 0){
        printf("3. Test passed: parse() IN\n");
    }
    else{
        printf("3. Test failed: parse() IN\n");
    }

    char *argv4[] = {"main", "-i", "a.bin", "-e", "ADJ", NULL};
    result = parse_read_opts(5, argv4, &opts);
    if (result == 0 && opts.event == 2){
        printf("4. Test passed: parse() ADJ\n");
    }
    else{
        printf("4. Test failed: parse() ADJ\n");
    }

    char *argv5[] = {"main", "-i", "a.bin", "-e", "ALERT", NULL};
    result = parse_read_opts(5, argv5, &opts);
    if (result == 0 && opts.event == 3){
        printf("5. Test passed: parse() ALERT\n");
    }
    else{
        printf("5. Test failed: parse() ALERT  \n");
    }

    //check invalid options
    //- t flag N<0 or N>65535 or not a num
    char *argv6[] = {"main", "-i", "a.bin", "-t", "0", NULL};
    result = parse_read_opts(5, argv6, &opts);
    if (result == 1){
        printf("6. Test passed: parse() -t 0 rejected\n");
    }
    else{
        printf("6. Test failed: parse() -t 0 rejected\n");
    }
    
    char *argv7[] = {"main", "-i", "a.bin", "-t", "65536", NULL};
    result = parse_read_opts(5, argv7, &opts);
    if (result == 1){
        printf("7. Test passed: parse() -t 65536 rejected\n");
    }
    else{
        printf("7. Test failed: parse() -t 65536 rejected\n");
    }

    char *argv8[] = {"main", "-i", "a.bin", "-t", "abc", NULL};
    result = parse_read_opts(5, argv8, &opts);
    if (result == 1){
        printf("8. Test passed: parse() -t abc rejected\n");
    }
    else{
        printf("8. Test failed: parse() -t abc rejected\n");
    }

    //test to see if 5a is accepted(should be read as 5)
    char *argv9[] = {"main", "-i", "a.bin", "-t", "5a", NULL};
    result = parse_read_opts(5, argv9, &opts);
    if (result == 0){//should be accepted
        printf("9. Test passed: parse() -t 5a accepted\n");
    }
    else{
        printf("9. Test failed: parse() -t 5a accepted\n");
    }

}

void test_header(void){
    int result;
    FILE *fp;
    bin_header header;

    //accept working header
    unsigned char working_header[8] = {'I', 'N', 'V', 'P', 1, 0, 1, 0}; //INVP(not null terminated), v1, cnt 1(00 01 big endian), flag 0
    fp = fopen("test.bin", "wb");
    fwrite(working_header, 1, 8, fp);//write header to test binary file
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header); //test read_header on test binary file
    fclose(fp);
    if (result == 0 && header.ver == 1 && header.rec_cnt == 1 && header.ver_flag == 0){ //no errors in read_header(=0), header struct values are: ver=1, rec_cnt=1, ver_flag=0
        printf("10. Test passed: header() valid header\n");
    }
    else{
        printf("10. Test failed: header() valid header\n");
    }

    //working header, test for big endian(01 00 should be read as 256)
    unsigned char rec_256[8] = {'I', 'N', 'V', 'P', 1, 1, 0, 0}; //INVP, v1, cnt 256(01 00 big endian), flag 0
    fp = fopen("test.bin", "wb");
    fwrite(rec_256, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 0 && header.ver == 1 && header.rec_cnt == 256 && header.ver_flag == 0){
        printf("11. Test passed: header() 256 big endian header\n");
    }
    else{
        printf("11. Test failed: header() 256 big endian header\n");
    }

    //working header, test for big endian(00 01 should be read as 1)
    unsigned char rec_1[8] = {'I', 'N', 'V', 'P', 1, 0, 1, 0}; //INVP, v1, cnt 1(00 01 big endian), flag 0
    fp = fopen("test.bin", "wb");
    fwrite(rec_1, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 0 && header.ver == 1 && header.rec_cnt == 1 && header.ver_flag == 0){
        printf("12. Test passed: header() 1 big endian header\n");
    }
    else{
        printf("12. Test failed: header() 1 big endian header\n");
    }

    //file type not INVP
    unsigned char ABCD[8] = {'A', 'B', 'C', 'D', 1, 0, 1, 0};
    fp = fopen("test.bin", "wb");
    fwrite(ABCD, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 1){
        printf("13. Test passed: header() not INVP\n");
    }
    else{
        printf("13. Test failed: header() not INVP\n");
    }

    //lworcase invp should be rejected
    unsigned char invp[8] = {'i', 'n', 'v', 'p', 1, 0, 1, 0};
    fp = fopen("test.bin", "wb");
    fwrite(invp, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 1){
        printf("14. Test passed: header() not INVP\n");
    }
    else{
        printf("14. Test failed: header() not INVP\n");
    }

    //version not 1
    unsigned char v2[8] = {'I', 'N', 'V', 'P', 2, 0, 1, 0};
    fp = fopen("test.bin", "wb");
    fwrite(v2, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 1){
        printf("15. Test passed: header() version isnt 1\n");
    }
    else{
        printf("15. Test failed: header() version isnt 1\n");
    }

    //version flag not 0
    unsigned char ver_flag1[8] = {'I', 'N', 'V', 'P', 1, 0, 1, 1};
    fp = fopen("test.bin", "wb");
    fwrite(ver_flag1, 1, 8, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 1){
        printf("16. Test passed: header() version flag isnt 0\n");
    }
    else{
        printf("16. Test failed: header() version flag isnt 0\n");
    }

    //file not big enough for header(less than 8 bytes)
    unsigned char small_file[4] = {'I', 'N', 'V', 'P'};
    fp = fopen("test.bin", "wb");
    fwrite(small_file, 1, 4, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_header(fp, &header);
    fclose(fp);
    if (result == 1){
        printf("17. Test passed: header() 4 byte file\n");
    }
    else{
        printf("17. Test failed: header() 4 byte file\n");
    }
}

//test moved from readInv.c, just prints all the Record structs in the records array
void test_recs(Record *records, unsigned int count){
    unsigned int i;
    Record r;

    printf("Elements:\n");

    for (i = 0; i < count; i++)
    {
        r = records[i];

        //check run lenght marker is set
        if (((r.event >> 3) & 1) == 1)
        {
            //collapsed: first note byte is run length
            printf("element: %2u event: %u quantity: %2d S#: %d SKU: %s N#: %2d run: %d note: %s\n",
                   i + 1, r.event, (signed char)r.quantity, (int)strlen(r.sku), r.sku,
                   (int)strlen(r.note + 1), r.note[0], r.note + 1);
        }
        else
        {
            printf("element: %2u event: %u quantity: %2d S#: %d SKU: %s N#: %2d note: %s\n",
                   i + 1, r.event, (signed char)r.quantity, (int)strlen(r.sku), r.sku,
                   (int)strlen(r.note), r.note);
        }
    }
}

void test_read_rec(void){
    int result;
    FILE *fp;
    Record rec;
    
    //check valid records
    //example from spec: 11/11/26 22:14:07|OUT|SKU2003|5|sale
    unsigned char spec[19] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x05, 7, 'S', 'K', 'U', '2', '0', '0', '3', 4, 's', 'a', 'l', 'e'};
    fp = fopen("test.bin", "wb");
    fwrite(spec, 1, 19, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 0 && rec.event == 1 && rec.quantity == 5 && strcmp(rec.sku, "SKU2003") == 0 && strcmp(rec.note, "sale") == 0){
        printf("18. Test passed: read_rec() on spec example\n");
    }
    else{
        printf("18. Test failed: read_rec() on spec example\n");
    }
    //print the fields
    if (result == 0){//no errors
        test_recs(&rec, 1);//pass the record and count(which is 1 record) to print its fields
        free_rec_sku_note(&rec);//remember to free memory for sku and note
    }

    //ADJ + flag (0000 0110 = 6) (reminder event byte: bits 0-1 are event type, bit 2 is flag, bit 3 is run length, bits 4-7 are reserved)
    unsigned char adj[13] = {0x6A, 0xF4, 0xE8, 0xAF, 0x06, 0xFE, 4, 'S', 'K', 'U', '1', 1, 'n'};//event byte, quantity is signed char(should be -2)
    fp = fopen("test.bin", "wb");
    fwrite(adj, 1, 13, fp);
    fclose(fp); 

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 0 && rec.event == 6 && (signed char)rec.quantity == -2 && strcmp(rec.sku, "SKU1") == 0 && strcmp(rec.note, "n") == 0){
        printf("19. Test passed: read_rec() ADJ + flagged, event byte -2\n");
    }
    else{
        printf("19. Test failed: read_rec() ADJ + flagged, event byte -2\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //collapsed record(event: 0000 1001 = 9), note 5 bytes(3+sale)
    unsigned char collapsed[20] = {0x6A, 0xF4, 0xE8, 0xAF, 0x09, 0x05, 7, 'S', 'K', 'U', '2', '0', '0', '3', 5, 3, 's', 'a', 'l', 'e'};
    fp = fopen("test.bin", "wb");
    fwrite(collapsed, 1, 20, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 0 && rec.event == 9 && rec.note[0] == 3 && strcmp(rec.note + 1, "sale") == 0){
        printf("20. Test passed: read_rec() collapsed record, run length 3\n");
    }
    else{
        printf("20. Test failed: read_rec() collapsed record, run length 3\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //check invalid records
    //note: dont have to free anything on successfully rejected records since read_rec already does this.
    //      should free memory after in case record is not rejected
    //reserved bits not 0                               1001 0000->bits 4&7 not 0
    unsigned char reserved[13] = {0x6A, 0xF4, 0xE8, 0xAF, 0x90, 0x01, 4, 'S', 'K', 'U', '1', 1, 'n'};
    fp = fopen("test.bin", "wb");
    fwrite(reserved, 1, 13, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("21. Test passed: read_rec() reserved bits not 0\n");
    }
    else{
        printf("21. Test failed: read_rec() reserved bits not 0\n");
    }
    if (result == 0){//free in case test passes
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //sku length 1-64
    //sku length is 0, no sku, expected to fail since we are assuming sku is always at least 1
    unsigned char sku0[9] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x01, 0, 1, 'n'}; 
    fp = fopen("test.bin", "wb");
    fwrite(sku0, 1, 9, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("22. Test passed: read_rec() sku length is 0, no sku\n");
    }
    else{
        printf("22. Test failed: read_rec() sku length is 0, no sku\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //sku length is 65
    unsigned char sku65fixed[7] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x01, 65};//timestamp->invalid sku length
    unsigned char sku65end[2] = {1, 'n'};//notelen, note
    fp = fopen("test.bin", "wb");
    fwrite(sku65fixed, 1, 7, fp);
    fwrite("12345678911234567892123456789312345678941234567895123456789612345", 1, 65, fp);//65 byte sku
    fwrite(sku65end, 1, 2, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("23. Test passed: read_rec() sku length is 65\n");
    }
    else{
        printf("23. Test failed: read_rec() sku length is 65\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //note length is 0 (uncollapsed)
    unsigned char note0[12] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x01, 4, 'S', 'K', 'U', '1', 0};
    fp = fopen("test.bin", "wb");
    fwrite(note0, 1, 12, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("24. Test passed: read_rec() uncollapsed note length is 0\n");
    }
    else{
        printf("24. Test failed: read_rec() uncollapsed note length is 0\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }

    //note length is 255(uncollapsed) max is 254.
    unsigned char note255[12] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x01, 4, 'S', 'K', 'U', '1', 255};

    fp = fopen("test.bin", "wb");
    fwrite(note255, 1, 12, fp);
    fwrite("12345678911234567892123456789312345678941234567895"//50
            "12345678911234567892123456789312345678941234567895"//100
            "12345678911234567892123456789312345678941234567895"//150
            "12345678911234567892123456789312345678941234567895"//200
            "12345678911234567892123456789312345678941234567895"//250
            "12345"//255
        , 1, 255, fp);//255 byte note
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("25. Test passed: read_rec() uncollapsed note length is 255\n");
    }
    else{
        printf("25. Test failed: read_rec() uncollapsed note length is 255\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }
    
    //note length is 1(collapsed)=>too small
    unsigned char col_note1[13] = {0x6A, 0xF4, 0xE8, 0xAF, 0x09, 0x01, 4, 'S', 'K', 'U', '1', 1, 3};//0x09(0000 1001: OUT&run length marker), run count is 3(no note)
    fp = fopen("test.bin", "wb");
    fwrite(col_note1, 1, 13, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    result = read_rec(fp, &rec);
    fclose(fp);

    if (result == 1){
        printf("26. Test passed: read_rec() collapsed note length is 1\n");
    }
    else{
        printf("26. Test failed: read_rec() collapsed note length is 1\n");
    }
    if (result == 0){
        test_recs(&rec, 1);
        free_rec_sku_note(&rec);
    }
}

void test_load_recs(void){
    int i;
    int ok;
    FILE *fp;
    Record *records;

    //test two different records load into array in order
    unsigned char rec1[13] = {0x6A, 0xF4, 0xE8, 0xAF, 0x00, 0x0A, 4, 'S', 'K', 'U', '1', 1, 'a'};//IN, qty 10
    unsigned char rec2[13] = {0x6A, 0xF4, 0xE8, 0xAF, 0x01, 0x03, 4, 'S', 'K', 'U', '2', 1, 'b'};//OUT, qty 3
    fp = fopen("test.bin", "wb");
    fwrite(rec1, 1, 13, fp);
    fwrite(rec2, 1, 13, fp);
    fclose(fp);

    fp = fopen("test.bin", "rb");
    records = load_recs(fp, 2);//file fp, 2 records
    fclose(fp);

    if (records != NULL && records[0].event == 0 && records[0].quantity == 10 && strcmp(records[0].sku, "SKU1") == 0 
                        && records[1].event == 1 && records[1].quantity == 3 && strcmp(records[1].sku, "SKU2") == 0){
        printf("27. Test passed: load_recs() loaded two different records in order\n");
    }
    else{
        printf("27. Test failed: load_recs() did not load two different records in order\n");
    }
    if (records != NULL){
        test_recs(records, 2);
        free_recs(records, 2);//free sku and note AND the record array
    }

    //test array resizes(doubles)
    //11 records(resize twice)->rec1, rec2, rec1, rec2...ends with rec1
    fp = fopen("test.bin", "wb");
    fwrite(rec1, 1, 13, fp);//1
    fwrite(rec2, 1, 13, fp);//2
    fwrite(rec1, 1, 13, fp);//3
    fwrite(rec2, 1, 13, fp);//4
    fwrite(rec1, 1, 13, fp);//5 <-array is full
    fwrite(rec2, 1, 13, fp);//6 <-resize to 10
    fwrite(rec1, 1, 13, fp);//7
    fwrite(rec2, 1, 13, fp);//8
    fwrite(rec1, 1, 13, fp);//9
    fwrite(rec2, 1, 13, fp);//10 <-array is full
    fwrite(rec1, 1, 13, fp);//11 <-resize again to 20
    fclose(fp);

    fp = fopen("test.bin", "rb");
    records = load_recs(fp, 11);
    fclose(fp);

    //loop to check odd numbered records are rec1, and even records rec2
    ok = 1;
    if (records == NULL){
        ok = 0;
    }
    else{
        for (i = 0; i < 11; i++){
            if (i % 2 == 0){//even records
                if (records[i].event != 0 || records[i].quantity != 10 || strcmp(records[i].sku, "SKU1") != 0){//IN, qty 10
                    ok = 0;
                }
            }
            else{
                if (records[i].event != 1 || records[i].quantity != 3 || strcmp(records[i].sku, "SKU2") != 0){//OUT, qty 3
                    ok = 0;
                }
            }
        }
    }
    if (ok == 1){
        printf("28. Test passed: load_recs() resized and loaded 11 records correctly\n");
    }
    else{
        printf("28. Test failed: load_recs() did not resize andload 11 records correctly\n");
    }
    if (records != NULL){
        test_recs(records, 11);
        free_recs(records, 11);
    }
}

int main(void){
    
    test_parse_read();
    test_header();
    test_read_rec();
    test_load_recs();
    return 0;
}
