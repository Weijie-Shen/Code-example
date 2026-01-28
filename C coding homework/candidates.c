#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "candidates.h"
#include "util.h"


/********** Helpers **********/

// YOUR HELPER FUNCTIONS GO HERE...

/********** API functions **********/

/* read_candidates_from_file -- see candidates.h for the header comment */
candidates_t *read_candidates_from_file(char *filename) {
  assert(filename != NULL);
  FILE *file = fopen(filename, "r");
  if(!file){
    fprintf(stderr, "file do not exist");
    return NULL;
  }

  unsigned int num_can = 0;
  char *line = NULL;
  size_t len = 0;
  ssize_t read;

  // My implementation allows blank lines before the first line (integer)
  while ((read = getline(&line, &len, file)) != -1){
    int trim = trim_trailing_white_space_in_place(line, (int)read);
    //jump the empty lines
    if (trim == 0){
      continue;
    }
    int len_first_line = 0;
    int success = sscanf(line, "%u %n", &num_can, &len_first_line);
    if ((success != 1) || (line[len_first_line] != '\0') || (num_can <= 0)){
      fprintf(stderr, "first line format not correct\n");
      free(line);
      fclose(file);
      return NULL;
    }
    break;
  }

  if (num_can == 0){
    fprintf(stderr, "missing first integer line\n");
    free(line);
    fclose(file);
    return NULL;
  }

  candidates_t *rv = (candidates_t *)malloc(sizeof(candidates_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space at read_candidates_from_file\n");
    free(line);
    fclose(file);
    return NULL;
  }
  rv->names = (char **)malloc(sizeof(char *) * num_can);
  if (rv->names == NULL){
    fprintf(stderr, "run out of space at read_candidates_from_file\n");
    free(line);
    free(rv);
    fclose(file);
    return NULL;
  }
  rv->num_candidates = num_can;

  unsigned int position = 0;
  while (((read = getline(&line, &len, file)) != -1) && (position < num_can)){
    int trim = trim_trailing_white_space_in_place(line, (int)read);
    if (trim == 0){
      continue;
    }
    for (unsigned int i = 0; i < position; i++){
      if (strcmp(line, rv->names[i]) == 0){
        fprintf(stderr, "duplicates\n");
        free(line);
        free_candidates(rv);
        fclose(file);
        return NULL;
      }
    }
    rv->names[position] = strdup(line);
    position = position + 1;
  }

  if (position < num_can){
    fprintf(stderr, "too few candidates\n");
    free(line);
    free_candidates(rv);
    fclose(file);
    return NULL;
  }

  //My implementation allows blank lines after candidates names
  while ((read = getline(&line, &len, file)) != -1){
    int trim = trim_trailing_white_space_in_place(line, (int)read);
    if (trim == 0){
      continue;
    }
    fprintf(stderr, "too many candidates\n");
    free(line);
    free_candidates(rv);
    fclose(file);
    return NULL;
  }

  free(line);
  fclose(file);
  return rv;
}


/* free_candidates -- see candidates.h for the header comment */
void free_candidates(candidates_t *candidates) { 
  if (candidates == NULL){
    return;
  }
  if (candidates->names){
    for (unsigned int i = 0; i < candidates->num_candidates; i++){
      if (candidates->names[i]){
        free(candidates->names[i]);
      }
    }
    free(candidates->names);
  }
  free(candidates);
}


/* print_candidates -- see candidates.h for the header comment */
void print_candidates(candidates_t *candidates) {
  assert(candidates != NULL);
  printf("number of candidates: %u\n", candidates->num_candidates);
  for (unsigned int i = 0; i < candidates->num_candidates; i++){
    printf("%s\t", candidates->names[i]);
  }
  printf("\n");
}


/* find_candidate_index -- see candidates.h for the header comment */
int find_candidate_idx(candidates_t *candidates, char *cand) {
  assert(candidates != NULL);
  assert(cand != NULL);
  for (unsigned int i = 0; i < candidates->num_candidates; i++){
    if (strcmp(candidates->names[i], cand) == 0){
      return i;
    }
  }
  return -1;
}


/* drop_candidate_by_idx -- see candidates.h for the header comment */
candidates_t *drop_candidate_by_idx(candidates_t *candidates, unsigned int idx) {
  assert(candidates != NULL);
  assert(idx < candidates->num_candidates);

  unsigned int num_can = candidates->num_candidates - 1;
  candidates_t *rv = (candidates_t *)malloc(sizeof(candidates_t));
  if (rv == NULL){
    fprintf(stderr, "run out of space at drop_candidate_by_idx\n");
    exit(1);
  }
  rv->names = (char **)malloc(sizeof(char *) * num_can);
  if (rv->names == NULL){
    fprintf(stderr, "run out of space at drop_candidate_by_idx\n");
    free(rv);
    exit(1);
  }
  rv->num_candidates = num_can;

  for (unsigned int i = 0; i < num_can; i++){
    if (i < idx){
      rv->names[i] = strdup(candidates->names[i]);
    } else {
      rv->names[i] = strdup(candidates->names[i + 1]);
    }
  }
  return rv;
}

