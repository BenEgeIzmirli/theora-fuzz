#include "make_ogv.h"
#include <unistd.h>
#include <string.h>
#include "tools.h"
#include "verbose.h"

int get_flen(FILE* f) {

    int flen;
    if (f != NULL) {
        /* Go to the end of the file. */
        if (fseek(f, 0L, SEEK_END) == 0) {
            /* Get the size of the file. */
            flen = ftell(f);
            if (flen == -1) {
                fprintf(stderr,"I don't like that file.\n");
                exit(-1);
            }
            /* Go back to the start of the file. */
            if (fseek(f, 0L, SEEK_SET) != 0) {
                fprintf(stderr,"Couldn't seek back to beginning.\n");
                exit(-1);
            }
        }
    }
    return flen;

}

int ftos(FILE* f, uint8_t** c) {
    int flen = get_flen(f);
    *c = (uint8_t*)malloc(flen*sizeof(uint8_t));
    uint8_t x;
    for ( int i=0 ; i<flen ; i++ ) {
        (*c)[i] = fgetc(f);
    }
    if (fseek(f, 0L, SEEK_SET) != 0) {
        fprintf(stderr,"Couldn't seek back to beginning.\n");
        exit(-1);
    }
    return flen;

}

void my_ogg_page_checksum_set(uint8_t* s, int len){
    if ( len < 26 ) {
        printf("OggS page is too short.\n");
        exit(-1);
    }
    s[22] = '\0';
    s[23] = '\0';
    s[24] = '\0';
    s[25] = '\0';
    uint32_t crc_reg=0;
    int j = 0;
    for(j=0;j<len;j++) {
        crc_reg=(crc_reg<<8)^crc_lookup[((crc_reg >> 24)&0xff)^s[j]];
    }
    s[22]=(unsigned char)(crc_reg&0xff);
    s[23]=(unsigned char)((crc_reg>>8)&0xff);
    s[24]=(unsigned char)((crc_reg>>16)&0xff);
    s[25]=(unsigned char)((crc_reg>>24)&0xff);
}

//int gimme_page(int datalen, uint8_t* data, uint8_t** output, uint8_t BOS_EOS_or_continuation, uint64_t granulepos) {
int gimme_page(uint8_t* data,
               int* datalens,
               int* datalocs,
               uint8_t** output,
               uint8_t BOS_EOS_or_continuation,
               uint64_t granulepos,
               uint32_t seq_no,
               uint8_t* serial) {
    int i,j;

char* page_type;
switch ( BOS_EOS_or_continuation ) {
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

    uint8_t num_segments = 0;
    uint8_t final_segment_size = 0;
    int total_data_size = 0;

    int datalen;
    i=0;
    while ( (datalen = datalens[i]) != -1 ) {
        total_data_size += datalen;
        num_segments++;
        final_segment_size = 0;
        for ( j=0 ; j < datalen ; j++ ) {
            final_segment_size++;
            if ( ! final_segment_size ) {
                num_segments++;
                final_segment_size = 1;
            }
        }
        i++;
    }
    if ( i == 0 ) {
        num_segments = 1;
    }

    int size = (total_data_size+27+num_segments)*sizeof(uint8_t);
    uint8_t* s = (uint8_t*)malloc(size);

    // magic bytes
    s[0] = 'O';
    s[1] = 'g';
    s[2] = 'g';
    s[3] = 'S';

    // version
    s[4] = '\0';

    // declare End of Stream
    s[5] = BOS_EOS_or_continuation;

    // granule position (8 bytes)
    for ( i=0 ; i<8 ; i++ ) {
        s[i+6] = ((uint8_t*)(&granulepos))[i];
    }

    // bitstream serial number (4 bytes)
    for ( i=0 ; i<4 ; i++ ) {
        s[i+14] = serial[i];
    }

    // sequence number (4 bytes)
    for ( i=0 ; i<4 ; i++ ) {
        s[i+18] = ((uint8_t*)(&seq_no))[i];
    }

    // space for checksum (4 bytes)
    for ( i=0 ; i<4 ; i++ ) {
        s[i+22] = '\0';
    }

    // num segments
    s[26] = num_segments;

    int retlen = 27;

    uint8_t this_byte = 0;
    i=0;
    while ( (datalen = datalens[i]) != -1 ) {
        this_byte = 0;
        for ( j=0 ; j < datalen ; j++ ) {
            this_byte++;
            if ( ! this_byte ) {
                s[retlen++] = 0xff;
                this_byte = 1;
            }
        }
        s[retlen++] = this_byte;
        i++;
    }
    if ( i == 0 ) {
        s[retlen++] = 0;
        s[retlen++] = 0;
    }

    i=0;
    int dataloc;
    while ( (dataloc = datalocs[i]) != -1 ) {
        uint8_t* d = &data[dataloc];
        for ( j=0 ; j<datalens[i] ; j++ ) {
if ( retlen >= size ) {
printf("AAAAAAAAAA %d\n",retlen-size);
exit(-1);
}
            s[retlen++] = d[j];
        }
        i++;
    }
    my_ogg_page_checksum_set(s,size);
if ( VERBOSE ) {
printf("New OggS page:\n");
printf("   - %s\n",page_type);
printf("   - %d frames\n",i);
printf("   - granule = %8x%8x\n",(uint32_t)(granulepos>>32),granulepos&0xffffffff);
printf("   - sequence number = %u\n",seq_no);
printf("   - serial number = %x\n",*((uint32_t*)(serial)));
printf("%x\n",*((uint32_t*)s));
printf("size: %d\n",size);
printf("   - checksum = %x\n",*((uint32_t*)(&s[22])));
}
    *output = s;
    return size;
}

int* get_str_indices(uint8_t* haystack, int flen, uint8_t* needle) {
    int num_needles = 0;
    for ( int i=0 ; i<flen ; i++ ) {
        if ( memcmp(&haystack[i],needle,strlen(needle)) == 0 ) {
            num_needles++;
        }
    }

    int needle_len = strlen(needle);
    int* needle_locs = (int*)malloc((num_needles+1)*sizeof(int));
    int ct = 0;
    for ( int i=0 ; i<flen ; i++ ) {
        if ( memcmp(&haystack[i],needle,needle_len) == 0 ) {
            needle_locs[ct++] = i;
        }
    }
    needle_locs[ct] = -1;
    return needle_locs;
}

int* get_frame_lens(int* frame_locs, int flen) {
    int num_frames = 0;
    while ( frame_locs[num_frames] != -1 ) {
        num_frames++;
    }

    int* frame_lens = (int*)malloc((num_frames+1)*sizeof(int));
    if ( num_frames ) {
        for ( int i=0 ; i<num_frames-1 ; i++ ) {
            frame_lens[i] = frame_locs[i+1]-frame_locs[i];
//printf("%u: %u - %u = %u\n",i,frame_locs[i+1],frame_locs[i],frame_lens[i]);
        }
        frame_lens[num_frames-1] = flen-frame_locs[num_frames-1];
    }
//printf("%d\n",frame_lens[num_frames-1]);
    frame_lens[num_frames] = -1;
    return frame_lens;
}


















