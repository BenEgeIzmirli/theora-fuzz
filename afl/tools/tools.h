#include "make_ogv.h"
#include <unistd.h>
#include <string.h>


/* gives the length of a file
 * inputs:
 *    FILE* f : the file to get the length of
 * returns:
 *    the number of bytes in the file
 */
int get_flen(FILE* f);

/* reads a FILE* into memory as an addressable sequence of bytes.
 * inputs:
 *    FILE* f : a pointer to the FILE struct holding the open file
 *    uint8_t** c : a pointer to the address where the address of the
 *                  resultant sequence of bytes will be stored.
 * returns:
 *    the number of bytes stored at the address *c
 * example:
 *    uint8_t* str;
 *    FILE* f = fopen("file.txt","rb");
 *    int file_len = ftos(f,&str);
 */
int ftos(FILE* f, uint8_t** c);

/* calculates and inserts a checksum into the specified ogg page.
 * inputs:
 *    uint8_t* s : a pointer to the start of the ogg page
 *    int len : the number of bytes in this ogg page, including header
 */
void my_ogg_page_checksum_set(uint8_t* s, int len);

/* generates a valid ogg page using the provided information.
 * inputs:
 *    uint8_t* data : a pointer to the memory region that datalocs
 *                    indexes into
 *    int* datalens : a pointer to a -1-terminated array of lengths
 *                    corresponding to the lengths of each frame pointed
 *                    to by datalocs
 *    int* datalocs : a pointer to an array of indexes into data. Each
 *                    data[datalocs[i]] should point to the beginning of
 *                    the binary data region corresponding to that frame.
 *    uint8_t** output : a pointer to the address where the address of
 *                       the resultant page will be stored
 *    uint8_t BOS_EOS_or_continuation : one of either:
 *             2 for Beginning Of Stream
 *             4 for End Of Stream
 *             0 for continuation
 *    uint64_t granulepos : the 8-byte granule count (ogg bytes 6-13)
 *    uint32_t seq_no : the 4-byte sequence number of the ogg stream
 *    uint8_t* serial : the serial number to slap on that ogg page
 */
int gimme_page(uint8_t* data,
               int* datalens,
               int* datalocs,
               uint8_t** output,
               uint8_t BOS_EOS_or_continuation,
               uint64_t granulepos,
               uint32_t seq_no,
               uint8_t* serial);

/* Gives all indices where the string needle occurs in the string haystack.
 * Note that this version of this function assumes that needle is
 * null-ternimated.
 * inputs:
 *    uint8_t* haystack : a pointer to the bytestring in which to search
 *                        for needle
 *    int flen : the number of bytes in haystack
 *    uint8_t* needle : the zero-terminated string to find occurrences of
 * returns:
 *    an array of integers, each containing an index into haystack,
 *    terminated by -1.
 */
int* get_str_indices(uint8_t* haystack, int flen, uint8_t* needle);

/* Returns the distance between the indices returned by get_str_indices.
 * For instance, if get_str_indices(my_strptr,666,"WHAP") returns
 * {0,69,420,-1}, then get_frame_lens({0,69,420,-1},666) will return
 * {69,351,246,-1}.
 * inputs:
 *    int* frame_locs : an ordered, -1-terminated list of indices as
 *                      returned by get_str_indices
 *    int flen : the length of the original file fed to get_str_indices
 * returns:
 *    a pointer to a list of integers containing the lengths of the
 *    substrings found by get_str_indices
 */
int* get_frame_lens(int* frame_locs, int flen);


















