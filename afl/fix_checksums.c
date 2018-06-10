#include "make_ogv.h"
#include <unistd.h>
#include "tools.h"

FILE* ogv_file_read(char* fname) {
    uint8_t *source = NULL;
    FILE *fp = fopen(fname, "r");
    int flen;
    if (fp != NULL) {
        /* Go to the end of the file. */
        if (fseek(fp, 0L, SEEK_END) == 0) {
            /* Get the size of the file. */
            flen = ftell(fp);
            if (flen == -1) {
                printf("I don't like that file.\n");
                exit(-1);
            }
    
            /* Allocate our buffer to that size. */
            source = malloc(sizeof(uint8_t) * (flen + 1));
    
            /* Go back to the start of the file. */
            if (fseek(fp, 0L, SEEK_SET) != 0) { /* Error */ }
    
            /* Read the entire file into memory. */
            size_t newLen = fread(source, sizeof(uint8_t), flen, fp);
            if ( ferror( fp ) != 0 ) {
                fputs("Error reading file", stderr);
                exit(-1);
            } else {
                source[newLen++] = '\0'; /* Just to be safe. */
            }
        }
        fclose(fp);
    }

    source[0] = 'O';
    source[1] = 'g';
    source[2] = 'g';
    source[3] = 'S';

    int num_OggS = 0;
    int OggS_locs[16];
    int OggS_lens[16];
    for ( int i=0 ; i<flen ; i++ ) {
        if ( memcmp(&source[i],"OggS",4) == 0 ) {
            if ( num_OggS == 16 ) {
                printf("Too many OggS segments.\n");
                exit(-1);
            }
            OggS_locs[num_OggS] = i;
            if ( num_OggS > 0 ) {
                OggS_lens[num_OggS-1] = OggS_locs[num_OggS]-OggS_locs[num_OggS-1];
            }
            num_OggS++;
        }
    }
    OggS_lens[num_OggS-1] = flen-OggS_locs[num_OggS-1];
/*
    if ( num_OggS != 7 ) {
        printf("Don't FUCK with the OggS\n");
        exit(-69);
    }
*/
    int skip_flag = 0;
    for ( int i=0 ; i<num_OggS ; i++ ) {
        if ( skip_flag ) {
            skip_flag = 0;
            continue;
        }
        int len = OggS_lens[i];
        if ( i < num_OggS-1 ) {
            if ( len < 26 ) {
                if ( len > 18 ) {
                    skip_flag = 1;
                }
                len = 26;
            }
        }
        my_ogg_page_checksum_set(&source[OggS_locs[i]],len);
    }
    return fmemopen(source,flen,"r");
}

int main(int argc, char** argv) {
    if ( argc != 2 ) {
        fprintf(stderr,"I need the filename as an argument.\n");
        exit(-1);
    }
    FILE* fixed = ogv_file_read(argv[1]);
    FILE* orig = fopen(argv[1],"wb+");
    
    int flen;
    char c;
    if (fixed != NULL && orig != NULL) {
        /* Go to the end of the file. */
        if (fseek(fixed, 0L, SEEK_END) == 0) {
            /* Get the size of the file. */
            flen = ftell(fixed);
            if (flen == -1) {
                fprintf(stderr,"I don't like that file.\n");
                exit(-1);
            }
            /* Go back to the start of the file. */
            if (fseek(fixed, 0L, SEEK_SET) != 0) {
                fprintf(stderr,"Couldn't seek back to beginning.\n");
                exit(-1);
            }
        }
        for ( int i=0 ; i<flen ; i++ ) {
            c = fgetc(fixed);
            fputc(c, orig);
        }
        fclose(orig);
    }
    return 0;
}























