/*
 * CMSC 14300
 * Autumn 2025
 * Homework #7: Precinct implementation
 *
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "growable_array.h"
#include "ballot.h"
#include "precinct.h"

struct precinct {
  char *name;
  garray_t *ballots;
};

#define INIT_SIZE 5

/* mk_precinct -- see precint.h for the header comment */
precinct_t *mk_precinct(char *name) {
  precinct_t *rv = (precinct_t *)malloc(sizeof(precinct_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space at mk_precinct.\n");
    exit(1);
  }
  rv->name = strdup(name);
  rv->ballots = mk_garray(INIT_SIZE);
  return rv;
}


/* free_precinct -- see precint.h for the header comment */
void free_precinct(precinct_t *precinct) {
  assert(precinct != NULL);
  for (int i = 0; i < garray_get_length(precinct->ballots); i++){
    free_ballot(garray_get_val(precinct->ballots, i));
  }
  garray_free(precinct->ballots);
  free(precinct->name);
  free(precinct);
}


/* get_name_precinct -- see precinct.h for the header comment */
char *get_name_precinct(precinct_t *precinct) {
  assert(precinct != NULL);
  return precinct->name;

}


/* add_ballot_to_precinct -- see precint.h for the header comment */
void add_ballot_to_precinct(precinct_t *precinct, ballot_t ballot) {
  assert(precinct != NULL);
  garray_append(precinct->ballots, ballot);
}

/* dump_votes_to_file -- see precinct.h for the header comment */
void dump_votes_to_file(precinct_t *precinct, char *filename) {
  assert(precinct != NULL);
  assert(filename != NULL);
  FILE *file = fopen(filename, "w");
  if (file == NULL){
    fprintf(stderr, "file do not exist.\n");
  }

  int n = garray_get_length(precinct->ballots);
  int first_line_len = 2;
  char *first_line = (char *)malloc(sizeof(char) * first_line_len);
  snprintf(first_line, first_line_len, "%d", n);
  fputs(first_line, file);
  fputc('\n', file);
  free(first_line);

  for (int i = 0; i < n; i++){
    ballot_t ballot = garray_get_val(precinct->ballots, i);
    char *line = ballot_to_str(ballot);
    fputs(line, file);
    fputc('\n', file);
    free(line);
  }
  fclose(file);
}

unsigned int *count_votes_precinct(precinct_t *precinct,
				   candidates_t *viable_candidates,
				   unsigned int *num_exhausted_ballots){
  *num_exhausted_ballots = 0;

  unsigned int *rv = (unsigned int *)calloc(viable_candidates->num_candidates, 
                      sizeof(unsigned int));
  if (rv == NULL){
    fprintf(stderr, "run out of space at count_votes_precinct\n");
    exit(1);
  }
  for (unsigned int i = 0; i < garray_get_length(precinct->ballots); i++){
    ballot_t ballot = garray_get_val(precinct->ballots, i);
    int can_idx = find_first_viable_candidate(ballot, viable_candidates);
    if (can_idx >= 0){
      rv[can_idx] = rv[can_idx] + 1;
    } else {
      *num_exhausted_ballots = *num_exhausted_ballots + 1;
    }
  }
  return rv;
}

  
