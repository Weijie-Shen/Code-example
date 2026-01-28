/*
 * CMSC 14300
 * Autumn 2025
 * Homework #7: Precinct map implementation
 *
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "precinct.h"
#include "precinct_map.h"

// Table size will always be a power of two
#define INIT_SIZE 4
#define MULTIPLIER 2

typedef struct bucket {
  char *name;
  uint64_t hash_val_for_name;
  precinct_t *precinct;
  struct bucket *next;
} bucket_t;

struct precinct_map {
  struct bucket **table;
  int num_buckets;
  int num_entries;
};

/**** Helpers ****/
/**** Provided Helper ****/

/* hash: implements the Fowler-Noll-Vo hash function.
 *   This code is a direct translation of the pseudo-code
 *   from this Wikipedia page:
 *   https://en.wikipedia.org/wiki/Fowler–Noll–Vo_hash_function.
 *  
 * char *name - the string to hash
 *
 * Returns: FNV hash value.
 */
uint64_t hash(char *name) {
  uint64_t hash = 0xcbf29ce484222325;
  uint64_t FNV_prime = 0x100000001b3;

  for (; *name != '\0'; name++) {
    uint8_t byte_of_data = *name;
    hash = hash * FNV_prime;
    hash = hash ^ byte_of_data;
  }
  return hash;
}

/* mk_bt: constructs a pointer to a bucket
 * set dummy's key to "dummy"(assume no precinct is called dummy)
 * set dummy's hash value to 0, precinct is NULL
 * the "next" of every node is set to NULL
 * 
 * precinct: precinct
 * 
 * Returns: a pointer to the bucket
 */
bucket_t *mk_bt(precinct_t *precinct){
  bucket_t *rv = (bucket_t *)malloc(sizeof(bucket_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space\n");
    exit(1);
  }
  rv->name = strdup(get_name_precinct(precinct));
  rv->hash_val_for_name = hash(get_name_precinct(precinct));
  rv->precinct = precinct;
  rv->next = NULL;
  return rv;
}

/* mk_dummy: constructs a bucket dummy node
 * set dummy's key to "dummy"(assume no precinct is called dummy)
 * set dummy's hash value to 0, precinct is NULL
 * the "next" of every node is set to NULL
 * 
 * Returns: a bucket dummy node 
 */
bucket_t *mk_dummy(){
  bucket_t *rv = (bucket_t *)malloc(sizeof(bucket_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space\n");
    exit(1);
  }
  rv->name = strdup("dummy");
  rv->hash_val_for_name = 0;
  rv->precinct = NULL;
  rv->next = NULL;
  return rv;
}


/* h_index: find the index given the hash value and the length of the array
 * hval: hash value
 * len: length of the bucket array
 * 
 * Returns: index
 */
int h_index(uint64_t hval, int len){
  return (int) (hval & (uint64_t)(len - 1));
}




/* insert: insert a bucket into a bucket array at the front.
 *         If the inserted place is NULL, make a dummy node and insert it. 
 * table: the bucket array
 * len: length of the bucket array
 * bucket: the bucket of interest
 * 
 * Returns: none
 */
void insert(bucket_t **table, int len, bucket_t *bucket){
  int index = h_index(bucket->hash_val_for_name, len);
  if (table[index] == NULL){
    table[index] = mk_dummy();
  }
  bucket_t *temp = table[index]->next;
  table[index]->next = bucket;
  bucket->next = temp;
}



/* rehash: rehash the table, which is implemented by constructing a new table 
 *         double of the current size, reinsert all existing buckets, 
 *         and free the old table.
 * pm: the precinct map that needs rehashing. 
 * 
 * Returns: none
 */
void rehash(precinct_map_t *pm){
  int new_len = pm->num_buckets * MULTIPLIER;
  bucket_t **new_table = (bucket_t **)calloc(new_len, sizeof(bucket_t *));
  if (new_table == NULL){
    fprintf(stderr, "run out of space at rehash\n");
    exit(1);
  }
  for (int i = 0; i < pm->num_buckets; i++){
    bucket_t *bucket = pm->table[i];
    while (bucket){
      bucket_t *next = bucket->next;
      if (!(bucket->precinct)){
        free(bucket->name);
        free(bucket);
      }
      else{
        insert(new_table, new_len, bucket);
      }
      bucket = next;
    }
  }
  free(pm->table);
  pm->table = new_table;
  pm->num_buckets = new_len;
}



// YOUR HELPERS GO HERE...


/********** Precinct Map API **********/

/* mk_pm -- see precinct.h for the header comment */
precinct_map_t *mk_pm(void) {
  precinct_map_t* rv = (precinct_map_t *)malloc(sizeof(precinct_map_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space at mk_pm\n");
    exit(1);
  }
  rv->table = (bucket_t **)calloc(INIT_SIZE, sizeof(bucket_t *));
  if (rv->table == NULL){
    fprintf(stderr, "run out of space at mk_pm\n");
    exit(1);
  }
  rv->num_buckets = INIT_SIZE;
  rv->num_entries = 0;
  return rv;
}


/* free_pm -- see precinct.h for the header comment */
void free_pm(precinct_map_t *pm) {
  for (int i = 0; i < pm->num_buckets; i++){
    bucket_t *bucket = pm->table[i];
    while(bucket){
      bucket_t *next = bucket->next;
      free(bucket->name);
      if(bucket->precinct){
        free_precinct(bucket->precinct);
      }
      free(bucket);
      bucket = next;
    }
  }
  free(pm->table);
  free(pm);
}


/* lookup_pm -- see precinct.h for the header comment */
precinct_t *lookup_pm(precinct_map_t *pm, char *name) {
  precinct_t *rv = NULL;
  uint64_t hval = hash(name);
  int index = h_index(hval, pm->num_buckets);
  bucket_t* bucket = pm->table[index];
  bucket_t* prev = bucket;
  while(bucket){
    bucket_t *next = bucket->next;
    if (strcmp(name, bucket->name) == 0){
      rv = bucket->precinct;
      prev->next = bucket->next;
      bucket->next = pm->table[index]->next;
      pm->table[index]->next = bucket;
      return rv;
    }
    prev = bucket;
    bucket = next;
  }
  return rv;
}


/* add_precinct_pm -- see precinct.h for the header comment */
bool add_precinct_pm(precinct_map_t *pm, precinct_t *precinct) {
  if (pm->num_entries == pm->num_buckets - 1){
    rehash(pm);
  }
  precinct_t *exist = lookup_pm(pm, get_name_precinct(precinct));
  if (exist != NULL){
    return false;
  }
  bucket_t *bucket = mk_bt(precinct);
  insert(pm->table, pm->num_buckets, bucket);
  pm->num_entries = pm->num_entries + 1;
  return true;
}


/* get_num_entries -- see precinct.h for the header comment */
unsigned int get_num_entries_pm(precinct_map_t *pm) {
  return pm->num_entries;
}


/* get_names_pm -- see precinct.h for the header comment */
void get_names_pm(precinct_map_t *pm, char *result[], int len) {
  if (len < pm->num_entries){
    fprintf(stderr, "too few space in result[]\n");
    exit(1);
  }
  int index = 0;
  for (int i = 0; i < pm->num_buckets; i++){
    bucket_t *bucket = pm->table[i];
    while (bucket){
      bucket_t *next = bucket->next;
      if (bucket->precinct){
        result[index] = bucket->name;
        index = index + 1;
      }
      bucket = next;
    }
  }
}
   
