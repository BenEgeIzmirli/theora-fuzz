#include "make_ogv.h"
#include <unistd.h>
#include <string.h>
#include "tools.h"
#include <inttypes.h>

int main(int argc, char** argv) {
    if ( argc != 2 ) {
        fprintf(stderr,"I need the filename as an argument.\n");
        exit(-1);
    }
printf("\n");
printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
printf("| BEGINNING CONSTRUCTION OF NEW OGV FILE |\n");
printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
printf("\n");
    FILE* new = fopen("/tmp/out.ogv","wb+");

    uint8_t* source;
    FILE* orig = fopen(argv[1],"rb");
    int flen = ftos(orig,&source);
    fclose(orig);

    int parse_index = 0;

    if ( memcmp(&source[parse_index],"_GSKIP_",7) ) {
        fprintf(stderr,"Error parsing _GSKIP_ header.\n");
        exit(-1);
    }
    parse_index += 7;
    int gskip = *((uint32_t*)(&source[parse_index]));
    parse_index += 4; // read 4 bytes of granule skip integer
    
    if ( memcmp(&source[parse_index],"_GSTART_",8) ) {
        fprintf(stderr,"Error parsing _GSTART_ header.\n");
        exit(-1);
    }
    parse_index += 8;
    uint64_t gstart = *((uint64_t*)(&source[parse_index]));

    uint32_t* seq_nos = (uint32_t*)0;
    uint32_t* tmp_seq_nos;

    int* oggs_locs = get_str_indices(source, flen, "_OGGS_");
    int num_oggs = 0;
    while ( oggs_locs[++num_oggs] != -1 );
    int* oggs_lens = get_frame_lens(oggs_locs,flen);
    int oggs_ct = 0;
    int granule = 0;
    int oggs;
    uint32_t seq_no = 0;
    int first = 1;
    while ( (oggs = oggs_locs[oggs_ct]) != -1 ) {
        int oggs_len = oggs_lens[oggs_ct]-7;
        oggs += 7;
        uint8_t frame_id = source[oggs-1];
        uint8_t* serial = &source[oggs+8];
        int seq_index = 0;
        int breakflag = 0;

        if ( ! seq_nos ) {
            seq_nos = (uint32_t*)malloc(4*sizeof(uint32_t));
            seq_nos[2] = 0;
            seq_nos[3] = 0;
            seq_nos[0] = *((uint32_t*)serial);
            seq_nos[1] = 0;
        } else {
            for ( seq_index = 0 ; seq_nos[seq_index*2] ; seq_index++ ) {
                if ( seq_nos[seq_index*2] == *((uint32_t*)serial) ) {
                    seq_nos[seq_index*2+1]++;
                    breakflag = 1;
                }
                if ( breakflag ) {
                    break;
                }
            }
            if ( ! breakflag ) {
                tmp_seq_nos = (uint32_t*)malloc((seq_index+2)*2*sizeof(uint32_t));
                for ( int i=0 ; i<seq_index*2 ; i++ ) {
                    tmp_seq_nos[i] = seq_nos[i];
                }
                tmp_seq_nos[seq_index*2] = *((uint32_t*)serial);
                tmp_seq_nos[seq_index*2+1] = 0;
                tmp_seq_nos[seq_index*2+2] = 0;
                tmp_seq_nos[seq_index*2+3] = 0;
                free(seq_nos);
                seq_nos = tmp_seq_nos;
            }
        }
        seq_no = seq_nos[seq_index*2+1];
int i;
for ( i=0 ; seq_nos[i*2] ; i++ ) {
printf("%x : %x\n",seq_nos[i*2],seq_nos[i*2+1]);
}
printf("%x : %x\n",seq_nos[i*2],seq_nos[i*2+1]);

        int* frame_locs = get_str_indices(&source[oggs], oggs_len, "_FRAME_");
        int* frame_lens = get_frame_lens(frame_locs,oggs_len);
        int num_frames = 0;
        while ( frame_locs[num_frames] != -1 ) {
            gskip--;
            frame_lens[num_frames] -= 7;
            frame_locs[num_frames] += oggs+7;
            num_frames++;
        }
        if ( gskip < 0 ) {
            if ( granule ) {
                granule += num_frames;
            } else {
                granule = gstart + num_frames;
            }
        }
        uint8_t* page;
        int pagelen = gimme_page(source,frame_lens,frame_locs,&page,frame_id,granule,seq_no,serial);
        for ( int i=0 ; i<pagelen ; i++ ) {
            fputc(page[i],new);
        }
/*
        int frame_ct = 0;
        int frame;
        int pagelen;
        uint8_t frame_id = 0;
        uint64_t granule = 0;
        while ( (frame = frame_locs[frame_ct]) != -1 ) {
            if ( frame_ct == 0 ) { frame_id = 2; }
            else if ( frame_ct == num_frames-1 ) { frame_id = 4; }
            else { frame_id = 0; }
            if ( frame_ct >= gskip ) {
                if ( granule == 0 ) {
                    granule = gstart;
                }
                granule++;
            }
            pagelen = gimme_page(frame_lens[frame_ct]-7,&source[frame+7],&page,frame_id,granule);
            for ( int i=0 ; i<pagelen ; i++ ) {
                fputc(page[i],new);
            }
            frame_ct++;
        }
*/
        oggs_ct++;
    }

}























