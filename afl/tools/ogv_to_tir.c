#include "make_ogv.h"
#include <unistd.h>
#include "tools.h"
#include "verbose.h"

int main(int argc, char** argv) {
    if ( argc != 2 ) {
        fprintf(stderr,"I need the filename as an argument.\n");
        exit(-1);
    }
if ( VERBOSE ) {
printf("\n");
printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
printf("| BEGINNING PARSING OF ORIGINAL OGV FILE |\n");
printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
printf("\n");
}
    FILE* new = fopen("/tmp/out.tir","wb+");
    uint8_t* source;
    FILE* orig = fopen(argv[1],"rb");
    int flen = ftos(orig,&source);
    fclose(orig);

    int* OggS_locs = get_str_indices(source, flen, "OggS");
    int num_OggS;
    while ( OggS_locs[++num_OggS] != -1 );
    int* OggS_lens = get_frame_lens(OggS_locs,flen);


    int granulepos_skip_frames = 0;
    uint64_t granulepos_startval = 0;
    int breakflag = 0;
    for ( int i=0 ; i<num_OggS ; i++ ) {
        uint8_t* page_base = &source[OggS_locs[i]];
        uint8_t num_pagelen_bytes = page_base[26];
        granulepos_startval = *((uint64_t*)&page_base[6]) + (*((uint64_t*)&page_base[10])<<32);
        if ( granulepos_startval != 0 ) { breakflag=1; }
        for ( int j=0 ; j<num_pagelen_bytes ; j++ ) {
            if ( page_base[27+j] < 0xff ) {
                if ( granulepos_startval == 0 ) {
                    granulepos_skip_frames++;
                } else {
                    granulepos_startval--;
                }
            }
        }
        if ( breakflag ) { break; }
    }

    fputs("_GSKIP_",new);
    for ( int i=0 ; i<4 ; i++ ) {
        fputc(((uint8_t*)(&granulepos_skip_frames))[i],new);
    }

    fputs("_GSTART_",new);
    for ( int i=0 ; i<8 ; i++ ) {
        fputc(((uint8_t*)(&granulepos_startval))[i],new);
    }
char* page_type;
    for ( int i=0 ; i<num_OggS ; i++ ) {
        uint8_t* page_base = &source[OggS_locs[i]];
        uint8_t num_pagelen_bytes = page_base[26];
if ( ! num_pagelen_bytes ) {
printf("No data in this page...??????\n");
exit(-1);
}
        uint8_t* data_base = &page_base[27+num_pagelen_bytes];
        uint8_t* serial = &page_base[14];
        fputs("_OGGS_",new);
        fputc(page_base[5],new);
switch ( page_base[5] ) {
case 0:
    page_type = "continuation";
    break;
case 2:
    page_type = "BOS";
    break;
case 4:
    page_type = "EOS";
    break;
default:
    page_type = "unknown";
}
        fputs("_SERIAL_",new);
        for ( int j=0 ; j<4 ; j++ ) {
            fputc(serial[j],new);
        }
        int frame_len = 0;
        int num_frames = 0;
        int print_last = 0;
        for ( int j=0 ; j<num_pagelen_bytes ; j++ ) {
            frame_len += page_base[27+j];
//printf("%2x ",page_base[27+j]);
            if ( page_base[27+j] < 0xff ) {
                fputs("_FRAME_",new);
                num_frames++;
                for ( frame_len ; frame_len>0 ; frame_len-- ) {
                    fputc(*(data_base++),new);
                }
                print_last = 0;
            } else {
                print_last = 1;
            }
        }
        if ( print_last ) {
            fputs("_FRAME_",new);
            num_frames++;
            for ( frame_len ; frame_len > 0 ; frame_len -- ) {
                fputc(*(data_base++),new);
            }
        }
//printf("\n");
if ( VERBOSE ) {
printf("Found OggS page:\n");
printf("   - %s\n",page_type);
printf("   - %d frames\n",num_frames);
uint64_t granulepos = *((uint64_t*)(&page_base[6]));
printf("   - granule = %8x%8x\n",(uint32_t)(granulepos>>32),granulepos&0xffffffff);
printf("   - sequence number = %u\n",*((uint32_t*)(&page_base[18])));
printf("   - serial number = %x\n",*((uint32_t*)serial));
printf("   - checksum = %x\n",*((uint32_t*)(&page_base[22])));
}
    }
    fclose(new);
    fclose(orig);
}























